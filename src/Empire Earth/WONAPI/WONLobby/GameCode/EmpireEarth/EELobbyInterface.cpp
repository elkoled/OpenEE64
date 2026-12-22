// C:\EEX\Empire Earth\WONAPI\WONLobby\GameCode\EmpireEarth\EELobbyInterface.cpp (file name inferred: no __FILE__;
// the gEELobbyInterface_* texts are its strings and it sorts between EELobbyInit.cpp and EELobbyMisc.cpp). The
// game's side of the external lobby: the lobby windows' globals, the game options read back from the lobby game,
// the local address, opening and closing the lobby through EEALobbyAction, the game-done event: 0x696aaa..0x697ee7
// (EELobbyOpen 0x6972c6 emits the ??_G of EELobbySoundDecoder 0x697dc5 and MSNativeIcon 0x697531).
// port: the lobby no longer has windows of its own. Its windows are rectangles of one lobby surface
// (ee/wonapi/WONLobbyPlatform.h) the size of the back buffer; the graphics thread shows its frames in the game's
// window while the lobby is shown (RTSGraphics::RenderLobby), on every system.
#include <windows.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <string>
#include <list>

#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/Graphics Engine.h"   // port: GEUnpackRed.. (EELobbyTakeGamePointer)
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
#include "lle/FSFileSpec.h"
#include "lle/UResourceFile.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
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
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NEProtocol.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/NESynchronousServer.h"
#include "lle/NESynchronousClient.h"

#include "ee/EmpireEarth.h"
#include "ee/EECommunications.h"
#include "ee/EEGameOptions.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEMouse.h"
#include "ee/EEClient.h"
#include "ee/EEServer.h"
#include "ee/EEWonNet.h"
#include "ee/EEUIManager.h"
#include "ee/EEUserInterface.h"
#include "ee/EEAction.h"
#include "ee/EEMessage.h"
#include "ee/EEStringIDs.h"
#include "ee/wonapi/WONLobbyResource.h"
#include "ee/wonapi/WONLobbyGUI.h"
#include "../../../../../Low-Level Engine/Network Engine/TCP Protocol/NEHolePunch.h"   // DEVIATION: EELobbyHostGame
#include "ee/wonapi/WONLobbyPlatform.h"
#include "ee/RTSGraphics.h"
#include "platform/PlatWindow.h"
#include "ee/wonapi/EELobbyGameCode.h"
#include "ee/wonapi/EELobbySound.h"
#include "ee/EEModJoinTransfer.h"   // DEVIATION (mods' synced files): a join begins
#include "ee/EEGameOptionChoices.h"   // DEVIATION: the map sizes' list, the mods' too

using namespace WONAPI;

SmartPtr<PlatWindowManager> gEELobbyRootWindow;          // 0x965894
SmartPtr<Window> gEELobbyPlatformWindow;  // 0x965890

static WONAPICoreEx* gEELobbyWindowManager;      // 0x965898
static bool gEELobbyOpen;                   // 0x96589c
static bool gEELobbyShown;                  // 0x96589d
static bool gEELobbyClosing;                // 0x96589e
static long sEELobbyHeight;                 // 0x965888
static long sEELobbyWidth;                  // 0x96588c
// port: the lobby's screens are laid out for 1024x768 at the least (the original switched the display mode to it).
// The lobby draws into a frame of the size of the game's picture, at the menus' UI scale (EELobbyFitSurface): its
// own layout spreads over what the scale leaves of a larger window
static const int kEELobbySurfaceWidth = 1024;
static const int kEELobbySurfaceHeight = 768;
static bool gEELobbyGameDone;               // 0x9658a0
static unsigned long sEELobbyStartTime;     // 0x9658a8

void EELobbySlotToPlayer(EEGameOptionsPlayer& outPlayer, EELobbyPlayerSlot* inSlot);
void EELobbyFillPlayers(EEGameOptionsPlayer& outMyPlayer);
void EELobbyFillGameOptions(EEGameOptionsPlayer& outMyPlayer);
void EELobbySyncNetworkAdapter();
extern char gEmptyString[];                 // 0x8e5b98 (pooled ""; as EEWonNet.cpp declares it)
extern EEGameOptions& gLobbyGameOptions;    // 0x93030c (the lobby defaults; as EEGameOptions.cpp declares it)
void EELobbyInit();                         // 0x695511 (EELobbyInit.cpp)
void EELobbyFitSurface();
void EELobbyOpen();
void EELobbyPostAction(void (*inFunc)());
void EELobbyShow(bool inFlag);
void EELobbyRunLoop();
void EELobbyStartHostedGame();
void EELobbyJoinGame();
void EELobbyHide();
void EELobbyRunSierraUpdate();
void EELobbyShowGameScreen();
void EELobbyLock();
void EELobbyUnlock();
void EELobbyReturnFromGame();
void EELobbyPostReturnFromGame();
bool EEIsLobbyOpen();
bool EELobbyIsShown();
bool EELobbyRunConnectDialog();
void EELobbyShutdown();

// the game's actions the lobby posts to the user interface: one function to call (vtable 0x84c6c4)
class EEALobbyAction : public EEAction {
public:
    EEALobbyAction(void (*inFunc)()) : mFunc(inFunc) {}
    virtual void Virtual4() { this->mFunc(); }  // +0x04 0x2972c3
    virtual void Virtual8() {}              // +0x08 (ICF-folded 0x1720c6)

