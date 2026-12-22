// NEHolePunch: games between players behind home routers, through a rendezvous server (new unit, not in the
// original game; NEHolePunch.h). The messages, ports and order are NeoEE's client's, written from the protocol as
// read out of NeoEE's neoee.dll, so NeoEE's server and its players see the same exchange; run against NeoEE's server
// and its original clients. Where it does more than NeoEE's client: the host opens the way towards a joiner again
// until it is heard from, at a time-to-live that passes a carrier's router (NEHolePunch.h).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "platform/PlatFile.h"
#include "platform/PlatPath.h"
#include "platform/PlatSocket.h"
#include "platform/PlatString.h"
#include "platform/PlatThread.h"
#include "platform/PlatTime.h"

#include "ee/EEModManager.h"

#include "NEHolePunch.h"

static const char* const kLobbyConfig = "WONLobby.cfg";
static const char* const kLobbyNames = "_wonlobbypersistent.dat";
static const char* const kLogFile = "HolePunch.log";

// the client's messages to the server (a TCP connection): type bytes
static const unsigned char kHostRegister = 0x96;
static const unsigned char kJoinRegister = 0x97;
static const unsigned char kHostConfirm = 0x98;
static const unsigned char kHostDone = 0x99;
// the keys sent from the game's own socket (UDP): first byte
static const unsigned char kHostKey = 0x01;
static const unsigned char kJoinKey = 0x02;

struct NEHolePunchSettings {
    NEHolePunchSettings()
        : mIsOn(false), mPort(10005), mPortCheckPort(10002), mGamePort(33334), mMemberPorts(33340), mPortRange(20),
          mTTL(16), mPortCheckTimeout(3), mConfirmationTimeout(5), mDataTimeout(7), mPortCheck(true), mLog(false)
    {
    }

    bool mIsOn;
    std::string mServer;
    unsigned short mPort;
    unsigned short mPortCheckPort;
    unsigned short mGamePort;
    unsigned short mMemberPorts;
    int mPortRange;
    int mTTL;
    int mPortCheckTimeout;      // seconds
    int mConfirmationTimeout;
    int mDataTimeout;
    bool mPortCheck;
    bool mLog;
};

static bool sLog;

static void NEHolePunchLog(const char* inFormat, ...)
{
    if (!sLog)
        return;
    char theRoot[PLAT_MAX_PATH];
    if (PlatPathGetDataRoot(theRoot, sizeof(theRoot)) == 0)
        return;
    FILE* theFile = PlatFOpen((std::string(theRoot) + kLogFile).c_str(), "ab");
    if (theFile == NULL)
        return;
    va_list theArguments;
    va_start(theArguments, inFormat);
    vfprintf(theFile, inFormat, theArguments);
    va_end(theArguments);
    fputs("\r\n", theFile);
    fclose(theFile);
}

static std::string NEHolePunchTrim(const std::string& inText)
{
    size_t theFirst = inText.find_first_not_of(" \t\r\n");
    if (theFirst == std::string::npos)
        return std::string();
    return inText.substr(theFirst, inText.find_last_not_of(" \t\r\n") - theFirst + 1);
}

// A config line "Key: value   // comment" -> its key (as written) and value; false for any other line
static bool NEHolePunchLine(const std::string& inLine, std::string& outKey, std::string& outValue)
{
    std::string theLine = inLine;
    size_t theComment = theLine.find("//");
    if (theComment != std::string::npos)
        theLine.erase(theComment);
    size_t theColon = theLine.find(':');
    if (theColon == std::string::npos)
        return false;
    outKey = NEHolePunchTrim(theLine.substr(0, theColon));
    outValue = NEHolePunchTrim(theLine.substr(theColon + 1));
    return !outKey.empty() && outKey.find_first_of(" \t{}") == std::string::npos;
}

static bool NEHolePunchIsOwnKey(const std::string& inKey)
{
    return PlatStrNICmp(inKey.c_str(), "HolePunch", 9) == 0;
}

static bool NEHolePunchFlag(const std::string& inValue)
{
    return PlatStrICmp(inValue.c_str(), "true") == 0 || inValue == "1" || PlatStrICmp(inValue.c_str(), "yes") == 0;
}

bool NEHolePunch::StripSettings(std::string& ioText)
{
    std::string theResult;
    bool theFound = false;
    size_t theStart = 0;
    while (theStart < ioText.size()) {
        size_t theEnd = ioText.find('\n', theStart);
        if (theEnd == std::string::npos)
            theEnd = ioText.size();
        else
            theEnd++;
        std::string theKey, theValue;
        if (NEHolePunchLine(ioText.substr(theStart, theEnd - theStart), theKey, theValue) && NEHolePunchIsOwnKey(theKey))
            theFound = true;
        else
            theResult.append(ioText, theStart, theEnd - theStart);
        theStart = theEnd;
    }
    if (theFound)
        ioText = theResult;
    return theFound;
}

