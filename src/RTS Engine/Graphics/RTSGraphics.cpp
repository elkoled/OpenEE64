// C:\EEX\RTS Engine\Graphics\RTSGraphics.cpp (__FILE__ 0x4be990). The graphics thread's engine side (RTTI
// RTSGraphics, vtable 0x441c50): 0x11a1cc..0x11ab55 (the ctor to vector<RTSRenderObject*>::push_back; RTSMouse.cpp's
// key chain starts at 0x11ab55). Unit flags: the exe's module set.
#include <windows.h>
#include <chrono>
#ifndef _WIN32
#include <time.h>
#endif

#include "lle/LowLevelEngine.h"
#include "lle/UConfig.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/GEMovie.h"
#include "lle/GEPixelPack.h"
#include "lle/FSFileSpec.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/SEMixer.h"
#include "lle/Input System.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"

#include "ee/EmpireEarth.h"
#include "ee/EEUserInterface.h"
#include "ee/EEGameSound.h"
#include "ee/EEMouse.h"
#include "ee/RTSGraphics.h"
#include "ee/EEPhysics.h"   // DEVIATION: gPhysics (a game being played: Main, RTSFrameSlot)

// FUNCTION: EXE 0x51a1cc
// Creates the graphics thread, paused, drawing a rasterizer screen with the mouse and UI, and waits until it runs
RTSGraphics::RTSGraphics(GERasterizer* inRasterizer, unsigned long inScreen, RTSMouse* inMouse,
                         UIManager* inUIManager, bool inIsFullScreen, long inThreadPriority)
{
    ESVERIFY_AT(TSScheduler::CreateEvent(this->mRenderNow, false) == keseOK, 72);
    ESVERIFY_AT(TSScheduler::CreateEvent(this->mThreadCreated) == keseOK, 73);
    ESVERIFY_AT(TSScheduler::CreateEvent(this->mThreadDone) == keseOK, 74);
    this->mRasterizer = inRasterizer;
    this->mSurface = inRasterizer->GetSecondarySurface(inScreen);
    this->mMouse = inMouse;
    this->mUIManager = inUIManager;
    this->mMovieDoneEvent = NULL;
    this->mScreen = inScreen;
    this->mMovie = NULL;
    this->mL50 = 0;
    this->mB54 = false;
    this->mIsMoviePlaying = false;
    this->mIsPaused = true;
    this->mIsQuitting = false;
    this->mIsPausePending = false;
    this->mIsResumePending = false;
    this->mIsWindowed = !inIsFullScreen;
    this->mIsSlowPlayback = false;
    this->mShowOverdraw = false;
    for (GESurface* theSurface = this->mSurface; theSurface != NULL; theSurface = theSurface->GetAttachedSurface(0)) {
        this->mU38 = theSurface;
        if (theSurface->GetAttachedSurfaceCount() == 0 || this->mU38->GetAttachedSurface(0)->GetType() == kSurfaceZBuffer) {
            break;
        }
    }

    ESVERIFY_AT(TSScheduler::CreateThread(this->mThread, RTSGraphics::Main, (void*)this) == keseOK, 111);
    ESVERIFY_AT(this->mThread->SetPriority(inThreadPriority) == keseOK, 112);
    this->mThreadCreated->Wait(kTSWaitInfinite);
    this->mThread->SetName(gGraphicsThreadName);
}

// SYNTHETIC: EXE 0x51a34c
// (the scalar deleting destructor)

// FUNCTION: EXE 0x51a368
// Destroys the graphics thread and its events, releasing any movie
RTSGraphics::~RTSGraphics()
{
    if (this->mMovie != NULL) {
        this->mMovie->Dereference();
        this->mMovie = NULL;
    }
    if (this->mLobbyFrame != NULL) {
        this->mLobbyFrame->Dereference();
        this->mLobbyFrame = NULL;
    }
    TSScheduler::DestroyEvent(this->mRenderNow);
    TSScheduler::DestroyEvent(this->mThreadCreated);
    TSScheduler::DestroyEvent(this->mThreadDone);
    TSScheduler::DestroyThread(this->mThread);
}