    void (*mFunc)();                        // +0x0c
};

// the lobby form's open event once a game is done (vtable 0x84c6e8; ??_G ICF-folded 0x5e60e7)
class EELobbyGameDoneEvent : public UIEvent {
public:
    EELobbyGameDoneEvent() : mCount(0) {}
    virtual ~EELobbyGameDoneEvent() {}
    virtual long ProcessEvent(UIForm* inForm, UIEntity* inEntity);

    long mCount;                            // +0x0c
};

// FUNCTION: EXE 0x696b06
// Copies all 16 lobby player slots into the game options' players and returns the local player's entry
void EELobbyFillPlayers(EEGameOptionsPlayer& outMyPlayer)
{
    bool theRandom;
    int i;
    EELobbyGame* theGame = static_cast<EELobbyGame*>(GetMyLobbyGame());
    if (theGame == NULL)
        return;
    theRandom = theGame->HasGameFile();
    for (i = 0; i < 16; i++) {
        EEGameOptionsPlayer thePlayer;
        EELobbySlotToPlayer(thePlayer, theGame->GetPlayerSlot(i));
        thePlayer.mSlot = i;
        thePlayer.mIsLocal = theGame->GetMySlot() == i;
        if (thePlayer.mIsLocal)
            outMyPlayer = thePlayer;
        if (theRandom)
            thePlayer.mLoadedType = thePlayer.mType;
        gGameOptions.mPlayers[i] = thePlayer;
    }
}

// FUNCTION: EXE 0x696b9a
// Converts a lobby player slot to a game options player: computer, human or observer, with name, colour (humans only),
// team and starting citizens; open, closed and missing slots become type 4
void EELobbySlotToPlayer(EEGameOptionsPlayer& outPlayer, EELobbyPlayerSlot* inSlot)
{
    if (inSlot == NULL) {
        outPlayer.mType = 4;
        return;
    }
    switch (inSlot->mOptions[0]) {
    case 0:
        outPlayer.mType = 4;
        return;
    case 1:
        outPlayer.mType = 0;
        break;
    case 2:
        outPlayer.mType = 4;
        return;
    case 3:
        outPlayer.mType = inSlot->mOptions[4] != 0 ? 2 : 1;
        break;
    }
    if (inSlot->mOptions[0] == 3)
        outPlayer.mName = EELobbyToWideString(inSlot->GetName());
    outPlayer.mIsReady = false;
    outPlayer.mB36 = false;
    if (outPlayer.mType == 1)
        outPlayer.mColor = inSlot->mOptions[2];
    if (outPlayer.mType != 2) {
        outPlayer.mTeam = inSlot->mOptions[1];
        outPlayer.mStartingCitizens = inSlot->mOptions[3];
    }
}

// FUNCTION: EXE 0x696c32
// Converts a lobby GUI string to a game wide string
UWideString EELobbyToWideString(const GUIString& inText)
{
    return UWideString(WStringToString(inText, -1).c_str());
}

// FUNCTION: EXE 0x696c89
// Returns the lobby game's host address in a multiplayer lobby game, else the protocol's local address
UWideString& EEGetLocalAddress(NEProtocol* inProtocol, unsigned long inAdapter)
{
    LobbyGame* theGame = NULL;
    if (EEIsMultiplayerGame(true))
        theGame = GetMyLobbyGame();
    if (theGame == NULL)
        return inProtocol->GetLocalAddress(inAdapter);
    static UWideString theAddress;
    theAddress = theGame->mAddress.GetHostString(true).c_str();
    return theAddress;
}

// FUNCTION: EXE 0x696d1e
// Hosts the lobby game: replaces the connection with a new game server and, once the game is published, sends the
// host's own connection request; returns whether it was published
bool EELobbyHostGame()
{
    UWideString theUnused1;
    UString theUnused2;
    UString theUnused3;
    UWideString theUnused4;
    EEGameOptionsPlayer theMe;
    gPlayerName = EELobbyToWideString(GetMyLobbyClient()->mName);
    EELobbySyncNetworkAdapter();
    bool theFlag = LobbyIsBehindFirewall();
    if (gCommunications != NULL) {
        delete gCommunications;
        gCommunications = NULL;
    }
    {
        // DEVIATION: an Internet game's server may bind through the hole punching's rendezvous server (NEHolePunch.h)
        LobbyGame* theGame = GetMyLobbyGame();
        NEHolePunch::OnlineHost theOnline(theGame != NULL && theGame->GetGameType() == LobbyGameType_Internet);
        gCommunications = new EEServer(UWideString("TestGame"), gGamePreferences.mSettings.GetNetworkAdapter(), 0, 0, false, false);
    }
    static_cast<EEServer*>(gCommunications)->StartThreads();
    bool theResult = false;
    if (!static_cast<EEServer*>(gCommunications)->GetGameWasPublished()) {
        delete gCommunications;
        gCommunications = NULL;
    } else {
        EELobbyFillGameOptions(theMe);
        theMe.mIsReady = true;
        theMe.mType = 1;
        gCommunications->ProcessLocalUserInput(
            new NEMClientConnectionRequest(theMe.mName, gGameVersion, gBinaryChecksum, theFlag), 0xff);
        theResult = true;
    }
    return theResult;
}