// The lobby's settings as the game reads them (the running mods' lines over the file's own)
static NEHolePunchSettings NEHolePunchReadSettings()
{
    NEHolePunchSettings theSettings;
    char theRoot[PLAT_MAX_PATH];
    if (PlatPathGetDataRoot(theRoot, sizeof(theRoot)) == 0)
        return theSettings;
    std::string theText;
    FILE* theFile = PlatFOpen((std::string(theRoot) + kLobbyConfig).c_str(), "rb");
    if (theFile != NULL) {
        char theChunk[4096];
        size_t theRead;
        while ((theRead = fread(theChunk, 1, sizeof(theChunk), theFile)) > 0)
            theText.append(theChunk, theRead);
        fclose(theFile);
    }
    gModManager.PatchConfigText(kLobbyConfig, theText);
    std::string theDirectoryServer;
    size_t theStart = 0;
    while (theStart < theText.size()) {
        size_t theEnd = theText.find('\n', theStart);
        if (theEnd == std::string::npos)
            theEnd = theText.size();
        std::string theKey, theValue;
        bool theIsLine = NEHolePunchLine(theText.substr(theStart, theEnd - theStart), theKey, theValue);
        theStart = theEnd + 1;
        if (!theIsLine)
            continue;
        const char* theName = theKey.c_str();
        int theNumber = atoi(theValue.c_str());
        if (PlatStrICmp(theName, "DirServer") == 0)
            theDirectoryServer = NEHolePunchTrim(theValue.substr(0, theValue.find_first_of(":, ")));   // the first host
        else if (PlatStrICmp(theName, "HolePunching") == 0)
            theSettings.mIsOn = NEHolePunchFlag(theValue);
        else if (PlatStrICmp(theName, "HolePunchServer") == 0)
            theSettings.mServer = theValue;
        else if (PlatStrICmp(theName, "HolePunchPort") == 0)
            theSettings.mPort = (unsigned short)theNumber;
        else if (PlatStrICmp(theName, "HolePunchPortCheckPort") == 0)
            theSettings.mPortCheckPort = (unsigned short)theNumber;
        else if (PlatStrICmp(theName, "HolePunchGamePort") == 0)
            theSettings.mGamePort = (unsigned short)theNumber;
        else if (PlatStrICmp(theName, "HolePunchMemberPorts") == 0)
            theSettings.mMemberPorts = (unsigned short)theNumber;
        else if (PlatStrICmp(theName, "HolePunchPortRange") == 0)
            theSettings.mPortRange = theNumber < 1 ? 1 : theNumber > 256 ? 256 : theNumber;
        else if (PlatStrICmp(theName, "HolePunchTTL") == 0)
            theSettings.mTTL = theNumber;
        else if (PlatStrICmp(theName, "HolePunchPortCheckTimeout") == 0)
            theSettings.mPortCheckTimeout = theNumber;
        else if (PlatStrICmp(theName, "HolePunchConfirmationTimeout") == 0)
            theSettings.mConfirmationTimeout = theNumber;
        else if (PlatStrICmp(theName, "HolePunchDataTimeout") == 0)
            theSettings.mDataTimeout = theNumber;
        else if (PlatStrICmp(theName, "HolePunchPortCheck") == 0)
            theSettings.mPortCheck = NEHolePunchFlag(theValue);
        else if (PlatStrICmp(theName, "HolePunchLog") == 0)
            theSettings.mLog = NEHolePunchFlag(theValue);
    }
    if (theSettings.mServer.empty())
        theSettings.mServer = theDirectoryServer;
    if (theSettings.mServer.empty())
        theSettings.mIsOn = false;
    sLog = theSettings.mIsOn && theSettings.mLog;
    return theSettings;
}

static PlatSockAddrIn NEHolePunchAddress(uint32_t inAddress, unsigned short inPort)
{
    PlatSockAddrIn theAddress;
    memset(&theAddress, 0, sizeof(theAddress));
    theAddress.mFamily = PLAT_AF_INET;
    theAddress.mAddress = inAddress;
    theAddress.mPort = PlatHostToNet16(inPort);
    return theAddress;
}