// FUNCTION: EXE 0x51a3af
// Tells every render object a frame is starting
void RTSGraphics::FrameStarting()
{
    for (unsigned long i = 0; i < this->mRenderObjects.size(); i++) {
        this->mRenderObjects[i]->FrameStarting();
    }
}

// port: config.ini's [Graphics] "Frame Limit": at most that many frames a second while a game is played (0, the
// default: none; the presentation's vertical sync paces the frames). Each frame has a slot, the time it is presented
// at: a steady beat at the limit (a frame that starts after its slot starts the beat again a period on). The frame
// waits for its slot just before it is presented (RTSFrameReady) and the camera moves by the time from slot to slot
// (gRTSFrameClock, EEGraphics::FrameStarting): on a variable-refresh display (G-Sync, FreeSync), which shows a frame
// when it is presented, each frame's motion is its time on the screen
double gRTSFrameClock = 0.0;     // the frame's time (seconds, steady clock): its slot, or its start without a limit
bool gRTSFrameLimited = false;   // the frame has a slot (a limit is set and a game is being played)
static double sFrameLimit = -1.0;   // frames a second (0: none; -1: config.ini not read yet)
static double sFrameSlot = 0.0;     // the slot of the frame being made (0: none)

static double RTSFrameNow()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// The frame's slot, before it is made (RTSGraphics::Main)
static void RTSFrameSlot()
{
    if (sFrameLimit < 0.0) {
        UConfig theConfig;
        long theValue = 0;
        if (theConfig.GetValue("Graphics", "Frame Limit", theValue) != kErrorOK)
            theConfig.SetValue("Graphics", "Frame Limit", theValue);   // missing: 0, written so that the file lists it
        sFrameLimit = theValue > 0 ? (double)theValue : 0.0;
    }
    double theNow = RTSFrameNow();
    gRTSFrameLimited = sFrameLimit > 0.0 && gPhysics != NULL && gPhysics->mTimerRunning;
    if (!gRTSFrameLimited) {
        sFrameSlot = 0.0;
        gRTSFrameClock = theNow;
        return;
    }
    double theSlot = gRTSFrameClock + 1.0 / sFrameLimit;
    if (theSlot < theNow || theSlot > theNow + 0.1)   // (late already, or the first frame of a while: from now on)
        theSlot = theNow + 1.0 / sFrameLimit;
    sFrameSlot = theSlot;
    gRTSFrameClock = theSlot;
}

// The frame is about to be presented: it waits for its slot (RTSGraphics::Render)
static void RTSFrameReady()
{
    if (sFrameSlot == 0.0)
        return;
    double theNow = RTSFrameNow();
    while (theNow < sFrameSlot) {
        double theRemain = sFrameSlot - theNow;
#ifdef _WIN32
        Sleep(theRemain > 0.002 ? 1 : 0);
#else
        if (theRemain > 0.0015)
            PlatSleep(1);
        else
            PlatSleep(0);
#endif
        theNow = RTSFrameNow();
    }
    sFrameSlot = 0.0;
}