// FUNCTION: EXE 0x696eac
// Fills the game options from the lobby defaults and the lobby game's settings (load type, map, resources, epochs,
// difficulty, speed, limits, flags), then the players
void EELobbyFillGameOptions(EEGameOptionsPlayer& outMyPlayer)
{
    EELobbyGame* theGame = static_cast<EELobbyGame*>(GetMyLobbyGame());
    if (theGame == NULL)
        return;
    gGameOptions.mLock->WriteLock();
    gGameOptions = gLobbyGameOptions;
    gGameOptions.mIsMultiplayer = true;
    gGameOptions.mCheatCodes = false;
    switch (theGame->GetOption(0)) {
    case 0:
        gGameOptions.mLoadType = 0;
        break;
    case 1:
        gGameOptions.mLoadType = 2;
        break;
    case 2:
        gGameOptions.mLoadType = 1;
        break;
    }
    // DEVIATION: any size of this player's list, the mods' too (the original's switch took 0 .. 5); any other value
    // leaves the size as it was, as before
    if (theGame->GetOption(1) >= 0 && theGame->GetOption(1) < (long)EEGetGameOptionChoiceCount(kEEChoiceMapSize))
        gGameOptions.mMapSize = theGame->GetOption(1);
    if (theGame->HasGameFile())
        gGameOptions.mMapType = EELobbyToWideString(theGame->GetGameFileName());
    else
        gGameOptions.mMapType = EERMGetGeneratorName(theGame->GetOption(2));
    gGameOptions.mResources = theGame->GetOption(3);
    gGameOptions.mEpochStart = theGame->GetOption(4);
    gGameOptions.mEpochEnd = theGame->GetOption(5);
    gGameOptions.mVariant = theGame->GetOption(6) + 1;
    gGameOptions.mDifficulty = theGame->GetOption(7);
    switch (theGame->GetOption(8)) {
    case 0:
        gGameOptions.mGameSpeed = 0;
        break;
    case 1:
        gGameOptions.mGameSpeed = 1;
        break;
    case 2:
        gGameOptions.mGameSpeed = 2;
        break;
    case 3:
        gGameOptions.mGameSpeed = 3;
        break;
    }
    gGameOptions.mUnitLimit = theGame->GetOption(9);
    gGameOptions.mWondersForVictory = theGame->GetOption(10);
    gGameOptions.mRevealMap = theGame->GetOption(11) != 0;
    gGameOptions.mAllowCustomCivs = theGame->GetOption(12) != 0;
    gGameOptions.mLockTeams = theGame->GetOption(13) != 0;
    gGameOptions.mLockSpeed = theGame->GetOption(14) != 0;
    gGameOptions.mVictory = theGame->GetOption(15) != 0;
    EELobbyFillPlayers(outMyPlayer);
    gGameOptions.mLock->WriteUnlock();
}

// FUNCTION: EXE 0x6970e3
// Sets the game's network adapter to the one-based index of the local host's address (0 when not found)
void EELobbySyncNetworkAdapter()
{
    unsigned long theIndex = 0;
    uint32_t theHandle = static_cast<uint32_t>(WONAPI::IPAddr::GetLocalHost());
    if (theHandle != 0) {
        std::list<LobbyNetAddress> theAddresses;
        LobbyGetNetAddresses(theAddresses, true);
        unsigned long i = 1;
        for (std::list<LobbyNetAddress>::iterator it = theAddresses.begin(); it != theAddresses.end(); ++it, i++) {
            if (static_cast<uint32_t>((*it).mHandle) == theHandle) {
                theIndex = i;
                break;
            }
        }
        if (theIndex == 0) {
            LobbyGetNetAddresses(theAddresses, false);
            i = 1;
            for (std::list<LobbyNetAddress>::iterator it = theAddresses.begin(); it != theAddresses.end(); ++it, i++) {
                if (static_cast<uint32_t>((*it).mHandle) == theHandle) {
                    theIndex = i;
                    break;
                }
            }
        }
    }
    gNetworkAdapter = theIndex;
}

// TEMPLATE: EXE 0x698bf9
// TEMPLATE: EXE 0x698c1c
// (list<LobbyNetAddress>'s ctor and dtor for EELobbySyncNetworkAdapter's local: the linker placed the COMDATs inside
// EELobbyMisc.cpp's range, which does not instantiate them)

// FUNCTION: EXE 0x69713f
// Hides the game form's controls; on the second time the form opens, returns to the open lobby
long EELobbyGameDoneEvent::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    inForm->GetControl(11)->SetDisplayMode(0);
    inForm->GetControl(5)->SetDisplayMode(0);
    inForm->GetControl(3)->SetDisplayMode(0);
    inForm->GetControl(4)->SetDisplayMode(0);
    inForm->GetControl(6)->SetDisplayMode(0);
    inForm->GetControl(16)->SetDisplayMode(0);
    inForm->GetControl(23)->SetDisplayMode(0);
    inForm->GetControl(26)->SetDisplayMode(0);
    inForm->GetControl(10)->SetDisplayMode(0);
    inForm->GetControl(9)->SetDisplayMode(0);
    inForm->GetControl(13)->SetDisplayMode(0);
    inForm->GetControl(22)->SetDisplayMode(0);
    inForm->GetControl(2)->SetDisplayMode(0);
    inForm->GetControl(1)->SetDisplayMode(0);
    inForm->GetControl(20)->SetDisplayMode(0);
    inForm->GetControl(27)->SetDisplayMode(0);
    inForm->GetControl(0)->SetDisplayMode(0);
    inForm->GetControl(7)->SetDisplayMode(0);
    this->mCount++;
    if (this->mCount == 2 && EEIsLobbyOpen())
        EELobbyPostReturnFromGame();
    return keseOK;
}