// A TCP connection to the server, given up after inSeconds -> PLAT_SOCKET_INVALID when it cannot be made
static PlatSocket NEHolePunchConnect(uint32_t inServer, unsigned short inPort, int inSeconds)
{
    PlatSocket theSocket = PlatSocketOpen(PLAT_SOCKET_STREAM);
    if (theSocket == PLAT_SOCKET_INVALID)
        return theSocket;
    PlatSockAddrIn theTo = NEHolePunchAddress(inServer, inPort);
    PlatSocketSetNonBlocking(theSocket, 1);
    bool theOK = PlatSocketConnect(theSocket, &theTo) != 0;
    if (!theOK && PlatSocketLastError() == PLAT_SOCK_EWOULDBLOCK) {
        int32_t theReady = PlatSocketWait(theSocket, PLAT_SOCKET_WAIT_WRITE | PLAT_SOCKET_WAIT_EXCEPT, inSeconds * 1000);
        theOK = theReady > 0 && (theReady & PLAT_SOCKET_WAIT_WRITE) != 0 && (theReady & PLAT_SOCKET_WAIT_EXCEPT) == 0;
    }
    PlatSocketSetNonBlocking(theSocket, 0);
    if (!theOK) {
        NEHolePunchLog("cannot connect to the server's port %u", (unsigned)inPort);
        PlatSocketClose(theSocket);
        return PLAT_SOCKET_INVALID;
    }
    return theSocket;
}

static bool NEHolePunchSendAll(PlatSocket inSocket, const std::vector<unsigned char>& inData)
{
    size_t theDone = 0;
    while (theDone < inData.size()) {
        int32_t theSent = PlatSocketSend(inSocket, &inData[theDone], (uint32_t)(inData.size() - theDone));
        if (theSent <= 0)
            return false;
        theDone += theSent;
    }
    return true;
}

static bool NEHolePunchReadExactly(PlatSocket inSocket, unsigned char* outData, size_t inLength, int inSeconds)
{
    size_t theDone = 0;
    while (theDone < inLength) {
        if (PlatSocketWait(inSocket, PLAT_SOCKET_WAIT_READ, inSeconds * 1000) <= 0)
            return false;
        int32_t theRead = PlatSocketRecv(inSocket, outData + theDone, (uint32_t)(inLength - theDone));
        if (theRead <= 0)
            return false;
        theDone += theRead;
    }
    return true;
}

// A message of the server's: a 16-bit length, itself counted, then that much less two -> false on a timeout, a
// close or an error
static bool NEHolePunchReadMessage(PlatSocket inSocket, int inSeconds, std::vector<unsigned char>& outPayload)
{
    unsigned char theLength[2];
    outPayload.clear();
    if (!NEHolePunchReadExactly(inSocket, theLength, 2, inSeconds))
        return false;
    unsigned long theTotal = theLength[0] | (theLength[1] << 8);
    if (theTotal <= 2)
        return true;
    outPayload.resize(theTotal - 2);
    return NEHolePunchReadExactly(inSocket, &outPayload[0], outPayload.size(), inSeconds);
}

// The client's messages: a 16-bit length (itself counted), 03 07, the type, the body
static std::vector<unsigned char> NEHolePunchNameMessage(unsigned char inType, const std::vector<unsigned short>& inName)
{
    std::vector<unsigned char> theMessage;
    size_t theTotal = 7 + 2 * inName.size();
    theMessage.push_back((unsigned char)theTotal);
    theMessage.push_back((unsigned char)(theTotal >> 8));
    theMessage.push_back(0x03);
    theMessage.push_back(0x07);
    theMessage.push_back(inType);
    theMessage.push_back((unsigned char)inName.size());
    theMessage.push_back((unsigned char)(inName.size() >> 8));
    for (size_t i = 0; i < inName.size(); i++) {
        theMessage.push_back((unsigned char)inName[i]);
        theMessage.push_back((unsigned char)(inName[i] >> 8));
    }
    return theMessage;
}

static std::vector<unsigned char> NEHolePunchKeyMessage(unsigned char inType, const unsigned char inKey[4])
{
    const unsigned char theBytes[9] = {9, 0, 0x03, 0x07, inType, inKey[0], inKey[1], inKey[2], inKey[3]};
    return std::vector<unsigned char>(theBytes, theBytes + 9);
}

// A key from the game's own socket: the server learns the socket's public address from it
static void NEHolePunchSendKey(PlatSocket inSocket, unsigned char inKind, const unsigned char inKey[4], uint32_t inServer,
                               unsigned short inPort)
{
    const unsigned char theBytes[5] = {inKind, inKey[0], inKey[1], inKey[2], inKey[3]};
    PlatSockAddrIn theTo = NEHolePunchAddress(inServer, inPort);
    if (PlatSocketSendTo(inSocket, theBytes, 5, &theTo) < 0 && PlatSocketLastError() != PLAT_SOCK_EWOULDBLOCK)
        NEHolePunchLog("a key could not be sent (error %lu)", (unsigned long)PlatSocketLastError());
}