// FUNCTION: EXE 0x51a3d5
// Runs the graphics thread: handles posted messages and, unless paused, quitting or suspended, updates the mouse and
// renders a frame, every millisecond; signals when it ends
unsigned long RTSGraphics::Main(void* inGraphics)
{
    RTSGraphics* theGraphics = static_cast<RTSGraphics*>(inGraphics);
    unsigned long theMessage;
    void* theParameter1;
    void* theParameter2;
    theGraphics->mThreadCreated->Set();
    UMSetFloatingPointPrecision(kFPPrecision24);
    while (!theGraphics->mIsQuitting) {
        long theResult = theGraphics->mThread->Receive(theMessage, theParameter1, theParameter2);
        if (UMGetFloatingPointPrecision() != kFPPrecision24)
            UMSetFloatingPointPrecision(kFPPrecision24);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        if (theResult == kErrorOK)
            theGraphics->HandleMessage(theMessage, theParameter1, theParameter2);
        bool theRendered = false;   // DEVIATION: a game's frame was rendered (the yield below)
        double theFrameStart = RTSFrameNow();
        if (!EELobbyIsShown() && !theGraphics->mIsPaused && !theGraphics->mIsQuitting) {
            gMouse->mInputLock->Enter();
            gISMouse->RefreshXY();
            gMouse->Update();
            gMouse->mInputLock->Leave();
            RTSFrameSlot();
            theGraphics->Render(true, true);
            // (a frame of a game being played, its simulation's timer running, that the presentation paced: one that
            // took 2 ms or more; a load takes the locks a frame holds often, and its frames sleep as before)
            theRendered = gPhysics != NULL && gPhysics->mTimerRunning && RTSFrameNow() - theFrameStart >= 0.002;
        } else if (EELobbyIsShown() && !theGraphics->mIsQuitting) {
            theGraphics->RenderLobby();   // port: the lobby is drawn into the game's window
        }
        // DEVIATION: a pause or a resume that is asked for is taken at once, not after the sleep (windowed mode:
        // the size of a window whose edge is dragged waits for both, EEUserInterface::ResizeWindow)
        if (theGraphics->mIsPausePending || theGraphics->mIsResumePending)
            continue;
        // Win32 Sleep, not PlatSleep: the test harness's time shim caps the frame rate at the Sleep import by the
        // caller's return address (inside RTSGraphics::Main; tools/harness/timeshim.c), which a wrapper would hide.
        // DEVIATION: after a game's frame the thread yields (Sleep(0)) for 0.15 ms, and on, for at most 2 ms, while a
        // writer waits for a read/write lock (the world's: the simulation, a load): the other threads' turn at the
        // locks the next frame takes at once, as a waiter needs tens of microseconds to wake. Sleep(1) waited a timer
        // tick, 1 to 2 ms of each frame; the presentation's vertical sync paces the frames. Any other pass (a load, a
        // menu, a paused game, the lobby) sleeps as before
        if (theRendered) {
            double theStart = RTSFrameNow();
            for (;;) {
#ifdef _WIN32
                Sleep(0);
#else
                // Avoid a 100%-CPU sched_yield spin on macOS/POSIX that starves background audio/UI apps.
                struct timespec thePause = {0, 150000};
                nanosleep(&thePause, NULL);
#endif
                double theGone = RTSFrameNow() - theStart;
                if (theGone >= 0.002 || (theGone >= 0.00015 && TSReadWriteLock::GetWritersWaiting() == 0))
                    break;
            }
        } else {
#ifdef _WIN32
            Sleep(1);
#else
            PlatSleep(1);
#endif
        }
    }
    theGraphics->mThreadDone->Set();
    return 0;
}

// FUNCTION: EXE 0x51a4c9
// Removes the last render object
void RTSGraphics::PopRenderObject()
{
    this->mRenderObjects.pop_back();
}

// FUNCTION: EXE 0x51a4d1
// Adds a render object, drawn after the others
void RTSGraphics::PushRenderObject(RTSRenderObject* inObject)
{
    this->mRenderObjects.push_back(inObject);
}