// FUNCTION: EXE 0x697276
// Asks the user interface thread to open the external lobby
void EEStartExternalLobby()
{
    EELobbyPostAction(EELobbyOpen);
}

// FUNCTION: EXE 0x697282
// Posts a function for the user interface thread to call
void EELobbyPostAction(void (*inFunc)())
{
    EEALobbyAction* theAction = new EEALobbyAction(inFunc);
    gUserInterface->PostAction(theAction);
    theAction->Dereference();
}

// TEMPLATE: EXE 0x6972c3
// (EEALobbyAction::Virtual4, inline: its COMDAT follows its first user)

// port: the game window's events the lobby passes on while it owns the event loop (close, quit, size, focus,
// exposure, the keys of its main window): handled as the game window's own (EEUserInterface::HandleEvent)
static void EELobbyForwardEvent(const PlatInputEvent& inEvent)
{
    EEUserInterface::HandleEvent(inEvent);
}

// port: the game's own keystroke while the lobby owns the event loop (PlatWindowManager::SetKeyFilter): full screen
// or a window (Alt+Enter, on macOS Control+Command+F too: EEIsFullScreenKey), as on the game's own screens. The
// lobby runs inside one of the UI thread's actions, where the game's message for it would wait until the lobby is
// left, so the change is made here, on the UI thread
static bool EELobbyKeyFilter(const PlatInputEvent& inEvent)
{
    if (!EEIsFullScreenKey(inEvent))
        return false;
    if (!inEvent.mKey.mRepeat && gUserInterface != NULL && EELobbyIsShown())
        gUserInterface->SetFullScreen(!gGamePreferences.mSettings.GetFullScreen());
    return true;
}

// port: gives the lobby the game's textures its skin's sheets were made of (PlatGUISetSkinTexture), read from the
// texture path as the game's own are: a texture's first frame, an uncompressed 24- or 32-bit Targa after the .sst
// file's 14-byte header and the frame's type byte. A texture that is not found or not of that kind is not given,
// and the lobby's own sheet stays
static void EELobbyGiveSkinTexture(const char* inName)
{
    if (gTextureManager == NULL || gTextureManager->GetTexturePath() == NULL)
        return;
    FSFileSpec* theFile = NULL;
    UString theName = UString("textures\\") + UString(inName) + UString(".sst");
    if (gTextureManager->GetTexturePath()->FindFile(theName, theFile) != kErrorOK || theFile == NULL)
        return;
    std::vector<unsigned char> theData;
    if (theFile->Open(kFileAccessRead) == kErrorOK) {
        unsigned long theLength = 0, theRead = 0;
        if (theFile->GetLength(theLength) == kErrorOK && theLength > 0) {
            theData.resize(theLength);
            if (theFile->Read(&theData[0], theLength, theRead) != kErrorOK || theRead != theLength)
                theData.clear();
        }
        theFile->Close();
    }
    delete theFile;
    const size_t kHeader = 14 + 1, kTarga = 18;
    if (theData.size() < kHeader + kTarga || theData[14] != 0)
        return;
    const unsigned char* theTarga = &theData[kHeader];
    int theWidth = theTarga[12] | (theTarga[13] << 8), theHeight = theTarga[14] | (theTarga[15] << 8);
    int theBytes = theTarga[16] / 8;
    if (theTarga[2] != 2 || (theBytes != 3 && theBytes != 4) || theWidth <= 0 || theHeight <= 0)
        return;
    size_t theStart = kHeader + kTarga + theTarga[0];
    if (theData.size() < theStart + (size_t)theWidth * theHeight * theBytes)
        return;
    bool theTopDown = (theTarga[17] & 0x20) != 0, theMirrored = (theTarga[17] & 0x10) != 0;
    std::vector<uint32_t> thePixels((size_t)theWidth * theHeight);
    for (int y = 0; y < theHeight; y++) {
        const unsigned char* theRow = &theData[theStart + (size_t)(theTopDown ? y : theHeight - 1 - y) * theWidth * theBytes];
        for (int x = 0; x < theWidth; x++) {
            const unsigned char* p = theRow + (size_t)(theMirrored ? theWidth - 1 - x : x) * theBytes;
            thePixels[(size_t)y * theWidth + x] = ((uint32_t)(theBytes == 4 ? p[3] : 0xff) << 24) | ((uint32_t)p[2] << 16) |
                                                  ((uint32_t)p[1] << 8) | p[0];
        }
    }
    PlatGUISetSkinTexture(inName, thePixels.data(), theWidth, theHeight);
}