// The player's lobby name: of the lobby's saved logins (_wonlobbypersistent.dat), the one used last. It is what the
// server pairs a joiner with its host by; nothing else of the file is read.
static bool NEHolePunchLobbyName(std::vector<unsigned short>& outName)
{
    char theRoot[PLAT_MAX_PATH];
    if (PlatPathGetDataRoot(theRoot, sizeof(theRoot)) == 0)
        return false;
    FILE* theFile = PlatFOpen((std::string(theRoot) + kLobbyNames).c_str(), "rb");
    if (theFile == NULL) {
        NEHolePunchLog("%s cannot be read: no lobby name to register with", kLobbyNames);
        return false;
    }
    std::vector<unsigned char> theData;
    unsigned char theChunk[4096];
    size_t theRead;
    while ((theRead = fread(theChunk, 1, sizeof(theChunk), theFile)) > 0)
        theData.insert(theData.end(), theChunk, theChunk + theRead);
    fclose(theFile);
    // 10 bytes, a 16-bit count, then per login: a 16-bit length n, n 16-bit characters, a 32-bit stamp, 10 bytes, a
    // 16-bit length m, m bytes
    size_t theAt = 10;
    if (theAt + 2 > theData.size())
        return false;
    unsigned long theCount = theData[theAt] | (theData[theAt + 1] << 8);
    theAt += 2;
    uint32_t theBest = 0;
    outName.clear();
    for (unsigned long i = 0; i < theCount; i++) {
        if (theAt + 2 > theData.size())
            return false;
        size_t theLength = theData[theAt] | (theData[theAt + 1] << 8);
        theAt += 2;
        if (theAt + 2 * theLength + 4 + 10 + 2 > theData.size())
            return false;
        std::vector<unsigned short> theName(theLength);
        for (size_t k = 0; k < theLength; k++)
            theName[k] = (unsigned short)(theData[theAt + 2 * k] | (theData[theAt + 2 * k + 1] << 8));
        theAt += 2 * theLength;
        uint32_t theStamp = theData[theAt] | (theData[theAt + 1] << 8) | (theData[theAt + 2] << 16) |
                            ((uint32_t)theData[theAt + 3] << 24);
        theAt += 4 + 10;
        size_t theRest = theData[theAt] | (theData[theAt + 1] << 8);
        theAt += 2;
        if (theAt + theRest > theData.size())
            return false;
        theAt += theRest;
        if (theStamp > theBest) {
            theBest = theStamp;
            outName = theName;
        }
    }
    return true;
}

// The port check: the server sends a datagram to the game port; one that arrives means the port is reachable as it
// is (a forwarded port, or no router)
static bool NEHolePunchPortIsReachable(const NEHolePunchSettings& inSettings, uint32_t inServer)
{
    PlatSocket theProbe = PlatSocketOpen(PLAT_SOCKET_DGRAM);
    if (theProbe == PLAT_SOCKET_INVALID)
        return false;
    bool theIsReachable = false;
    PlatSockAddrIn theLocal = NEHolePunchAddress(PLAT_INADDR_ANY, inSettings.mGamePort);
    if (PlatSocketBind(theProbe, &theLocal)) {
        PlatSocket theControl = NEHolePunchConnect(inServer, inSettings.mPortCheckPort, inSettings.mPortCheckTimeout);
        if (theControl != PLAT_SOCKET_INVALID) {
            const unsigned char theBytes[9] = {9, 0, 0x05, 0x03, 0x00, 0x03, 0x00, (unsigned char)inSettings.mGamePort,
                                               (unsigned char)(inSettings.mGamePort >> 8)};
            unsigned char theReply[3];
            if (NEHolePunchSendAll(theControl, std::vector<unsigned char>(theBytes, theBytes + 9)) &&
                NEHolePunchReadExactly(theControl, theReply, 3, inSettings.mPortCheckTimeout) && theReply[2] == '1' &&
                PlatSocketWait(theProbe, PLAT_SOCKET_WAIT_READ, inSettings.mPortCheckTimeout * 1000) > 0) {
                char theBuffer[1024];
                theIsReachable = PlatSocketRecvFrom(theProbe, theBuffer, sizeof(theBuffer), NULL) >= 0;
            }
            PlatSocketClose(theControl);
        }
    }
    PlatSocketClose(theProbe);
    NEHolePunchLog(theIsReachable ? "the game port %u is reachable as it is" : "the game port %u is not reachable",
                   (unsigned)inSettings.mGamePort);
    return theIsReachable;
}

// What the host's thread works on
struct NEHolePunchHost {
    PlatSocket mGameSocket;
    PlatSocket mControl;
    unsigned char mKey[4];
    int mMembers;
    NEHolePunchSettings mSettings;
};

// ---- the joiners the host waits to hear from
//
// The way through the host's router is open only once the host's packets towards a joiner have passed it, and the
// joiner sends as soon as the server has told it where the host is: a joiner's packets that arrive first are
// dropped. So the host opens the way again and again until the game itself receives the joiner's first datagram
// (NEHolePunch::Arrived, from the hosted game's receive), or that joiner's time is up. A joiner is known by its
// address alone: its router may show the host another port than it showed the server.

