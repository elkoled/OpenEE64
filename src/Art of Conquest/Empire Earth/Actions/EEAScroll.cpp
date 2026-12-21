// Art of Conquest's functions of Empire Earth/Actions/EEAScroll.cpp (tools/game_switch.py): the edge scroll's
// acceleration
#include <windows.h>
#include <atomic>
#include <chrono>

#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GERectangle.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/TMPoll.h"
#include "GEWindow.h"
#include "platform/PlatWindow.h"

#include "ee/EmpireEarth.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMouse.h"
#include "ee/EEUserInterface.h"
#include "ee/EEAction.h"
#include "ee/EEAScroll.h"
#include "ee/EEUIEGrabScroll.h"   // DEVIATION: EEGrabScrollHoldsGround
// the camera's scroll velocity, kept between the actions (0x4e5be4 / 0x4e5be0; provisional names)
static float sVelocityX;
static float sVelocityY;
static const float kMinimumSpeedFactor = 0.1f;      // 0x439070
static const float kScaleFactor = 0.1f;             // 0x43906c
static const float kAccelerationFactor = 0.01f;     // 0x439074

// FUNCTION: EXE 0x40470f
// Creates the edge-scroll action, not scrolling, with its 10 ms poll timer
EEAScroll::EEAScroll()
    : EEAction(false), mPoll(10, 0, false)
{
    this->mScrollLeft = false;
    this->mScrollRight = false;
    this->mScrollUp = false;
    this->mScrollDown = false;
    this->mElapsed = 0;
    this->mAccelerate = true;
}

// FUNCTION: EXE 0x40478e
// Scrolls the camera toward the active screen edges, accelerating up to the side-scroll speed setting
// the scroll speed comes through EEGameSettings::GetSideScrollSpeed() (inline)
void EEAScroll::Virtual4()
{
    float theMaxSpeed = gGamePreferences.mSettings.GetSideScrollSpeed() + 0.5f;
    float theMinSpeed = kMinimumSpeedFactor * theMaxSpeed;
    float theScale = (::gWorld.mCameraControl.mZoom + 0.5f) * this->mElapsed * kScaleFactor;
    float theAcceleration = this->mAccelerate ? this->mElapsed * kAccelerationFactor * theMaxSpeed : theMaxSpeed + theMaxSpeed;
    float theDX = 0.0f;
    float theDY = 0.0f;
    if (this->mScrollLeft) {
        if (sVelocityX > -theMinSpeed)
            sVelocityX = -theMinSpeed;
        sVelocityX -= theAcceleration;
        if (sVelocityX < -theMaxSpeed)
            sVelocityX = -theMaxSpeed;
        theDX = sVelocityX * theScale;
    } else if (this->mScrollRight) {
        if (sVelocityX < theMinSpeed)
            sVelocityX = theMinSpeed;
        sVelocityX += theAcceleration;
        if (sVelocityX > theMaxSpeed)
            sVelocityX = theMaxSpeed;
        theDX = sVelocityX * theScale;
    }
    if (this->mScrollDown) {
        if (sVelocityY > -theMinSpeed)
            sVelocityY = -theMinSpeed;
        sVelocityY -= theAcceleration;
        if (sVelocityY < -theMaxSpeed)
            sVelocityY = -theMaxSpeed;
        theDY = sVelocityY * theScale;
    } else if (this->mScrollUp) {
        if (sVelocityY < theMinSpeed)
            sVelocityY = theMinSpeed;
        sVelocityY += theAcceleration;
        if (sVelocityY > theMaxSpeed)
            sVelocityY = theMaxSpeed;
        theDY = sVelocityY * theScale;
    }
    if (theDX != 0.0f || theDY != 0.0f)
        ::gWorld.mCameraControl.Scroll(theDX, theDY);
}

// DEVIATION: not in the original. The edges the interface last found the pointer on (EEAScroll::Update), with
// whether the scroll accelerates, and when: the renderer scrolls by them while they are fresh (as Empire Earth's
// text: src/Empire Earth/Actions/EEAScroll.cpp)
static const unsigned long kEdgeLeft = 1, kEdgeRight = 2, kEdgeUp = 4, kEdgeDown = 8, kEdgeAccelerate = 16;
static std::atomic<unsigned long> sEdges;
static std::atomic<long long> sEdgeSeen;
static const long long kEdgeScrollFresh = 100000;   // microseconds
static const float kEdgeScrollPoll = 0.010f;   // seconds: the original's poll (the ctor's mPoll), Virtual4's step