// FUNCTION: EXE 0x6972c6
// Opens the external lobby: WONAPI core, window manager, the lobby window and the lobby screen in it; then shows it
// and runs it until it is left
// port: the window manager and window are the platform backend's (WONLobbyPlatform.h): the lobby window fills the
// lobby surface (the back buffer's size), so the original's title, icon and owner window are gone
void EELobbyOpen()
{
    if (gEELobbyOpen)
        return;
    gEELobbyOpen = true;
    EELobbyGiveSkinTexture("uicontrols");
    EELobbyGiveSkinTexture("eegenericback");
    EELobbyGiveSkinTexture("eegenericback_gold");
    gEELobbyWindowManager = new WONAPICoreEx;
    gEELobbyWindowManager->SetDoPumpThread(true);
    gEELobbyWindowManager->Startup();
    gEELobbyRootWindow = new PlatWindowManager;
    gEELobbyRootWindow->mBA5 = false;
    JPGDecoder::Add(&gEELobbyRootWindow->mImageDecoder);
    PNGDecoder::Add(&gEELobbyRootWindow->mImageDecoder);
    gEELobbyRootWindow->SetSoundDecoder(new EELobbySoundDecoder);
    EELobbyFitSurface();
    gEELobbyRootWindow->SetEventForward(EELobbyForwardEvent);
    gEELobbyRootWindow->SetKeyFilter(EELobbyKeyFilter);
    gEELobbyPlatformWindow = CreateNativeWindow();
    static_cast<PlatGUIWindow*>(gEELobbyPlatformWindow.get())->SetForwardKeyMsgToParent(true);
    long theStyle = 2;
    if (gGamePreferences.mSettings.mFullScreen)
        theStyle = 0x22;
    gEELobbyPlatformWindow->mStyle = theStyle;
    WONRectangle theRect(0, 0, 100, 100);
    gEELobbyPlatformWindow->Create(theRect);
    RootContainer* theRoot = gEELobbyPlatformWindow->mRoot.get();
    EELobbyInit();
    SmartPtr<Container> theScreen = LobbyGetContainer();
    theRoot->Fn2F6140(theScreen.get(), 3, theRoot, 0, 0, 0, 0, 0);
    theRoot->AddChild(theScreen.get());
    EELobbyShow(true);
    LobbyStart();
    EELobbyRunLoop();
}

// SYNTHETIC: EXE 0x697531
// (??_GMSNativeIcon: the first user's COMDAT)

// port: gives the lobby the game's picture to draw into and its scale, the settings' "Menu UI Scale" (as the game's
// menus have it, lle/UIAnchor.h): the percent of the lobby's own pixels, or, at 0, the scale that fits its design
// (kEELobbySurfaceWidth x kEELobbySurfaceHeight) to the picture. The scale is the fitting one at the most: the
// lobby's screens are not laid out in less than the design. The lobby lays itself out in the picture's size over
// the scale and is drawn at the scale (WONLobbyPlatform.h: the scale). When the lobby opens and is shown, and from
// the graphics thread when the picture's size changes under it (RTSGraphics::RenderLobby)
void EELobbyFitSurface()
{
    GESurface* theSecondary = gRasterizer != NULL ? gRasterizer->GetSecondarySurface(gScreenIndex) : NULL;
    if (theSecondary == NULL || gEELobbyRootWindow.get() == NULL)
        return;
    int theWidth = (int)theSecondary->GetWidth();
    int theHeight = (int)theSecondary->GetHeight();
    if (theWidth <= 0 || theHeight <= 0)
        return;
    double theAcross = (double)theWidth / kEELobbySurfaceWidth;
    double theDown = (double)theHeight / kEELobbySurfaceHeight;
    double theFit = theAcross < theDown ? theAcross : theDown;
    double theScale = gGamePreferences.mSettings.mMenuUIScale != 0 ? gGamePreferences.mSettings.mMenuUIScale * 0.01 : theFit;
    if (theScale > theFit)
        theScale = theFit;
    // the lobby's pointer is as large as the game's (RTSGetPointerScale, ee/EEMouse.h): the Cursor Scale, or at Fit
    // the picture's height over the design's
    PlatGUISetPointerScale(RTSGetPointerScale((float)theHeight));
    gEELobbyRootWindow->SetSurfaceSize(theWidth, theHeight, (float)theScale);
}

// port: the lobby's frame for RTSGraphics::RenderLobby (RTSGraphics.h). The caller holds EELobbyLock, under which
// EELobbyShow and EELobbyHide change gEELobbyShown (and EELobbyClose hides before it lets the manager go), so the
// manager outlives every locked frame.
bool EELobbyLockFrame(const uint32_t*& outPixels, int& outWidth, int& outHeight, int& outPitch, uint32_t& outSerial)
{
    if (!gEELobbyShown || gEELobbyRootWindow.get() == NULL)
        return false;
    return gEELobbyRootWindow->LockFrame(outPixels, outWidth, outHeight, outPitch, outSerial);
}

void EELobbyUnlockFrame()
{
    if (gEELobbyRootWindow.get() != NULL)
        gEELobbyRootWindow->UnlockFrame();
}

// port: the lobby's arrow is the game's own pointer (Textures\Normal Pointer as the game loaded it, a mod's too),
// read from the game's pointer surface: its key colour clear, its tip the picture's corner as the game draws it
// (RTSMouse). The lobby skin's arrow (Skin\ArrowCursor.png) is another, smaller picture, so the pointer changed
// as the lobby opened and closed. Every lobby screen holds the one arrow, which takes the new picture in place
// (PlatCursor::SetPixels); the skin's stays where the game's cannot be read
static void EELobbyTakeGamePointer()
{
    Cursor* theArrow = Cursor::GetStandardCursor(StandardCursor_Arrow);
    PlatCursor* theCursor = theArrow != NULL ? dynamic_cast<PlatCursor*>(theArrow->GetNative()) : NULL;
    std::vector<uint32_t> thePixels;
    int theWidth = 0, theHeight = 0;
    if (theCursor == NULL || gMouse == NULL)
        return;
    gMouse->mRenderLock->Enter();
    bool theRead = RTSGetPointerPixels(gMouse->GetPointerSurface(0), thePixels, theWidth, theHeight);
    gMouse->mRenderLock->Leave();
    if (theRead)
        theCursor->SetPixels(thePixels.data(), theWidth, theHeight, 0, 0);
}