static PlatMutex* sAwaitedLock;                 // made by the first HostBind that starts a thread; never destroyed
static PlatEvent* sArrival;                     // set when an awaited joiner is heard from (auto-reset)
static std::vector<uint32_t> sAwaited;          // the joiners' addresses (network order) not heard from yet
static std::vector<uint32_t> sArrived;          // ... and those heard from, until the host's thread takes them
static std::atomic<int> sAwaitedCount(0);       // sAwaited's size, read without the lock by Arrived

void NEHolePunch::Arrived(uint32_t inAddress)
{
    if (sAwaitedCount == 0)
        return;   // (the cost of every datagram while no joiner is awaited: one read)
    PlatMutexLock(sAwaitedLock);
    for (size_t i = 0; i < sAwaited.size(); i++) {
        if (sAwaited[i] == inAddress) {
            sAwaited.erase(sAwaited.begin() + i);
            sAwaitedCount = (int)sAwaited.size();
            sArrived.push_back(inAddress);
            PlatEventSet(sArrival);
            break;
        }
    }
    PlatMutexUnlock(sAwaitedLock);
}

static void NEHolePunchAwait(uint32_t inAddress)
{
    PlatMutexLock(sAwaitedLock);
    sAwaited.push_back(inAddress);
    sAwaitedCount = (int)sAwaited.size();
    PlatMutexUnlock(sAwaitedLock);
}

// -> whether inAddress was heard from (it is no longer awaited either way after a true)
static bool NEHolePunchTakeArrival(uint32_t inAddress)
{
    PlatMutexLock(sAwaitedLock);
    bool theArrived = false;
    for (size_t i = 0; i < sArrived.size() && !theArrived; i++) {
        if (sArrived[i] == inAddress) {
            sArrived.erase(sArrived.begin() + i);
            theArrived = true;
        }
    }
    PlatMutexUnlock(sAwaitedLock);
    return theArrived;
}

static void NEHolePunchStopAwaiting(uint32_t inAddress)
{
    PlatMutexLock(sAwaitedLock);
    for (size_t i = 0; i < sAwaited.size(); i++) {
        if (sAwaited[i] == inAddress) {
            sAwaited.erase(sAwaited.begin() + i);
            break;
        }
    }
    sAwaitedCount = (int)sAwaited.size();
    PlatMutexUnlock(sAwaitedLock);
}

// A joiner the server announced: where the host opens the way to, and until when
struct NEHolePunchJoiner {
    uint32_t mAddress;                          // network order
    unsigned short mPort;                       // the joiner's port as the server saw it (host order)
    uint64_t mDeadline;                         // PlatTimeMilliseconds64
    uint64_t mNextOpening;
};

static const uint32_t kHostTick = 100;          // ms: how often the host's thread looks at the server and the joiners
static const uint32_t kOpeningInterval = 500;   // ms between openings towards a joiner not heard from yet

// One 1-byte datagram to each of mPortRange ports from the joiner's port up, at the configured time-to-live, from the
// game's own socket -> false when the game has closed the socket. They open the host's router towards the joiner.
// (NeoEE's client keeps the low time-to-live until its thread ends, the game's own packets included; here only these
// packets have it.)
static bool NEHolePunchOpenTowards(const NEHolePunchHost& inHost, const NEHolePunchJoiner& inJoiner)
{
    int theOldTTL = 0;
    const bool theHasTTL = PlatSocketGetTTL(inHost.mGameSocket, &theOldTTL) != 0;
    if (theHasTTL)
        PlatSocketSetTTL(inHost.mGameSocket, inHost.mSettings.mTTL);
    bool theIsGone = false;
    for (int i = 0; i < inHost.mSettings.mPortRange && !theIsGone; i++) {
        const unsigned char theOne = 0x01;
        PlatSockAddrIn theTo = NEHolePunchAddress(inJoiner.mAddress, (unsigned short)(inJoiner.mPort + i));
        if (PlatSocketSendTo(inHost.mGameSocket, &theOne, 1, &theTo) < 0) {
            uint32_t theErr = PlatSocketLastError();
            theIsGone = (theErr == PLAT_SOCK_ENOTSOCK || theErr == PLAT_SOCK_EBADF);   // (the game closed its server)
        }
    }
    if (theHasTTL && !theIsGone)
        PlatSocketSetTTL(inHost.mGameSocket, theOldTTL);
    return !theIsGone;
}

static PlatThread* sActiveHostThread = NULL;
static PlatSocket sActiveHostSocket = PLAT_SOCKET_INVALID;
static std::mutex sActiveHostControlLock;
static PlatSocket sActiveHostControl = PLAT_SOCKET_INVALID;
static std::atomic<bool> sActiveHostCancel(false);