// FUNCTION: EXE 0x51a4e1
// Handles a graphics thread message: quit, pause/resume, the render object list, rasterizer and UI changes, vsync,
// movie start/stop (sound muted while it plays) and the debug display modes
void RTSGraphics::HandleMessage(unsigned long inMessage, void* inParameter1, void* inParameter2)
{
    // NEAR (docs/REJECTED.md): the original pushes/stores the bool messages' parameter unnormalised (0x11a50f
    // `push [ebp+0xc]`, 0x11a6aa `mov [esi+0x10], bl`); `(bool)inParameter1` would be exact but is a re-typing read
    // (rejected by the owner, 2026-10-24). The real signature is still to be found.
    switch (inMessage) {
    case kThreadMessageQuit:
        this->mIsQuitting = true;
        break;
    case 0x40b:
        this->mRasterizer->SetWaitForVSync((bool)inParameter1, this->mScreen);
        break;
    case 0x402:
        this->mIsPausePending = false;
        this->mIsPaused = true;
        break;
    case 0x403:
        this->mIsResumePending = false;
        this->mIsPaused = false;
        break;
    case 0x404:
        this->PushRenderObject(static_cast<RTSRenderObject*>(inParameter1));
        break;
    case 0x405:
        this->PopRenderObject();
        break;
    case 0x406:
        this->mRenderObjects.clear();
        break;
    case 0x407:
        this->mRasterizer = static_cast<GERasterizer*>(inParameter1);
        this->mScreen = (unsigned long)reinterpret_cast<intptr_t>(inParameter2);
        break;
    case 0x409:
        this->mUIManager = static_cast<UIManager*>(inParameter1);
        break;
    case 0x408:
        this->mB54 = (bool)inParameter1;
        if (!this->mB54 && this->mUIManager != NULL && this->mUIManager->GetCurrentForm() != NULL) {
            this->mUIManager->RedrawAll();
        }
        break;
    case 0x40c: {
        FSFileSpec* theFile = static_cast<FSFileSpec*>(inParameter1);
        this->mMovie = this->mRasterizer->CreateMovie(*theFile, this->mScreen);
        this->mSavedConductorVolume = gConductor->GetConductor().GetVolume();
        this->mSavedMasterVolume = gSoundManager->GetMasterVolume();
        gConductor->GetConductor().SetVolume(0.0f);
        gSoundManager->SetMasterVolume(0.0f);
        if (theFile != NULL) {
            delete theFile;
        }
        break;
    }
    case 0x40d:
        if (this->mMovie != NULL) {
            this->mMovie->Stop();
            while (this->mMovie->GetIsPlaying()) {
#ifdef _WIN32
                Sleep(1);   // Win32 Sleep (see Main): HandleMessage may be inlined into Main
#else
                PlatSleep(1);
#endif
            }
            this->mIsMoviePlaying = false;
            this->mMovie->Dereference();
            this->mMovie = NULL;
        }
        gUserInterface->PostMovieDone(this->mMovieDoneEvent);
        // release the done event once and forget it (a stop after the movie had ended used to post and release
        // the already released event again)
        if (this->mMovieDoneEvent != NULL) {
            this->mMovieDoneEvent->Dereference();
            this->mMovieDoneEvent = NULL;
        }
        gConductor->GetConductor().SetVolume(this->mSavedConductorVolume);
        gSoundManager->SetMasterVolume(this->mSavedMasterVolume);
        break;
    case 0x40a:
        this->mIsSlowPlayback = (bool)inParameter1;
        break;
    case 0x40e:
        this->mRasterizer->SetDisplayOverdrawMode((bool)inParameter1, this->mScreen);
        this->mShowOverdraw = (bool)inParameter1;
        break;
    case 0x40f:
        this->mRasterizer->SetDisplayNoTextureMode((bool)inParameter1, this->mScreen);
        break;
    }
}

// FUNCTION: EXE 0x51a703
// Restores the screen's lost surfaces; returns the result
long RTSGraphics::RestoreSurfaces()
{
    return this->mRasterizer->GetScreen(this->mScreen)->RestoreAllSurfaces();
}