// FUNCTION: EXE 0x69754d
// Shows the lobby in the game's place, keeping the cursor where it was, and suspends the game's input
// port: the lobby is drawn into the game's window (RTSGraphics::RenderLobby), so the game window stays; its input is
// suspended in both modes (the mouse leaves relative mode), the system pointer shows and the lobby gets typed text.
// inFlag asked the original to flip to the GDI surface (full screen), which has no meaning here.
void EELobbyShow(bool inFlag)
{
    (void)inFlag;
    if (gEELobbyShown || gEELobbyPlatformWindow.get() == NULL)
        return;
    PlatWindow* theWindow = gGameWindow->GetOSRepresentation();
    GE2DPoint theCursor(0.0f, 0.0f);
    if (gMouse != NULL) {
        theCursor = gMouse->mPosition;
        gMouse->mPointer = 6;
    }
    if (GESurface* theSecondary = gRasterizer->GetSecondarySurface(gScreenIndex)) {
        sEELobbyWidth = (long)theSecondary->GetWidth();
        sEELobbyHeight = (long)theSecondary->GetHeight();
        EELobbyFitSurface();
    }
    gEELobbyPlatformWindow->Show(true);
    EELobbyLock();
    gEELobbyShown = true;
    if (gISKeyboard != NULL)
        gISKeyboard->Suspend();
    if (gISMouse != NULL)
        gISMouse->Suspend();
    EELobbyUnlock();
    PlatTextInputStart(theWindow, 0, 0, 0, 0);
    // port: the pointer has the lobby's arrow before the system's pointer is shown (the lobby gives it its shape
    // only at the mouse's first move, and the system's own arrow would show until then), the game's own pointer
    EELobbyTakeGamePointer();
    if (Cursor* theArrow = Cursor::GetStandardCursor(StandardCursor_Arrow))
        if (PlatCursor* theShape = dynamic_cast<PlatCursor*>(theArrow->GetNative()))
            theShape->Apply();
    PlatCursorShow(1);
    if (gMouse != NULL && theWindow != NULL && sEELobbyWidth > 0 && sEELobbyHeight > 0) {
        // the game's pointer is in back buffer pixels, the window's in client pixels: the back buffer is shown in the
        // window's picture area (PlatWindowGetPictureArea), which the game reads its pointer in too (ISMouse)
        int32_t theLeft = 0, theTop = 0, theWidth = 0, theHeight = 0;
        PlatWindowGetPictureArea(theWindow, &theLeft, &theTop, &theWidth, &theHeight);
        PlatMouseWarp(theWindow, theLeft + (int32_t)(theCursor.mX * theWidth / sEELobbyWidth),
                      theTop + (int32_t)(theCursor.mY * theHeight / sEELobbyHeight));
    }
    gEELobbyPlatformWindow->InvalidateRoot();
}

// FUNCTION: EXE 0x6976c7
// Runs the lobby until the player hosts or joins a game that connects (then shows the game screen) or leaves it
// (shutting the lobby down, and running Sierra Update when asked)
// Not identical: loop shape (the original keeps 0 in ebx and jumps back to the LobbyRun call)
// port: the lobby runs inside a posted action (EELobbyOpen, EELobbyReturnFromGame through EELobbyPostAction), and
// EEUserInterface::ProcessActions holds the UI manager's copy lock and the world's write lock around every action.
// The original's lobby was its own GDI window, so a graphics thread blocked on those locks (EEGraphics::FrameStarting)
// did not matter; here the graphics thread presents the lobby (RTSGraphics::RenderLobby), so they are released while
// the lobby runs and taken back, in ProcessActions' order, before the action returns.
class EELobbyActionLocksReleased {
public:
    EELobbyActionLocksReleased()
    {
        gWorld.mLock->WriteUnlock();
        gUIManager->UnlockUIForCopyData();
    }
    ~EELobbyActionLocksReleased()
    {
        gUIManager->LockUIForCopyData();
        gWorld.mLock->WriteLock();
    }
};

void EELobbyRunLoop()
{
    if (gEELobbyClosing)
        return;
    gEELobbyClosing = true;
    EELobbyActionLocksReleased theReleased;
    for (;;) {
        int theResult = LobbyRun();
        if (theResult == 2) {
            if (EELobbyRunConnectDialog()) {
                EELobbyPostAction(EELobbyStartHostedGame);
                EELobbyShowGameScreen();
                LobbySuspend();
                EELobbyHide();
                break;
            }
        } else if (theResult == 1) {
            EELobbyJoinGame();
            if (EELobbyRunConnectDialog()) {
                EELobbyShowGameScreen();
                LobbySuspend();
                EELobbyHide();
                break;
            }
        } else {
            if (theResult == 3) {
                EELobbyShutdown();
                EELobbyRunSierraUpdate();
            } else
                EELobbyShutdown();
            break;
        }
        delete gCommunications;
        gCommunications = NULL;
    }
    gEELobbyGameDone = false;
    gEELobbyClosing = false;
}