static void NEHolePunchCloseActiveControl(PlatSocket inControl)
{
    std::lock_guard<std::mutex> theGuard(sActiveHostControlLock);
    if (sActiveHostControl == inControl)
        sActiveHostControl = PLAT_SOCKET_INVALID;
    PlatSocketClose(inControl);
}

void NEHolePunch::HostClose(PlatSocket inSocket)
{
    if (sActiveHostThread == NULL)
        return;
    if (inSocket != PLAT_SOCKET_INVALID && sActiveHostSocket != inSocket)
        return;
    sActiveHostCancel.store(true);
    {
        std::lock_guard<std::mutex> theGuard(sActiveHostControlLock);
        if (sActiveHostControl != PLAT_SOCKET_INVALID)
            PlatSocketShutdown(sActiveHostControl, PLAT_SOCKET_SHUT_BOTH);
    }
    if (sArrival != NULL)
        PlatEventSet(sArrival);
    PlatThreadWait(sActiveHostThread, 0xFFFFFFFFu);
    PlatThreadClose(sActiveHostThread);
    sActiveHostThread = NULL;
    sActiveHostSocket = PLAT_SOCKET_INVALID;
    sActiveHostCancel.store(false);
    // Fix: an arrival the thread had not taken is not the next game's: its thread took it for the same joiner's and
    // stopped opening the way
    if (sAwaitedLock != NULL) {
        PlatMutexLock(sAwaitedLock);
        sAwaited.clear();
        sArrived.clear();
        sAwaitedCount = 0;
        PlatMutexUnlock(sAwaitedLock);
    }
}

// The host's thread. While the exchange with the server is open, it takes each joiner the server announces (its
// address as the server saw it); the exchange ends after mMembers joiners, or mDataTimeout without a new one. Each
// joiner is let through until the game hears from it: the way opened at once and every kOpeningInterval after,
// until its first datagram arrives or mDataTimeout has passed since it was announced.
static uint32_t NEHolePunchHostThread(void* inParameter)
{
    NEHolePunchHost* theHost = static_cast<NEHolePunchHost*>(inParameter);
    const uint64_t theWait = (uint64_t)theHost->mSettings.mDataTimeout * 1000;
    std::vector<NEHolePunchJoiner> theJoiners;
    int theAnnounced = 0;
    bool theExchangeIsOpen = true;
    bool theIsGone = false;
    uint64_t theExchangeEnds = PlatTimeMilliseconds64() + theWait;
    char theText[32];
    while (!theIsGone && !sActiveHostCancel.load() && (theExchangeIsOpen || !theJoiners.empty())) {
        const uint64_t theNow = PlatTimeMilliseconds64();
        if (theExchangeIsOpen) {
            std::vector<unsigned char> theMessage;
            bool theExchangeEnded = false;
            if (theAnnounced == theHost->mMembers || theNow >= theExchangeEnds)
                theExchangeEnded = true;
            else if (PlatSocketWait(theHost->mControl, PLAT_SOCKET_WAIT_READ, 0) > 0) {
                if (!NEHolePunchReadMessage(theHost->mControl, theHost->mSettings.mDataTimeout, theMessage) ||
                    theMessage.size() < 6)
                    theExchangeEnded = true;
                else {
                    NEHolePunchJoiner theJoiner;
                    memcpy(&theJoiner.mAddress, &theMessage[0], 4);
                    theJoiner.mPort = (unsigned short)(theMessage[4] | (theMessage[5] << 8));
                    theJoiner.mDeadline = theNow + theWait;
                    theJoiner.mNextOpening = theNow;
                    NEHolePunchAwait(theJoiner.mAddress);
                    theJoiners.push_back(theJoiner);
                    theAnnounced++;
                    theExchangeEnds = theNow + theWait;
                    PlatSocketFormatIPv4(theJoiner.mAddress, theText);
                    NEHolePunchLog("a joiner at %s:%u: opening the router towards it until it is heard from", theText,
                                   (unsigned)theJoiner.mPort);
                }
            }
            if (theExchangeEnded) {
                NEHolePunchSendAll(theHost->mControl, NEHolePunchKeyMessage(kHostDone, theHost->mKey));
                NEHolePunchCloseActiveControl(theHost->mControl);
                theExchangeIsOpen = false;
                NEHolePunchLog("the host's exchange with the server is over");
            }
        }
        for (size_t i = 0; i < theJoiners.size() && !theIsGone;) {
            NEHolePunchJoiner& theJoiner = theJoiners[i];
            PlatSocketFormatIPv4(theJoiner.mAddress, theText);
            if (NEHolePunchTakeArrival(theJoiner.mAddress)) {
                NEHolePunchLog("the joiner at %s is heard from: the way is open", theText);
                theJoiners.erase(theJoiners.begin() + i);
            } else if (theNow >= theJoiner.mDeadline) {
                NEHolePunchStopAwaiting(theJoiner.mAddress);
                NEHolePunchLog("the joiner at %s was not heard from in %d s", theText, theHost->mSettings.mDataTimeout);
                theJoiners.erase(theJoiners.begin() + i);
            } else {
                if (theNow >= theJoiner.mNextOpening) {
                    theIsGone = !NEHolePunchOpenTowards(*theHost, theJoiner);
                    theJoiner.mNextOpening = theNow + kOpeningInterval;
                }
                i++;
            }
        }
        if (!theIsGone && !sActiveHostCancel.load())
            PlatEventWait(sArrival, kHostTick);   // (an arrival ends the wait at once)
    }
    for (size_t i = 0; i < theJoiners.size(); i++)
        NEHolePunchStopAwaiting(theJoiners[i].mAddress);
    if (theIsGone || sActiveHostCancel.load()) {
        NEHolePunchLog("the game closed its server: the host stops opening the way");
        if (theExchangeIsOpen) {
            NEHolePunchSendAll(theHost->mControl, NEHolePunchKeyMessage(kHostDone, theHost->mKey));
            NEHolePunchCloseActiveControl(theHost->mControl);
        }
    }
    delete theHost;
    return 0;
}