// FUNCTION: EXE 0x51a71c
// Draws one frame: the movie's frame while it plays (finishing it when it ends), else every render object's scene;
// then the mouse pointer and the flip as asked; restores lost surfaces on failure
void RTSGraphics::Render(bool inDrawMouse, bool inShowScene)
{
    GE2DPoint theOrigin(0.0f, 0.0f);
    // DEVIATION: the pointer is drawn only while the game draws its own (RTSMouseGameDrawsPointer): taken once, for
    // the frame's draw and its restore together
    const bool theDrawMouse = inDrawMouse && RTSMouseGameDrawsPointer();
    long theResult;
    if (this->mMovie != NULL && ((this->mMovie->GetIsReady() && this->mMovie->GetIsPlaying()) || this->mMovie->GetJustStarted())) {
        this->mIsMoviePlaying = true;
        theResult = this->mMovie->RenderFrame();
    } else {
        if (this->mMovie != NULL && !this->mMovie->GetIsPlaying()) {
            this->mMovie->Dereference();
            this->mMovie = NULL;
            this->mIsMoviePlaying = false;
            gUserInterface->PostMovieDone(this->mMovieDoneEvent);
            // release the done event once and forget it (a later stop used to release it again)
            if (this->mMovieDoneEvent != NULL) {
                this->mMovieDoneEvent->Dereference();
                this->mMovieDoneEvent = NULL;
            }
            gConductor->GetConductor().SetVolume(this->mSavedConductorVolume);
            gSoundManager->SetMasterVolume(this->mSavedMasterVolume);
        }
        this->FrameStarting();
        this->SceneStarting();
        if (this->mShowOverdraw) {
            this->mRasterizer->Clear(GEColor(0.0f, 0.0f, 0.0f), this->mRasterizer->GetViewport(this->mScreen).GetViewRectangle(),
                               this->mScreen);
        }
        EELobbyLock();
        if (!EELobbyIsShown()) {
            theResult = this->mRasterizer->BeginScene(this->mSurface, this->mScreen);
            if (theResult == kErrorOK) {
                this->RenderScene();
                theResult = this->mRasterizer->EndScene(this->mScreen);
            }
        } else {
            theResult = 5;
        }
        EELobbyUnlock();
        this->FrameDone();
        this->mSurface->TextUnlock();
    }
    if (theResult == kErrorOK) {
        if (theDrawMouse) {
            this->mMouse->BeginFrame();
            this->mMouse->SaveUnder(this->mSurface, theOrigin);
            this->mMouse->Draw(this->mSurface, theOrigin);
        }
        if (inShowScene) {
            RTSFrameReady();   // port: the frame limit's slot ([Graphics] "Frame Limit")
            EELobbyLock();
            if (!EELobbyIsShown()) {
                this->mRasterizer->ShowScene(this->mScreen);
            }
            EELobbyUnlock();
        }
        if (theDrawMouse) {
            // port: this frame's own save-under goes back (the windowed restore) in full screen too. GX presents a
            // copy of the back buffer and keeps it (Flip swaps no buffers), so the full-screen restore of the previous
            // record, which a DirectDraw flip chain needs, put back a stale rectangle: the mouse-pointer thread's save
            // of the screen (white) or the previous frame's save, which held the pointer drawn the frame before
            this->mMouse->RestoreUnder(this->mU38, theOrigin, true);
            this->mMouse->EndFrame();
        }
    } else if (theResult == kErrorFailed) {
        this->RestoreSurfaces();
    }
}

