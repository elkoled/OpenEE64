// C:\EEX\Empire Earth\Actions\EEAScroll.cpp (file name inferred: no __FILE__; RTTI class EEAScroll, vtable
// 0x43907c). The edge-scroll action: 0x470f..0x4a0b (EEASaveGame's dtor ends at 0x470f, EEAServerMigration's ctor
// starts at 0x4a0b). ctor, ??_G and the implicit dtor (first users: the ctor's vtable), Virtual4, Update.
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
#include "ee/EEModOverride.h"   // DEVIATION (AoC as a mod): the mark EE_OVERRIDABLE
#include "ee/EEUIEGrabScroll.h"   // DEVIATION: EEGrabScrollHoldsGround

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Actions/EEAScroll.cpp
// FUNCTION: EE 0x40509d
// Creates the edge-scroll action, not scrolling, with its 25 ms poll timer
// DEVIATION (AoC as a mod): opened for override: an expansion sets the edge scroll's poll (Art of Conquest: 10 ms, for
// its accelerating scroll)
EE_OVERRIDABLE(presentation)
EEAScroll::EEAScroll()
    : EEAction(false), mPoll(25, 0, false)
{
    this->mScrollLeft = false;
    this->mScrollRight = false;
    this->mScrollUp = false;
    this->mScrollDown = false;
    this->mElapsed = 0;
    this->mAccelerate = true;   // DEVIATION (AoC as a mod): AoC's member, unused by the base game
}
#endif   // EE_AOC

// SYNTHETIC: EXE 0x404764
// (the scalar deleting destructor; ICF: also EEAServerMigration's)

// FUNCTION: EXE 0x404780
// Destroys the edge-scroll action
EEAScroll::~EEAScroll()
{
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Actions/EEAScroll.cpp
// FUNCTION: EE 0x4050fc
// Scrolls the camera toward the active screen edges at a speed set by the side-scroll speed setting and the zoom
// the scroll speed comes through EEGameSettings::GetSideScrollSpeed() (inline)
// DEVIATION (AoC as a mod): opened for override: an expansion changes the feel of edge scrolling (acceleration to a top
// speed), which no data carries
EE_OVERRIDABLE(presentation)
void EEAScroll::Virtual4()
{
    float theScale = (gGamePreferences.mSettings.GetSideScrollSpeed() + 0.5f) * (::gWorld.mCameraControl.mZoom + 0.5f) *
                     this->mElapsed * 0.25f;
    float theDX = 0.0f;
    float theDY = 0.0f;
    if (this->mScrollLeft)
        theDX = -theScale;
    else if (this->mScrollRight)
        theDX = theScale;
    if (this->mScrollDown)
        theDY = -theScale;
    else if (this->mScrollUp)
        theDY = theScale;
    if (theDX != 0.0f || theDY != 0.0f)
        ::gWorld.mCameraControl.Scroll(theDX, theDY);
}
#endif   // EE_AOC

// DEVIATION: not in the original. The edges the interface last found the pointer on (EEAScroll::Update), and when:
// the renderer scrolls by them while they are fresh (a form that stops updating them, its pointer off the game, stops
// it). The edges themselves, not the action, which a form may free while the renderer reads
static const unsigned long kEdgeLeft = 1, kEdgeRight = 2, kEdgeUp = 4, kEdgeDown = 8;
static std::atomic<unsigned long> sEdges;
static std::atomic<long long> sEdgeSeen;
static const long long kEdgeScrollFresh = 100000;   // microseconds
static const float kEdgeScrollPoll = 0.025f;   // seconds: the original's poll (the ctor's mPoll)

static long long EdgeNow()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Actions/EEAScroll.cpp
// DEVIATION: not in the original. Virtual4's step for the seconds given, at a step each kEdgeScrollPoll seconds
// DEVIATION (AoC as a mod): opened for override: an expansion's edge scroll (its own speed and acceleration, which no
// data carries) is the renderer's at each frame too
EE_OVERRIDABLE(presentation)
void EEScrollEdges(float inSeconds)
{
    unsigned long theEdges = sEdges.load(std::memory_order_relaxed);
    if (theEdges == 0 || EdgeNow() - sEdgeSeen.load(std::memory_order_relaxed) > kEdgeScrollFresh)
        return;
    float theScale = (gGamePreferences.mSettings.GetSideScrollSpeed() + 0.5f) * (::gWorld.mCameraControl.mZoom + 0.5f) *
                     0.25f * (inSeconds / kEdgeScrollPoll);
    float theDX = 0.0f;
    float theDY = 0.0f;
    if (theEdges & kEdgeLeft)
        theDX = -theScale;
    else if (theEdges & kEdgeRight)
        theDX = theScale;
    if (theEdges & kEdgeDown)
        theDY = -theScale;
    else if (theEdges & kEdgeUp)
        theDY = theScale;
    if (theDX != 0.0f || theDY != 0.0f)
        ::gWorld.mCameraControl.Scroll(theDX, theDY);
}
#endif   // EE_AOC

#ifndef EE_AOC   // Art of Conquest: Empire Earth/Actions/EEAScroll.cpp
// FUNCTION: EE 0x4051a0
// Updates which screen edges the mouse touches and the elapsed time; returns whether any edge scrolls
// DEVIATION (AoC as a mod): opened for override: an expansion times edge scrolling by the real elapsed time and resets
// its speed on a stop, which no data carries
EE_OVERRIDABLE(presentation)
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
    // DEVIATION: the edges scroll at each frame (EEScrollEdges): their flags go to the renderer, and the action is not
    // posted (the original posted it once a 25 ms poll, and Virtual4 stepped the camera)
    sEdges.store((this->mScrollLeft ? kEdgeLeft : 0) | (this->mScrollRight ? kEdgeRight : 0) |
                     (this->mScrollUp ? kEdgeUp : 0) | (this->mScrollDown ? kEdgeDown : 0),
                 std::memory_order_relaxed);
    sEdgeSeen.store(EdgeNow(), std::memory_order_relaxed);
    if (theScrolling) {
        if (theElapsed > 0)
            this->mElapsed = 1;
        if (!this->mPoll.GetIsRunning())
            this->mPoll.Start();
    } else if (this->mPoll.GetIsRunning()) {
        this->mPoll.Stop();
    }
    return theScrolling;
}
#endif   // EE_AOC

// ICF-FOLDED: EXE 0x5720c6
// (no address of its own: folded into the shared `ret` body the vtable slot points at)
void EEAScroll::Virtual8()
{
}