static bool sIsOnlineHost;   // within an OnlineHost: the server made is the online lobby's game (HostBind)

NEHolePunch::OnlineHost::OnlineHost(bool inIsOnline)
{
    sIsOnlineHost = inIsOnline;
}

NEHolePunch::OnlineHost::~OnlineHost()
{
    sIsOnlineHost = false;
}

bool NEHolePunch::HostBind(PlatSocket inSocket)
{
    if (!sIsOnlineHost)
        return false;   // (a single player's game, a LAN game: bound as the original does, no server asked)
    const NEHolePunchSettings theSettings = NEHolePunchReadSettings();
    uint32_t theServer = 0;
    if (!theSettings.mIsOn)
        return false;
    if (PlatSocketResolveIPv4(theSettings.mServer.c_str(), &theServer, 1) == 0) {
        NEHolePunchLog("the server %s cannot be found", theSettings.mServer.c_str());
        return false;
    }
    // 1. The game port reachable as it is: host there, as the original does.
    if (theSettings.mPortCheck && NEHolePunchPortIsReachable(theSettings, theServer)) {
        PlatSockAddrIn theLocal = NEHolePunchAddress(PLAT_INADDR_ANY, theSettings.mGamePort);
        if (PlatSocketBind(inSocket, &theLocal)) {
            NEHolePunchLog("hosting on the game port %u", (unsigned)theSettings.mGamePort);
            return true;
        }
    }
    // 2. Hole punching: register, show the server the game socket's public address, then open the router per joiner.
    std::vector<unsigned short> theName;
    if (!NEHolePunchLobbyName(theName))
        return false;
    PlatSocket theControl = NEHolePunchConnect(theServer, theSettings.mPort, theSettings.mDataTimeout);
    if (theControl == PLAT_SOCKET_INVALID)
        return false;
    std::vector<unsigned char> theReply;
    if (!NEHolePunchSendAll(theControl, NEHolePunchNameMessage(kHostRegister, theName)) ||
        !NEHolePunchReadMessage(theControl, theSettings.mDataTimeout, theReply) || theReply.size() != 6) {
        NEHolePunchLog("the server did not take the host's registration (%lu bytes answered)", (unsigned long)theReply.size());
        PlatSocketClose(theControl);
        return false;
    }
    const int theMembers = theReply[1];
    unsigned char theKey[4];
    memcpy(theKey, &theReply[2], 4);
    PlatSockAddrIn theAny = NEHolePunchAddress(PLAT_INADDR_ANY, 0);
    if (!PlatSocketBind(inSocket, &theAny)) {
        PlatSocketClose(theControl);
        return false;
    }
    // (from here on the socket is bound: whatever happens, the caller keeps this port)
    // The packets to guessed ports at a low time-to-live draw errors back from routers; they must not reach the
    // game's receives on this socket in place of a datagram.
    PlatSocketIgnoreDatagramErrors(inSocket);
    // The keys are datagrams, any of which may be lost: sent again every half second until the server answers.
    const uint64_t theKeysUntil = PlatTimeMilliseconds64() + (uint64_t)theSettings.mDataTimeout * 1000;
    do {
        NEHolePunchSendKey(inSocket, kHostKey, theKey, theServer, theSettings.mPort);
        for (int i = 0; i < theMembers; i++)
            NEHolePunchSendKey(inSocket, kHostKey, theKey, theServer, (unsigned short)(theSettings.mMemberPorts + i));
    } while (PlatSocketWait(theControl, PLAT_SOCKET_WAIT_READ, 500) == 0 &&
             PlatTimeMilliseconds64() < theKeysUntil);
    std::vector<unsigned char> theRecognition;
    if (!NEHolePunchReadMessage(theControl, theSettings.mDataTimeout, theRecognition) || theRecognition.empty() ||
        !NEHolePunchSendAll(theControl, NEHolePunchKeyMessage(kHostConfirm, theKey))) {
        // (first byte 1: the server carries this host's games itself and gives the lobby its own address: it learns the
        // host's port from the keys and ends the exchange, for there is no router to open)
        if (theReply[0] == 1 && theRecognition.empty())
            NEHolePunchLog("the server relays the host's game");
        else
            NEHolePunchLog("the server did not recognise the host's keys (%lu bytes answered after %lu ms)",
                           (unsigned long)theRecognition.size(),
                           (unsigned long)(PlatTimeMilliseconds64() + (uint64_t)theSettings.mDataTimeout * 1000 - theKeysUntil));
        PlatSocketClose(theControl);
        return true;
    }
    if (sAwaitedLock == NULL) {   // (HostBind runs on the game's thread only: no second one makes them)
        sAwaitedLock = PlatMutexCreate();
        sArrival = PlatEventCreate(0, 0);
    }
    NEHolePunchHost* theHost = new NEHolePunchHost;
    theHost->mGameSocket = inSocket;
    theHost->mControl = theControl;
    memcpy(theHost->mKey, theKey, 4);
    theHost->mMembers = theMembers;
    theHost->mSettings = theSettings;
    // Stop any previous host worker before launching a new one.
    NEHolePunch::HostClose(PLAT_SOCKET_INVALID);
    sActiveHostCancel.store(false);
    sActiveHostSocket = inSocket;
    {
        std::lock_guard<std::mutex> theGuard(sActiveHostControlLock);
        sActiveHostControl = theControl;
    }
    PlatThread* theThread = PlatThreadCreate(NEHolePunchHostThread, theHost, 0, 0, NULL);
    if (theThread == NULL) {
        sActiveHostSocket = PLAT_SOCKET_INVALID;
        NEHolePunchCloseActiveControl(theControl);
        delete theHost;
        return true;
    }
    sActiveHostThread = theThread;
    NEHolePunchLog("the host is registered: %d joiner(s) will be let through", theMembers);
    return true;
}