// port: the frame while the WON lobby is shown (it was a GDI window over the game's): gives the lobby the back
// buffer's size, packs a new lobby frame into a system-memory surface in the back buffer's format (as the movie
// player does), copies it to the back buffer (stretched while the lobby still has the old size) and shows it; an
// unchanged frame is shown again every 100 ms. Lock order: EELobbyLock, then the lobby's frame lock.
void RTSGraphics::RenderLobby()
{
    // the lock from the start: a change between full screen and a window sets the screen up again under it
    // (EEUserInterface::SwitchScreen), and the back buffer is asked for only once it is held
    EELobbyLock();
    GESurface* theTarget = EELobbyIsShown() ? this->mRasterizer->GetSecondarySurface(this->mScreen) : NULL;
    if (theTarget == NULL) {
        EELobbyUnlock();
        return;
    }
    bool theChanged = false;
    if (theTarget->GetWidth() != this->mLobbySecondaryWidth || theTarget->GetHeight() != this->mLobbySecondaryHeight) {
        this->mLobbySecondaryWidth = theTarget->GetWidth();
        this->mLobbySecondaryHeight = theTarget->GetHeight();
        theChanged = true;
        EELobbyFitSurface();   // port: the lobby is laid out at the picture's new size (it signals the lobby's
                               // thread and waits for nothing)
    }
    const uint32_t* thePixels;
    int theWidth, theHeight, thePitch;
    uint32_t theSerial;
    if (EELobbyLockFrame(thePixels, theWidth, theHeight, thePitch, theSerial)) {
        if (this->mLobbyFrame != NULL &&
            (this->mLobbyFrame->GetWidth() != (unsigned long)theWidth ||
             this->mLobbyFrame->GetHeight() != (unsigned long)theHeight ||
             this->mLobbyFrame->GetPixelFormat() != theTarget->GetPixelFormat())) {
            this->mLobbyFrame->Dereference();
            this->mLobbyFrame = NULL;
        }
        if (this->mLobbyFrame == NULL && theWidth > 0 && theHeight > 0) {
            GESurfaceDescription theDescription;
            theDescription.mType = kSurfaceSystemMemory;
            theDescription.mPixelFormat = theTarget->GetPixelFormat();
            theDescription.mPixelDepth = theTarget->GetPixelDepth();
            theDescription.mSurfaceVolatility = 0;
            theDescription.mWidth = (unsigned long)theWidth;
            theDescription.mHeight = (unsigned long)theHeight;
            theDescription.m14 = 0;
            theDescription.mMipLevelCount = 0;
            theDescription.mIs3DRenderable = false;
            theDescription.mIsTransparencyEnabled = false;
            if (this->mRasterizer->GetScreen(this->mScreen)->CreateSurface(theDescription, &this->mLobbyFrame) != kErrorOK)
                this->mLobbyFrame = NULL;
            theChanged = true;
        }
        if (this->mLobbyFrame != NULL && (theChanged || theSerial != this->mLobbySerial) &&
            this->mLobbyFrame->Lock() == kErrorOK) {
            unsigned char* theRow = this->mLobbyFrame->GetMemoryAddress();
            unsigned long theFormat = this->mLobbyFrame->GetPixelFormat();
            const unsigned char* theSource = reinterpret_cast<const unsigned char*>(thePixels);
            for (int y = 0; y < theHeight; y++, theRow += this->mLobbyFrame->GetBytesPerRow())
                GEPackBGRXRow(theSource + (size_t)y * thePitch, theRow, (unsigned long)theWidth, theFormat);
            this->mLobbyFrame->Unlock();
            this->mLobbySerial = theSerial;
            theChanged = true;
        }
        EELobbyUnlockFrame();
    }
    unsigned long theTime = TMGetTime();
    if (this->mLobbyFrame != NULL && (theChanged || theTime - this->mLobbyShownTime >= 100)) {
        GERectangle theSource(0.0f, 0.0f, (float)this->mLobbyFrame->GetWidth(), (float)this->mLobbyFrame->GetHeight());
        // the lobby's surface has the picture's size (EELobbyFitSurface) and is copied pixel for pixel; one that
        // has not followed a new size yet is scaled uniformly to fit,
        // centred, with black bars (PlatWindowManager::ScaleToSurface maps the pointer back the same way)
        float theTargetWidth = (float)theTarget->GetWidth(), theTargetHeight = (float)theTarget->GetHeight();
        float theFrameWidth = (float)this->mLobbyFrame->GetWidth(), theFrameHeight = (float)this->mLobbyFrame->GetHeight();
        float theScale = (std::min)(theTargetWidth / theFrameWidth, theTargetHeight / theFrameHeight);
        float theLeft = (float)(int)((theTargetWidth - theFrameWidth * theScale) / 2.0f);
        float theTop = (float)(int)((theTargetHeight - theFrameHeight * theScale) / 2.0f);
        GERectangle theDestination(theLeft, theTop, theLeft + theFrameWidth * theScale, theTop + theFrameHeight * theScale);
        if (theLeft > 0.0f || theTop > 0.0f)
            this->mRasterizer->Clear(GEColor(0.0f, 0.0f, 0.0f), GERectangle(0.0f, 0.0f, theTargetWidth, theTargetHeight),
                                     this->mScreen);
        long theResult = this->mLobbyFrame->CopyTo(theTarget, theSource, theDestination, false);
        if (theResult == kErrorOK)
            theResult = this->mRasterizer->ShowScene(this->mScreen);
        if (theResult == kErrorFailed)
            this->RestoreSurfaces();
        this->mLobbyShownTime = theTime;
    }
    EELobbyUnlock();
}

// FUNCTION: EXE 0x51a8fb
// Tells every render object a scene is starting
void RTSGraphics::SceneStarting()
{
    for (unsigned long i = 0; i < this->mRenderObjects.size(); i++) {
        this->mRenderObjects[i]->SceneStarting();
    }
}

// FUNCTION: EXE 0x51a922
// Resets the alpha test reference to 0 and has every render object draw its scene
void RTSGraphics::RenderScene()
{
    this->mRasterizer->SetAlphaTestingRefValue(0.0f, this->mScreen);
    for (unsigned long i = 0; i < this->mRenderObjects.size(); i++) {
        this->mRenderObjects[i]->RenderScene();
    }
}