// FUNCTION: EXE 0x69775d
// Starts loading the hosted game: closes it to new players, counts the humans, sends the start message with a random
// seed and saves the options as the last game's
void EELobbyStartHostedGame()
{
    EEGameOptionsPlayer thePlayer;
    unsigned char theHumans = 0;
    gGameOptions.mLock->ReadLock();
    sEELobbyStartTime = TMGetTime();
    static_cast<EEServer*>(gCommunications)->AllowNewPlayers(false);
    static_cast<EEServer*>(gCommunications)->SetGameState(2);
    static_cast<EEServer*>(gCommunications)->mNumLoadResponses = false;
    for (int i = 0; i < 16; i++) {
        thePlayer = gWorld.GetLobbyOptions().mPlayers[i];
        if (thePlayer.mType == 1 || thePlayer.mType == 2)
            theHumans++;
    }
    static_cast<EEServer*>(gCommunications)->StopPing();
    static_cast<EEServer*>(gCommunications)->ResetXfer();
    static_cast<EEServer*>(gCommunications)->mLoadState = true;
    static_cast<EEServer*>(gCommunications)->AllowNewPlayers(false);
    srand(TMGetTime());
    gCommunications->ProcessGuaranteedLocalUserInput(new EEMStartLoading(theHumans, rand()), 0xff);
    gGamePreferences.SetLastGameOptions(gGameOptions);
    gGameOptions.mLock->ReadUnlock();
}

// FUNCTION: EXE 0x697897
// Joins the lobby game: makes this a client, resets the game options and connects to the host's address
void EELobbyJoinGame()
{
    UWideString theMessage;
    UString theAddress;
    UString theService;
    UWideString theGameName;
    EEGameOptionsPlayer thePlayer;
    gPlayerName = EELobbyToWideString(GetMyLobbyClient()->mName);
    EELobbySyncNetworkAdapter();
    bool theFlag = LobbyIsBehindFirewall();
    if (gCommunications == NULL) {
        gCommunications = new EEClient;
        static_cast<EEClient*>(gCommunications)->StartThreads();
    } else if (gCommunications->IsServer() == true) {
        if (gCommunications)
            delete gCommunications;
        gCommunications = NULL;
        gCommunications = new EEClient;
        dynamic_cast<EEClient*>(gCommunications)->StartThreads();
    }
    // DEVIATION (mods' synced files): a join begins on a client kept from the last (left or refused): what that host
    // sent is forgotten, as a new client's constructor forgets it, and the lobby answer's word stands: whether this
    // host is ours and whether a join package comes (ee/EEModJoinTransfer.h)
    EEModBeginLobbyJoin();
    if (gCommunications) {
        gGameOptions.mLock->WriteLock();
        gGameOptions = gLobbyGameOptions;
        gGameOptions.mIsMultiplayer = true;
        gGameOptions.mCheatCodes = false;
        gGameOptions.mLock->WriteUnlock();
        theService = "EEService";
        theGameName = gEmptyString;
        theAddress = GetMyLobbyGame()->mAddress.GetHostString(true).c_str();
        UWideString theName = EELobbyToWideString(GetMyLobbyClient()->mName);
        if (static_cast<NESynchronousClient*>(gCommunications)->Connect(theAddress, theService, theGameName) == 0) {
            NEMClientConnectionRequest* theRequest =
                new NEMClientConnectionRequest(theName, gGameVersion, gBinaryChecksum, theFlag);
            // Fix: asked again after 10, 15 and 20 seconds without an answer (the client's own retry, left at one try):
            // it is one datagram, and when it or the answer was lost everybody waited in the connect dialog for ever.
            // A lobby game's host finds the player by name and answers a second request as it did the first
            static_cast<NESynchronousClient*>(gCommunications)->SetMaxNumConnectionTrys(4);
            static_cast<NESynchronousClient*>(gCommunications)->SendStartConnectMessage(theRequest);
            gCommunications->ProcessLocalUserInput(theRequest, 0xff);
        }
    }
}

// FUNCTION: EXE 0x697ac9
// Hides the lobby and gives the game back its window, resuming input and the game's cursor
// port: the reverse of EELobbyShow: the game's pointer goes where the system pointer is in the picture area, the
// system pointer hides again (the game draws its own) with its default shape; typed text stays on (the game window
// always takes it)
void EELobbyHide()
{
    if (!gEELobbyShown || gEELobbyPlatformWindow.get() == NULL)
        return;
    PlatWindow* theWindow = gGameWindow->GetOSRepresentation();
    int32_t thePointerX = 0, thePointerY = 0, theLeft = 0, theTop = 0, theWidth = 0, theHeight = 0;
    if (theWindow != NULL) {
        PlatMouseGetState(theWindow, &thePointerX, &thePointerY);
        PlatWindowGetPictureArea(theWindow, &theLeft, &theTop, &theWidth, &theHeight);
    }
    EELobbyLock();
    gEELobbyShown = false;
    EELobbyUnlock();
    gUIManager->RedrawAll();
    if (gISKeyboard != NULL)
        gISKeyboard->Resume();
    if (gISMouse != NULL)
        gISMouse->Resume();
    PlatCursorSet(NULL);
    PlatCursorShow(0);
    if (gMouse != NULL) {
        float theX = 0.0f, theY = 0.0f;
        if (theWidth > 0 && theHeight > 0) {
            // (the reverse of EELobbyShow's: from the picture area, a pointer outside it kept to its edge)
            theX = (float)(std::min)((std::max)(thePointerX - theLeft, 0), theWidth - 1) * sEELobbyWidth / theWidth;
            theY = (float)(std::min)((std::max)(thePointerY - theTop, 0), theHeight - 1) * sEELobbyHeight / theHeight;
        }
        gMouse->SetPosition(GE2DPoint(theX, theY));
        gMouse->mPointer = 0;
    }
    gEELobbyPlatformWindow->Show(false);
}