bool NEHolePunch::JoinPort(PlatSocket inSocket, unsigned short& outPort, bool& outIsBound)
{
    const NEHolePunchSettings theSettings = NEHolePunchReadSettings();
    outIsBound = false;
    if (!theSettings.mIsOn)
        return false;
    outPort = theSettings.mGamePort;   // (the port when the server has nothing better)
    uint32_t theServer = 0;
    std::vector<unsigned short> theName;
    if (PlatSocketResolveIPv4(theSettings.mServer.c_str(), &theServer, 1) == 0 || !NEHolePunchLobbyName(theName))
        return true;
    PlatSocket theControl = NEHolePunchConnect(theServer, theSettings.mPort, theSettings.mDataTimeout);
    if (theControl == PLAT_SOCKET_INVALID)
        return true;
    std::vector<unsigned char> theData;
    if (NEHolePunchSendAll(theControl, NEHolePunchNameMessage(kJoinRegister, theName)) &&
        NEHolePunchReadMessage(theControl, theSettings.mDataTimeout, theData) && theData.size() == 10) {
        outPort = (unsigned short)(theData[4] | (theData[5] << 8));
        unsigned char theKey[4];
        memcpy(theKey, &theData[6], 4);
        PlatSockAddrIn theAny = NEHolePunchAddress(PLAT_INADDR_ANY, 0);
        if (PlatSocketBind(inSocket, &theAny)) {
            outIsBound = true;
            // (a datagram, as the host's keys are: sent again until the server confirms it)
            const uint64_t theKeyUntil = PlatTimeMilliseconds64() + (uint64_t)theSettings.mConfirmationTimeout * 1000;
            int32_t theAnswer = 0;
            do {
                NEHolePunchSendKey(inSocket, kJoinKey, theKey, theServer, theSettings.mPort);
                theAnswer = PlatSocketWait(theControl, PLAT_SOCKET_WAIT_READ, 500);
            } while (theAnswer == 0 && PlatTimeMilliseconds64() < theKeyUntil);
            unsigned char theConfirmation;
            if (theAnswer > 0)
                PlatSocketRecv(theControl, &theConfirmation, 1);
        }
        NEHolePunchLog("the server gave the host's port: %u", (unsigned)outPort);
    } else {
        NEHolePunchLog("the server gave no host: the game port %u", (unsigned)outPort);
    }
    PlatSocketShutdown(theControl, PLAT_SOCKET_SHUT_BOTH);
    PlatSocketClose(theControl);
    return true;
}
