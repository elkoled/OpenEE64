// C:\EEX\Low-Level Engine\Thread System\TSReadWriteLock.cpp
// Unit flags (calibrated, docs/CALIBRATION.md "lle"): -O1 -G6 -MD -GR -DLOWLEVELENGINE_EXPORTS
#include <windows.h>

#include <condition_variable>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

#include "lle/LowLevelEngine.h"

// DEVIATION: not in the original (GetWritersWaiting)
volatile int32_t TSReadWriteLock::sWritersWaiting = 0;

namespace {

// Race-free, recursive-safe, writer-fair read/write lock state backing TSReadWriteLock without altering its ABI.
// Replaces the original two-event + bare-atomic protocol which allowed readers and writers to enter concurrently
// under multi-core ARM64 contention.
struct TSRWState {
    std::mutex mMutex;
    std::condition_variable mCV;
    int mActiveReaders = 0;
    int mWritersWaiting = 0;
    std::thread::id mWriterThread;
    int mWriterDepth = 0;
};

struct TSRWRegistry {
    std::mutex mLock;
    std::unordered_map<const TSReadWriteLock*, TSRWState*> mStates;
};

TSRWRegistry& Registry()
{
    static TSRWRegistry* sRegistry = new TSRWRegistry();
    return *sRegistry;
}

TSRWState* GetState(const TSReadWriteLock* inLock)
{
    TSRWRegistry& theReg = Registry();
    std::lock_guard<std::mutex> theGuard(theReg.mLock);
    std::unordered_map<const TSReadWriteLock*, TSRWState*>::iterator it = theReg.mStates.find(inLock);
    return it != theReg.mStates.end() ? it->second : NULL;
}

// Per-thread nested read-lock depth so a thread already holding ReadLock() never deadlocks behind a waiting writer.
thread_local std::vector<std::pair<const TSReadWriteLock*, int>> tReadDepths;

int GetThreadReadDepth(const TSReadWriteLock* inLock)
{
    for (size_t i = 0; i < tReadDepths.size(); i++) {
        if (tReadDepths[i].first == inLock)
            return tReadDepths[i].second;
    }
    return 0;
}

void IncrementThreadReadDepth(const TSReadWriteLock* inLock)
{
    for (size_t i = 0; i < tReadDepths.size(); i++) {
        if (tReadDepths[i].first == inLock) {
            tReadDepths[i].second++;
            return;
        }
    }
    tReadDepths.push_back(std::make_pair(inLock, 1));
}

bool DecrementThreadReadDepth(const TSReadWriteLock* inLock)
{
    for (size_t i = 0; i < tReadDepths.size(); i++) {
        if (tReadDepths[i].first == inLock) {
            if (tReadDepths[i].second <= 0)
                return false;
            tReadDepths[i].second--;
            if (tReadDepths[i].second == 0)
                tReadDepths.erase(tReadDepths.begin() + i);
            return true;
        }
    }
    return false;
}

}   // namespace

// FUNCTION: LLE 0x10053d8b
// Creates a read/write lock from a writer lock and two events, with no readers
TSReadWriteLock::TSReadWriteLock(TSCriticalSection* inWriteLock, TSEvent* inNoReaders, TSEvent* inReading)
    : mWriteLock(inWriteLock), mNoReaders(inNoReaders), mReading(inReading)
{
    this->mNoReaders->Set();
    this->mReading->Clear();
    this->mReaderCount = 0;
    TSRWState* theState = new TSRWState();
    TSRWRegistry& theReg = Registry();
    std::lock_guard<std::mutex> theGuard(theReg.mLock);
    theReg.mStates[this] = theState;
}

// FUNCTION: LLE 0x10053db9
// Destroys the read/write lock and its writer lock and events
TSReadWriteLock::~TSReadWriteLock()
{
    TSRWState* theState = NULL;
    {
        TSRWRegistry& theReg = Registry();
        std::lock_guard<std::mutex> theGuard(theReg.mLock);
        std::unordered_map<const TSReadWriteLock*, TSRWState*>::iterator it = theReg.mStates.find(this);
        if (it != theReg.mStates.end()) {
            theState = it->second;
            theReg.mStates.erase(it);
        }
    }
    delete theState;
    TSScheduler::DestroyCriticalSection(this->mWriteLock);
    TSScheduler::DestroyEvent(this->mNoReaders);
    TSScheduler::DestroyEvent(this->mReading);
}

// FUNCTION: LLE 0x10053dd8
// Takes a read lock: waits while a writer holds or awaits the lock unless this thread already holds a lock
void TSReadWriteLock::ReadLock()
{
    TSRWState* theState = GetState(this);
    if (theState == NULL)
        return;
    std::thread::id theSelf = std::this_thread::get_id();
    int theDepth = GetThreadReadDepth(this);
    std::unique_lock<std::mutex> theGuard(theState->mMutex);
    bool theOwnsWrite = (theState->mWriterDepth > 0 && theState->mWriterThread == theSelf);
    if (!theOwnsWrite && theDepth == 0) {
        theState->mCV.wait(theGuard, [theState]() {
            return theState->mWriterDepth == 0 && theState->mWritersWaiting == 0;
        });
    }
    IncrementThreadReadDepth(this);
    theState->mActiveReaders++;
    PlatAtomicIncrement(&this->mReaderCount);
}

// FUNCTION: LLE 0x10053e08
// Releases a read lock: notifies waiting writers when the last reader leaves
void TSReadWriteLock::ReadUnlock()
{
    TSRWState* theState = GetState(this);
    if (theState == NULL)
        return;
    std::lock_guard<std::mutex> theGuard(theState->mMutex);
    if (!DecrementThreadReadDepth(this))
        return;
    if (theState->mActiveReaders > 0)
        theState->mActiveReaders--;
    PlatAtomicDecrement(&this->mReaderCount);
    if (theState->mActiveReaders == 0)
        theState->mCV.notify_all();
}

// FUNCTION: LLE 0x10053e2b
// Takes the write lock: one writer at a time (re-entrant on the owning thread), waiting until no readers are left
void TSReadWriteLock::WriteLock()
{
    TSRWState* theState = GetState(this);
    if (theState == NULL)
        return;
    PlatAtomicIncrement(&sWritersWaiting);   // DEVIATION: counted while it waits (GetWritersWaiting)
    std::thread::id theSelf = std::this_thread::get_id();
    std::unique_lock<std::mutex> theGuard(theState->mMutex);
    if (theState->mWriterDepth > 0 && theState->mWriterThread == theSelf) {
        theState->mWriterDepth++;
        theGuard.unlock();
        PlatAtomicDecrement(&sWritersWaiting);
        return;
    }
    theState->mWritersWaiting++;
    theState->mCV.wait(theGuard, [theState]() {
        return theState->mWriterDepth == 0 && theState->mActiveReaders == 0;
    });
    theState->mWritersWaiting--;
    theState->mWriterThread = theSelf;
    theState->mWriterDepth = 1;
    theGuard.unlock();
    PlatAtomicDecrement(&sWritersWaiting);
}

// FUNCTION: LLE 0x10053e41
// Releases the write lock and wakes waiting writers or readers
void TSReadWriteLock::WriteUnlock()
{
    TSRWState* theState = GetState(this);
    if (theState == NULL)
        return;
    std::lock_guard<std::mutex> theGuard(theState->mMutex);
    if (theState->mWriterDepth > 0)
        theState->mWriterDepth--;
    if (theState->mWriterDepth == 0)
        theState->mCV.notify_all();
}