// FUNCTION: EXE 0x697be0
// Runs Sierra Update and quits the game, or tells the player it is missing
void EELobbyRunSierraUpdate()
{
    FSFileSpec theFile;
    UWideString theMessage;
    theFile.SetVolume(gStartupVolume);
    theFile.SetDirectory(gStartupDirectory + UString("Sierra Update\\"));
    theFile.SetFile("SierraUp.exe");
#ifdef _WIN32   // Sierra Update is a Windows program
    if (theFile.Open(1) == keseOK) {
        theFile.Close();
        HINSTANCE theResult = ShellExecuteA(GetDesktopWindow(), "open",
            theFile.GetVolume() + theFile.GetDirectory() + theFile.GetFile(), NULL,
            theFile.GetVolume() + theFile.GetDirectory(), SW_SHOWNORMAL);
        if ((INT_PTR)theResult > 32) {
            if (gUserInterface != NULL)   // PostQuitMessage: WM_QUIT to the UI thread's queue
                gUserInterface->mThread->Post(0x12, NULL, NULL, false);
            return;
        }
    }
#endif
    gResource->GetString(IDS_UNABLE_TO_LAUNCH_UPDATE_UTILITY, theMessage);
    gUIManager->DisplayMessage(theMessage, true, NULL, 0, true);
}

// FUNCTION: EXE 0x697d5d
// Pushes the game form (form 30), hooking it to return to the lobby once the game is done
void EELobbyShowGameScreen()
{
    if (gUIManager != NULL) {
        EELobbyGameDoneEvent* theEvent = new EELobbyGameDoneEvent;
        gUIManager->GetFormByID(30)->SetFormOpenEvent(theEvent);
        theEvent->Dereference();
        gUIManager->Push(gUIManager->GetFormByID(30));
    }
}

// SYNTHETIC: EXE 0x697dc5
// (??_GEELobbySoundDecoder)

// FUNCTION: EXE 0x697de1
// Brings the open lobby back after a game: shows it, closes the game form, resumes it, reports a dissolved game and
// runs it again
void EELobbyReturnFromGame()
{
    if (gEELobbyOpen) {
        EELobbyShow(true);
        UIForm* theForm = gUIManager->GetFormByID(30);
        if (gUIManager->GetCurrentForm() == theForm)
            gUIManager->Pop();
        LobbyResume();
        if (gEELobbyGameDone)
            LobbyMessageBox(::RoutingLogic_GameDissolvedTitle_String, ::RoutingLogic_GameDissolvedDetails_String);
        EELobbyRunLoop();
    }
}

// FUNCTION: EXE 0x697e45
// Asks the user interface thread to return to the lobby
void EELobbyPostReturnFromGame()
{
    EELobbyPostAction(EELobbyReturnFromGame);
}

// FUNCTION: EXE 0x697e51
// Closes the external lobby, its windows and its WONAPI core, and restores the game's music volume
void EELobbyClose()
{
    if (gEELobbyOpen) {
        gEELobbyOpen = false;
        EELobbyHide();
        gEELobbyRootWindow->CloseAllWindows();
        LobbyShutdown();
        gEELobbyWindowManager->Shutdown();
        delete gEELobbyWindowManager;
        gEELobbyWindowManager = NULL;
        gEELobbyPlatformWindow = NULL;
        gEELobbyRootWindow = NULL;
        PlatCursorShow(0);   // port: closing the lobby's windows shows the system pointer; the game draws its own
        if (gUIManager != NULL)
            gUIManager->SetMusicVolume(gGamePreferences.GetSettings().GetMusicVolume());
    }
}

// FUNCTION: EXE 0x697eca
// Returns whether the external lobby is open
bool EEIsLobbyOpen()
{
    return gEELobbyOpen;
}

// FUNCTION: EXE 0x697ed0
// Returns whether the lobby window is shown
bool EELobbyIsShown()
{
    return gEELobbyShown;
}

// FUNCTION: EXE 0x697ed6
// Marks the lobby game as dissolved, unless the lobby is shown
void EESetQuitFlag()
{
    if (!EELobbyIsShown())
        gEELobbyGameDone = true;
}

// SYNTHETIC: EXE 0x696aaa
// SYNTHETIC: EXE 0x696ab4
// SYNTHETIC: EXE 0x696abc
// SYNTHETIC: EXE 0x696ac8
// SYNTHETIC: EXE 0x696ad8
// SYNTHETIC: EXE 0x696ae2
// SYNTHETIC: EXE 0x696aea
// SYNTHETIC: EXE 0x696af6
// SYNTHETIC: EXE 0x696d13