static long long EdgeNow()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// DEVIATION: not in the original. Virtual4's step, by the renderer at each frame for the seconds since the frame
// before (EEGraphics::FrameStarting; ee/EEAScroll.h): the poll's periods Virtual4 took as its step (mElapsed:
// TMPoll::Poll's count of whole 10 ms periods, about 1 a step) are the frame's seconds in those periods. The original
// stepped the camera from the interface's thread once a 10 ms poll, between the frames: the view moved in steps. The
// velocities are reset here once no edge scrolls (Update did it)
void EEScrollEdges(float inSeconds)
{
    unsigned long theEdges = sEdges.load(std::memory_order_relaxed);
    if ((theEdges & (kEdgeLeft | kEdgeRight | kEdgeUp | kEdgeDown)) == 0 ||
        EdgeNow() - sEdgeSeen.load(std::memory_order_relaxed) > kEdgeScrollFresh) {
        sVelocityY = 0.0f;
        sVelocityX = 0.0f;
        return;
    }
    float theElapsed = inSeconds / kEdgeScrollPoll;
    float theMaxSpeed = gGamePreferences.mSettings.GetSideScrollSpeed() + 0.5f;
    float theMinSpeed = kMinimumSpeedFactor * theMaxSpeed;
    float theScale = (::gWorld.mCameraControl.mZoom + 0.5f) * theElapsed * kScaleFactor;
    float theAcceleration =
        (theEdges & kEdgeAccelerate) ? theElapsed * kAccelerationFactor * theMaxSpeed : theMaxSpeed + theMaxSpeed;
    float theDX = 0.0f;
    float theDY = 0.0f;
    if (theEdges & kEdgeLeft) {
        if (sVelocityX > -theMinSpeed)
            sVelocityX = -theMinSpeed;
        sVelocityX -= theAcceleration;
        if (sVelocityX < -theMaxSpeed)
            sVelocityX = -theMaxSpeed;
        theDX = sVelocityX * theScale;
    } else if (theEdges & kEdgeRight) {
        if (sVelocityX < theMinSpeed)
            sVelocityX = theMinSpeed;
        sVelocityX += theAcceleration;
        if (sVelocityX > theMaxSpeed)
            sVelocityX = theMaxSpeed;
        theDX = sVelocityX * theScale;
    }
    if (theEdges & kEdgeDown) {
        if (sVelocityY > -theMinSpeed)
            sVelocityY = -theMinSpeed;
        sVelocityY -= theAcceleration;
        if (sVelocityY < -theMaxSpeed)
            sVelocityY = -theMaxSpeed;
        theDY = sVelocityY * theScale;
    } else if (theEdges & kEdgeUp) {
        if (sVelocityY < theMinSpeed)
            sVelocityY = theMinSpeed;
        sVelocityY += theAcceleration;
        if (sVelocityY > theMaxSpeed)
            sVelocityY = theMaxSpeed;
        theDY = sVelocityY * theScale;
    }
    if (theDX != 0.0f || theDY != 0.0f)
        ::gWorld.mCameraControl.Scroll(theDX, theDY);
}

// FUNCTION: EXE 0x404935
// Updates which screen edges the mouse touches and the elapsed time; returns whether any edge scrolls
bool EEAScroll::Update(const GE2DPoint& inPoint)
{
    bool theScrolling = false;
    unsigned long theElapsed = 1;
    if (this->mPoll.GetIsRunning())
        theElapsed = this->mPoll.Poll();
    // Allow mouse edge-scrolling in full screen and inside a focused windowed client (using a small inner margin so
    // the pointer stops scrolling immediately once it leaves the window or focus moves to another app).
    const bool theFullScreen = gGamePreferences.mSettings.GetFullScreen();
    const bool theWindowedFocus = !theFullScreen && gGameWindow != NULL &&
                                  PlatWindowHasPointerFocus(gGameWindow->GetOSRepresentation()) != 0 &&
                                  inPoint.GetX() >= this->mEdges.GetLeft() &&
                                  inPoint.GetX() <= this->mEdges.GetRight() &&
                                  inPoint.GetY() >= this->mEdges.GetTop() &&
                                  inPoint.GetY() <= this->mEdges.GetBottom();
    if (!gMouse->mIsFrozen && !EEGrabScrollHoldsGround() && (theFullScreen || theWindowedFocus)) {
        const float theMargin = theFullScreen ? 0.0f : 12.0f;
        if (inPoint.GetX() <= this->mEdges.GetLeft() + theMargin) {
            theScrolling = true;
            this->mScrollLeft = true;
        } else {
            this->mScrollLeft = false;
        }
        if (inPoint.GetY() <= this->mEdges.GetTop() + theMargin) {
            theScrolling = true;
            this->mScrollUp = true;
        } else {
            this->mScrollUp = false;
        }
        if (inPoint.GetX() >= this->mEdges.GetRight() - theMargin) {
            theScrolling = true;
            this->mScrollRight = true;
        } else {
            this->mScrollRight = false;
        }
        if (inPoint.GetY() >= this->mEdges.GetBottom() - theMargin) {
            theScrolling = true;
            this->mScrollDown = true;
        } else {
            this->mScrollDown = false;
        }
    } else {
        this->mScrollLeft = false;
        this->mScrollRight = false;
        this->mScrollUp = false;
        this->mScrollDown = false;
    }
    // DEVIATION: the edges scroll at each frame (EEScrollEdges): their flags go to the renderer, which also resets
    // the velocities on a stop, and the action is not posted (the original posted it once a 10 ms poll, and Virtual4
    // stepped the camera)
    sEdges.store((this->mScrollLeft ? kEdgeLeft : 0) | (this->mScrollRight ? kEdgeRight : 0) |
                     (this->mScrollUp ? kEdgeUp : 0) | (this->mScrollDown ? kEdgeDown : 0) |
                     (this->mAccelerate ? kEdgeAccelerate : 0),
                 std::memory_order_relaxed);
    sEdgeSeen.store(EdgeNow(), std::memory_order_relaxed);
    if (theScrolling) {
        if (theElapsed > 0)
            this->mElapsed = theElapsed;
        if (!this->mPoll.GetIsRunning())
            this->mPoll.Start();
    } else if (this->mPoll.GetIsRunning()) {
        this->mPoll.Stop();
    }
    return theScrolling;
}