// FUNCTION: EXE 0x51a95d
// Tells every render object the frame is done
void RTSGraphics::FrameDone()
{
    for (unsigned long i = 0; i < this->mRenderObjects.size(); i++) {
        this->mRenderObjects[i]->FrameDone();
    }
}

// FUNCTION: EXE 0x51a984
// Asks the graphics thread to remove every render object
void RTSGraphics::PostClearRenderObjects()
{
    this->mThread->Post(0x406, NULL, NULL, true);
}

// FUNCTION: EXE 0x51a999
// Asks the graphics thread to quit and waits until it has
void RTSGraphics::Shutdown()
{
    this->mThread->Post(kThreadMessageQuit, NULL, NULL, true);
    this->mThreadDone->Wait(kTSWaitInfinite);
}

// FUNCTION: EXE 0x51a9bd
// Asks the graphics thread to pause rendering (message 0x402) once a pending resume is handled; returns the post result
long RTSGraphics::PostPause()
{
    while (this->mIsResumePending) {
        PlatSleep(1);
    }
    this->mIsPausePending = true;
    return this->mThread->Post(0x402, NULL, NULL, true);
}

// FUNCTION: EXE 0x51a9ea
// Asks the graphics thread to play a movie file (a copy the thread deletes), keeping a reference to the done event
long RTSGraphics::PlayMovie(const FSFileSpec& inFile, UReferenceCounter* inMovieDoneEvent)
{
    FSFileSpec* theFile = new FSFileSpec(inFile);
    if (inMovieDoneEvent != NULL) {
        inMovieDoneEvent->Reference();
    }
    this->mMovieDoneEvent = inMovieDoneEvent;
    return this->mThread->Post(0x40c, theFile, NULL, true);
}

// FUNCTION: EXE 0x51aa38
// Asks the graphics thread to add a render object
void RTSGraphics::PostPushRenderObject(RTSRenderObject* inObject)
{
    this->mThread->Post(0x404, inObject, NULL, true);
}

// FUNCTION: EXE 0x51aa51
// Asks the graphics thread to set the slow-playback flag (message 0x40a)
void RTSGraphics::PostSetFlag5B(bool inFlag)
{
    this->mThread->Post(0x40a, (void*)inFlag, NULL, true);
}

// FUNCTION: EXE 0x51aa6c
// Asks the graphics thread to switch to another rasterizer and screen
void RTSGraphics::PostSetRasterizer(GERasterizer* inRasterizer, unsigned long inScreen)
{
    this->mThread->Post(0x407, inRasterizer, reinterpret_cast<void*>(inScreen), true);
}

// FUNCTION: EXE 0x51aa87
// Asks the graphics thread to set its flag +0x54 (message 0x408); clearing it redraws the whole UI
void RTSGraphics::PostSetFlag54(bool inFlag)
{
    this->mThread->Post(0x408, (void*)inFlag, NULL, true);
}

// FUNCTION: EXE 0x51aaa2
// Asks the graphics thread to resume rendering (message 0x403) once a pending pause is handled
void RTSGraphics::PostResume()
{
    while (this->mIsPausePending) {
        PlatSleep(1);
    }
    this->mIsResumePending = true;
    this->mThread->Post(0x403, NULL, NULL, true);
}

// FUNCTION: EXE 0x51aacf
// Asks the graphics thread to stop the movie, report it done and restore the sound volumes
void RTSGraphics::PostStopMovie()
{
    this->mThread->Post(0x40d, NULL, NULL, true);
}

// FUNCTION: EXE 0x51aae4
// Sets the surface to draw on and, for the mouse, the last surface of its attached chain before the z-buffer
void RTSGraphics::SetSurface(GESurface* inSurface)
{
    this->mSurface = inSurface;
    for (GESurface* theSurface = inSurface; theSurface != NULL; theSurface = theSurface->GetAttachedSurface(0)) {
        this->mU38 = theSurface;
        if (theSurface->GetAttachedSurfaceCount() == 0 || this->mU38->GetAttachedSurface(0)->GetType() == kSurfaceZBuffer) {
            break;
        }
    }
}

// TEMPLATE: EXE 0x51ab29
// std::vector<RTSRenderObject*>::push_back (first user 0x11a4d1)
