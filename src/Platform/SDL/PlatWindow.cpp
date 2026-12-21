// Platform layer on SDL3: the window and its input (include/platform/PlatWindow.h). The same file on Windows,
// Linux (X11, Wayland) and macOS (Cocoa; the Metal layer for wgpu).
//
// Keys: SDL scancodes (USB usage ids, layout-independent) map to DirectInput scan codes by a table; virtual-key
// codes come from the scancode for the keys without a character and from the layout's keycode for letters, digits
// and punctuation (as Windows derives VK_* from the active layout). Text arrives from SDL as UTF-8 and is handed on
// in the game's code page (platform/PlatString.h, PlatSetCodePage).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include <math.h>

#include <algorithm>
#include <atomic>
#include <string>
#include <vector>

#include <SDL3/SDL.h>
#ifdef __APPLE__
#include <CoreGraphics/CoreGraphics.h>
#include <objc/message.h>
#include <objc/runtime.h>
#endif
#ifdef __ANDROID__
#include <android/native_window.h>
#endif
#ifdef _WIN32
#define SDL_MAIN_NOIMPL   // SDL_RegisterApp only: the game keeps its own entry point
#include <SDL3/SDL_main.h>
#endif

#include "platform/PlatKeys.h"
#include "platform/PlatMessage.h"
#include "platform/PlatString.h"
#include "platform/PlatThread.h"
#include "platform/PlatTime.h"
#include "platform/PlatWindow.h"
#include "PlatSDL.h"

struct PlatWindow {
    SDL_Window* mWindow;
    SDL_MetalView mMetalView;
    void* mMetalLayer;                      // its CAMetalLayer, taken as the view is made
    int32_t mPictureWidth, mPictureHeight;   // PlatWindowSetPictureSize (0: none set)
};

static int32_t ToPixels(SDL_Window* inWindow, int32_t inPoints);   // GetPixelsPerPoint, below
static float MouseScale(SDL_WindowID inWindow);

namespace {

const char* const kWindowProperty = "ee.platwindow";
#ifdef _WIN32
Uint32 sActivateEvent;                      // SDL user event (Subclass below): code 1 activated, 0 deactivated
#endif
std::string sLastError;
PlatWindowSizeWatch sSizeWatch;             // PlatWindowSetSizeWatch
std::atomic<Uint32> sWakeEvent(0);   // SDL user event: PLAT_EVENT_WAKE (PlatWindowWake)

struct KeyMap {
    SDL_Scancode mScanCode;
    uint8_t mDIK;
    uint8_t mVK;
};

// clang-format off
const KeyMap kKeys[] = {
    {SDL_SCANCODE_ESCAPE, DIK_ESCAPE, VK_ESCAPE},       {SDL_SCANCODE_1, DIK_1, '1'},
    {SDL_SCANCODE_2, DIK_2, '2'},                       {SDL_SCANCODE_3, DIK_3, '3'},
    {SDL_SCANCODE_4, DIK_4, '4'},                       {SDL_SCANCODE_5, DIK_5, '5'},
    {SDL_SCANCODE_6, DIK_6, '6'},                       {SDL_SCANCODE_7, DIK_7, '7'},
    {SDL_SCANCODE_8, DIK_8, '8'},                       {SDL_SCANCODE_9, DIK_9, '9'},
    {SDL_SCANCODE_0, DIK_0, '0'},                       {SDL_SCANCODE_MINUS, DIK_MINUS, VK_OEM_MINUS},
    {SDL_SCANCODE_EQUALS, DIK_EQUALS, VK_OEM_PLUS},     {SDL_SCANCODE_BACKSPACE, DIK_BACK, VK_BACK},
    {SDL_SCANCODE_TAB, DIK_TAB, VK_TAB},                {SDL_SCANCODE_Q, DIK_Q, 'Q'},
    {SDL_SCANCODE_W, DIK_W, 'W'},                       {SDL_SCANCODE_E, DIK_E, 'E'},
    {SDL_SCANCODE_R, DIK_R, 'R'},                       {SDL_SCANCODE_T, DIK_T, 'T'},
    {SDL_SCANCODE_Y, DIK_Y, 'Y'},                       {SDL_SCANCODE_U, DIK_U, 'U'},
    {SDL_SCANCODE_I, DIK_I, 'I'},                       {SDL_SCANCODE_O, DIK_O, 'O'},
    {SDL_SCANCODE_P, DIK_P, 'P'},                       {SDL_SCANCODE_LEFTBRACKET, DIK_LBRACKET, VK_OEM_4},
    {SDL_SCANCODE_RIGHTBRACKET, DIK_RBRACKET, VK_OEM_6}, {SDL_SCANCODE_RETURN, DIK_RETURN, VK_RETURN},
    {SDL_SCANCODE_LCTRL, DIK_LCONTROL, VK_LCONTROL},    {SDL_SCANCODE_A, DIK_A, 'A'},
    {SDL_SCANCODE_S, DIK_S, 'S'},                       {SDL_SCANCODE_D, DIK_D, 'D'},
    {SDL_SCANCODE_F, DIK_F, 'F'},                       {SDL_SCANCODE_G, DIK_G, 'G'},
    {SDL_SCANCODE_H, DIK_H, 'H'},                       {SDL_SCANCODE_J, DIK_J, 'J'},
    {SDL_SCANCODE_K, DIK_K, 'K'},                       {SDL_SCANCODE_L, DIK_L, 'L'},
    {SDL_SCANCODE_SEMICOLON, DIK_SEMICOLON, VK_OEM_1},  {SDL_SCANCODE_APOSTROPHE, DIK_APOSTROPHE, VK_OEM_7},
    {SDL_SCANCODE_GRAVE, DIK_GRAVE, VK_OEM_3},          {SDL_SCANCODE_LSHIFT, DIK_LSHIFT, VK_LSHIFT},
    {SDL_SCANCODE_BACKSLASH, DIK_BACKSLASH, VK_OEM_5},  {SDL_SCANCODE_NONUSHASH, DIK_BACKSLASH, VK_OEM_5},
    {SDL_SCANCODE_Z, DIK_Z, 'Z'},                       {SDL_SCANCODE_X, DIK_X, 'X'},
    {SDL_SCANCODE_C, DIK_C, 'C'},                       {SDL_SCANCODE_V, DIK_V, 'V'},
    {SDL_SCANCODE_B, DIK_B, 'B'},                       {SDL_SCANCODE_N, DIK_N, 'N'},
    {SDL_SCANCODE_M, DIK_M, 'M'},                       {SDL_SCANCODE_COMMA, DIK_COMMA, VK_OEM_COMMA},
    {SDL_SCANCODE_PERIOD, DIK_PERIOD, VK_OEM_PERIOD},   {SDL_SCANCODE_SLASH, DIK_SLASH, VK_OEM_2},
    {SDL_SCANCODE_RSHIFT, DIK_RSHIFT, VK_RSHIFT},       {SDL_SCANCODE_KP_MULTIPLY, DIK_MULTIPLY, VK_MULTIPLY},
    {SDL_SCANCODE_LALT, DIK_LMENU, VK_LMENU},           {SDL_SCANCODE_SPACE, DIK_SPACE, VK_SPACE},
    {SDL_SCANCODE_CAPSLOCK, DIK_CAPITAL, VK_CAPITAL},   {SDL_SCANCODE_F1, DIK_F1, VK_F1},
    {SDL_SCANCODE_F2, DIK_F2, VK_F2},                   {SDL_SCANCODE_F3, DIK_F3, VK_F3},
    {SDL_SCANCODE_F4, DIK_F4, VK_F4},                   {SDL_SCANCODE_F5, DIK_F5, VK_F5},
    {SDL_SCANCODE_F6, DIK_F6, VK_F6},                   {SDL_SCANCODE_F7, DIK_F7, VK_F7},
    {SDL_SCANCODE_F8, DIK_F8, VK_F8},                   {SDL_SCANCODE_F9, DIK_F9, VK_F9},
    {SDL_SCANCODE_F10, DIK_F10, VK_F10},                {SDL_SCANCODE_NUMLOCKCLEAR, DIK_NUMLOCK, VK_NUMLOCK},
    {SDL_SCANCODE_SCROLLLOCK, DIK_SCROLL, VK_SCROLL},   {SDL_SCANCODE_KP_7, DIK_NUMPAD7, VK_NUMPAD7},
    {SDL_SCANCODE_KP_8, DIK_NUMPAD8, VK_NUMPAD8},       {SDL_SCANCODE_KP_9, DIK_NUMPAD9, VK_NUMPAD9},
    {SDL_SCANCODE_KP_MINUS, DIK_SUBTRACT, VK_SUBTRACT}, {SDL_SCANCODE_KP_4, DIK_NUMPAD4, VK_NUMPAD4},
    {SDL_SCANCODE_KP_5, DIK_NUMPAD5, VK_NUMPAD5},       {SDL_SCANCODE_KP_6, DIK_NUMPAD6, VK_NUMPAD6},
    {SDL_SCANCODE_KP_PLUS, DIK_ADD, VK_ADD},            {SDL_SCANCODE_KP_1, DIK_NUMPAD1, VK_NUMPAD1},
    {SDL_SCANCODE_KP_2, DIK_NUMPAD2, VK_NUMPAD2},       {SDL_SCANCODE_KP_3, DIK_NUMPAD3, VK_NUMPAD3},
    {SDL_SCANCODE_KP_0, DIK_NUMPAD0, VK_NUMPAD0},       {SDL_SCANCODE_KP_PERIOD, DIK_DECIMAL, VK_DECIMAL},
    {SDL_SCANCODE_NONUSBACKSLASH, DIK_OEM_102, VK_OEM_102}, {SDL_SCANCODE_F11, DIK_F11, VK_F11},
    {SDL_SCANCODE_F12, DIK_F12, VK_F12},                {SDL_SCANCODE_F13, DIK_F13, VK_F13},
    {SDL_SCANCODE_F14, DIK_F14, VK_F14},                {SDL_SCANCODE_F15, DIK_F15, VK_F15},
    {SDL_SCANCODE_INTERNATIONAL2, DIK_KANA, VK_KANA},   {SDL_SCANCODE_INTERNATIONAL1, DIK_ABNT_C1, 0},
    {SDL_SCANCODE_INTERNATIONAL4, DIK_CONVERT, VK_CONVERT}, {SDL_SCANCODE_INTERNATIONAL5, DIK_NOCONVERT, VK_NONCONVERT},
    {SDL_SCANCODE_INTERNATIONAL3, DIK_YEN, 0},          {SDL_SCANCODE_KP_EQUALS, DIK_NUMPADEQUALS, 0},
    {SDL_SCANCODE_KP_ENTER, DIK_NUMPADENTER, VK_RETURN}, {SDL_SCANCODE_RCTRL, DIK_RCONTROL, VK_RCONTROL},
    {SDL_SCANCODE_KP_COMMA, DIK_NUMPADCOMMA, VK_SEPARATOR}, {SDL_SCANCODE_KP_DIVIDE, DIK_DIVIDE, VK_DIVIDE},
    {SDL_SCANCODE_PRINTSCREEN, DIK_SYSRQ, VK_SNAPSHOT}, {SDL_SCANCODE_RALT, DIK_RMENU, VK_RMENU},
    {SDL_SCANCODE_PAUSE, DIK_PAUSE, VK_PAUSE},          {SDL_SCANCODE_HOME, DIK_HOME, VK_HOME},
    {SDL_SCANCODE_UP, DIK_UP, VK_UP},                   {SDL_SCANCODE_PAGEUP, DIK_PRIOR, VK_PRIOR},
    {SDL_SCANCODE_LEFT, DIK_LEFT, VK_LEFT},             {SDL_SCANCODE_RIGHT, DIK_RIGHT, VK_RIGHT},
    {SDL_SCANCODE_END, DIK_END, VK_END},                {SDL_SCANCODE_DOWN, DIK_DOWN, VK_DOWN},
    {SDL_SCANCODE_PAGEDOWN, DIK_NEXT, VK_NEXT},         {SDL_SCANCODE_INSERT, DIK_INSERT, VK_INSERT},
    {SDL_SCANCODE_DELETE, DIK_DELETE, VK_DELETE},       {SDL_SCANCODE_LGUI, DIK_LWIN, VK_LWIN},
    {SDL_SCANCODE_RGUI, DIK_RWIN, VK_RWIN},             {SDL_SCANCODE_APPLICATION, DIK_APPS, VK_APPS},
    {SDL_SCANCODE_POWER, DIK_POWER, 0},                 {SDL_SCANCODE_SLEEP, DIK_SLEEP, 0},
};
// clang-format on

const KeyMap* FindScanCode(SDL_Scancode inScanCode)
{
    for (const KeyMap& k : kKeys)
        if (k.mScanCode == inScanCode)
            return &k;
    return NULL;
}

// The VK of a key: letters, digits and punctuation by the layout's character, the rest by position
uint32_t VirtualKeyOf(SDL_Scancode inScanCode, SDL_Keycode inKey)
{
    if (inKey >= 'a' && inKey <= 'z')
        return static_cast<uint32_t>(inKey - 'a' + 'A');
    if (inKey >= '0' && inKey <= '9' && !(inScanCode >= SDL_SCANCODE_KP_1 && inScanCode <= SDL_SCANCODE_KP_0))
        return static_cast<uint32_t>(inKey);
    switch (inKey) {
    case ';': return VK_OEM_1;
    case '=': return VK_OEM_PLUS;
    case ',': return VK_OEM_COMMA;
    case '-': return VK_OEM_MINUS;
    case '.': return VK_OEM_PERIOD;
    case '/': return VK_OEM_2;
    case '`': return VK_OEM_3;
    case '[': return VK_OEM_4;
    case '\\': return VK_OEM_5;
    case ']': return VK_OEM_6;
    case '\'': return VK_OEM_7;
    default: break;
    }
    const KeyMap* k = FindScanCode(inScanCode);
    return k ? k->mVK : 0;
}

uint32_t ModifiersOf(SDL_Keymod inMod)
{
    uint32_t m = 0;
    if (inMod & SDL_KMOD_SHIFT) m |= PLAT_MOD_SHIFT;
    if (inMod & SDL_KMOD_CTRL) m |= PLAT_MOD_CONTROL;
    if (inMod & SDL_KMOD_ALT) m |= PLAT_MOD_ALT;
    if (inMod & SDL_KMOD_GUI) m |= PLAT_MOD_GUI;
    if (inMod & SDL_KMOD_CAPS) m |= PLAT_MOD_CAPS;
    if (inMod & SDL_KMOD_NUM) m |= PLAT_MOD_NUM;
    return m;
}

// UTF-8 -> the game's text into outText (inSize bytes, terminated) -> the bytes written
size_t ToGameText(const char* inUTF8, char* outText, size_t inSize)
{
    std::vector<wchar_t> theWide;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(inUTF8 ? inUTF8 : "");
    while (*p) {
        uint32_t c;
        int theLength = *p < 0x80 ? 1 : (*p >> 5) == 6 ? 2 : (*p >> 4) == 14 ? 3 : (*p >> 3) == 30 ? 4 : 1;
        c = theLength == 1 ? *p : theLength == 2 ? (*p & 0x1F) : theLength == 3 ? (*p & 0x0F) : (*p & 0x07);
        for (int i = 1; i < theLength; i++) {
            if ((p[i] & 0xC0) != 0x80) {
                theLength = i;
                c = '?';
                break;
            }
            c = (c << 6) | (p[i] & 0x3F);
        }
        p += theLength;
        theWide.push_back(c <= 0xFFFF ? static_cast<wchar_t>(c) : L'?');   // (no code page has one beyond)
    }
    if (inSize == 0)
        return 0;
    size_t n = theWide.empty() ? 0 : PlatWideToText(theWide.data(), static_cast<uint32_t>(theWide.size()), outText,
                                                    static_cast<uint32_t>(inSize - 1));
    outText[n] = 0;
    return n;
}

// the game's text -> UTF-8
std::string ToUTF8(const char* inText)
{
    return PlatTextToUTF8(inText);
}

PlatWindow* WindowOf(SDL_WindowID inID)
{
    SDL_Window* theWindow = SDL_GetWindowFromID(inID);
    if (!theWindow)
        return NULL;
    return static_cast<PlatWindow*>(SDL_GetPointerProperty(SDL_GetWindowProperties(theWindow), kWindowProperty, NULL));
}

void ShowMessage(const char* inTitle, const char* inText, uint32_t inFlags)
{
    SDL_MessageBoxFlags theFlags = (inFlags & PLAT_MESSAGE_ERROR) ? SDL_MESSAGEBOX_ERROR : SDL_MESSAGEBOX_INFORMATION;
    SDL_ShowSimpleMessageBox(theFlags, ToUTF8(inTitle).c_str(), ToUTF8(inText).c_str(), NULL);
}

// PlatMessageAsk's box: Yes and No -> nonzero for Yes (No when the box cannot be shown or is closed)
int AskMessage(const char* inTitle, const char* inText)
{
    std::string theTitle = ToUTF8(inTitle);
    std::string theText = ToUTF8(inText);
    SDL_MessageBoxButtonData theButtons[2];
    memset(theButtons, 0, sizeof(theButtons));
    theButtons[0].flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
    theButtons[0].buttonID = 1;
    theButtons[0].text = "Yes";
    theButtons[1].flags = SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
    theButtons[1].buttonID = 0;
    theButtons[1].text = "No";
    SDL_MessageBoxData theBox;
    memset(&theBox, 0, sizeof(theBox));
    theBox.flags = SDL_MESSAGEBOX_INFORMATION;
    theBox.title = theTitle.c_str();
    theBox.message = theText.c_str();
    theBox.numbuttons = 2;
    theBox.buttons = theButtons;
    int theAnswer = 0;
    return SDL_ShowMessageBox(&theBox, &theAnswer) && theAnswer == 1;
}

bool Translate(const SDL_Event& e, PlatInputEvent* out)
{
    memset(out, 0, sizeof(*out));
    out->mTime = PlatTimeMilliseconds();
    switch (e.type) {
    case SDL_EVENT_QUIT:
        out->mType = PLAT_EVENT_QUIT;
        return true;
#ifdef _WIN32
    case SDL_EVENT_WINDOW_FOCUS_GAINED:   // Win32: the activation messages instead (Subclass)
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        return false;
#endif
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
#ifndef _WIN32
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
#endif
    case SDL_EVENT_WINDOW_MINIMIZED:
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_WINDOW_EXPOSED:
        out->mWindow = WindowOf(e.window.windowID);
        out->mType = e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ? PLAT_EVENT_CLOSE
            : e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED     ? PLAT_EVENT_RESIZED
            : e.type == SDL_EVENT_WINDOW_FOCUS_GAINED           ? PLAT_EVENT_FOCUS_GAINED
            : e.type == SDL_EVENT_WINDOW_FOCUS_LOST             ? PLAT_EVENT_FOCUS_LOST
            : e.type == SDL_EVENT_WINDOW_MINIMIZED              ? PLAT_EVENT_MINIMIZED
            : e.type == SDL_EVENT_WINDOW_RESTORED               ? PLAT_EVENT_RESTORED
                                                                : PLAT_EVENT_EXPOSED;
        out->mSize.mWidth = e.window.data1;
        out->mSize.mHeight = e.window.data2;
        if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
            out->mSize.mWidth = ToPixels(SDL_GetWindowFromID(e.window.windowID), e.window.data1);
            out->mSize.mHeight = ToPixels(SDL_GetWindowFromID(e.window.windowID), e.window.data2);
        }
        return true;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        out->mType = e.type == SDL_EVENT_KEY_DOWN ? PLAT_EVENT_KEY_DOWN : PLAT_EVENT_KEY_UP;
        out->mWindow = WindowOf(e.key.windowID);
        const KeyMap* k = FindScanCode(e.key.scancode);
        out->mKey.mScanCode = k ? k->mDIK : 0;
        out->mKey.mVirtualKey = VirtualKeyOf(e.key.scancode, e.key.key);
        out->mKey.mModifiers = ModifiersOf(e.key.mod);
        out->mKey.mRepeat = e.key.repeat ? 1 : 0;
        return true;
    }
    case SDL_EVENT_TEXT_INPUT:
        out->mType = PLAT_EVENT_TEXT;
        out->mWindow = WindowOf(e.text.windowID);
        ToGameText(e.text.text, out->mText.mText, sizeof(out->mText.mText));
        return true;
    case SDL_EVENT_TEXT_EDITING:
        out->mType = PLAT_EVENT_TEXT_EDITING;
        out->mWindow = WindowOf(e.edit.windowID);
        ToGameText(e.edit.text, out->mText.mText, sizeof(out->mText.mText));
        out->mText.mCursor = e.edit.start;
        out->mText.mLength = e.edit.length;
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        out->mType = PLAT_EVENT_MOUSE_MOVE;
        out->mWindow = WindowOf(e.motion.windowID);
        out->mMouse.mX = static_cast<int32_t>(e.motion.x * MouseScale(e.motion.windowID));
        out->mMouse.mY = static_cast<int32_t>(e.motion.y * MouseScale(e.motion.windowID));
        out->mMouse.mDeltaX = static_cast<int32_t>(e.motion.xrel * MouseScale(e.motion.windowID));
        out->mMouse.mDeltaY = static_cast<int32_t>(e.motion.yrel * MouseScale(e.motion.windowID));
        out->mMouse.mModifiers = ModifiersOf(SDL_GetModState());
        return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        out->mType = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? PLAT_EVENT_MOUSE_DOWN : PLAT_EVENT_MOUSE_UP;
        out->mWindow = WindowOf(e.button.windowID);
        out->mMouse.mX = static_cast<int32_t>(e.button.x * MouseScale(e.button.windowID));
        out->mMouse.mY = static_cast<int32_t>(e.button.y * MouseScale(e.button.windowID));
        // SDL: 1 left, 2 middle, 3 right, 4 and 5 the side buttons: PlatWindow.h's numbering
        out->mMouse.mButton = e.button.button;
        out->mMouse.mClicks = e.button.clicks;
        out->mMouse.mModifiers = ModifiersOf(SDL_GetModState());
        return true;
    case SDL_EVENT_MOUSE_WHEEL:
        out->mType = PLAT_EVENT_MOUSE_WHEEL;
        out->mWindow = WindowOf(e.wheel.windowID);
        out->mMouse.mWheel = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.wheel.y : e.wheel.y;
        out->mMouse.mX = static_cast<int32_t>(e.wheel.mouse_x * MouseScale(e.wheel.windowID));
        out->mMouse.mY = static_cast<int32_t>(e.wheel.mouse_y * MouseScale(e.wheel.windowID));
        out->mMouse.mModifiers = ModifiersOf(SDL_GetModState());
        return true;
    default:
        if (sWakeEvent.load() && e.type == sWakeEvent.load()) {
            out->mType = PLAT_EVENT_WAKE;
            return true;
        }
#ifdef _WIN32
        if (sActivateEvent && e.type == sActivateEvent) {
            out->mType = e.user.code ? PLAT_EVENT_FOCUS_GAINED : PLAT_EVENT_FOCUS_LOST;
            out->mWindow = WindowOf(e.user.windowID);
            return true;
        }
#endif
        return false;
    }
}

}   // namespace

#ifdef _WIN32
// Win32: every window is subclassed (after SDL's window procedure is in place) for two things SDL does not give:
// the native message hook sees the sent and posted messages of the window (MM_MCINOTIFY, the lobby's), and the
// activation is reported as Windows sends it (WM_ACTIVATEAPP, and WM_ACTIVATE while not minimised: the original
// window procedure's two cases) instead of SDL's keyboard-focus events, which need the window to be the foreground
// one (not true under a debugger or over RDP, where the game still got its activation messages).
namespace {
PlatNativeMessageHook sNativeHook;
const char* const kNextProc = "ee.platwindow.next";
const char* const kWindowID = "ee.platwindow.id";

LRESULT CALLBACK SubclassProc(HWND inWindow, UINT inMessage, WPARAM inWParam, LPARAM inLParam)
{
    WNDPROC theNext = reinterpret_cast<WNDPROC>(GetPropA(inWindow, kNextProc));
    PlatNativeMessageHook theHook = sNativeHook;
    if (theHook && theHook(inWindow, inMessage, inWParam, static_cast<int64_t>(inLParam)))
        return 0;
    bool theActivate = inMessage == WM_ACTIVATE && LOWORD(inWParam) != WA_INACTIVE && !IsIconic(inWindow);

    if ((inMessage == WM_ACTIVATEAPP || theActivate) && sActivateEvent) {
        SDL_Event e;
        SDL_zero(e);
        e.type = sActivateEvent;
        e.user.windowID = static_cast<SDL_WindowID>(reinterpret_cast<uintptr_t>(GetPropA(inWindow, kWindowID)));
        e.user.code = inMessage == WM_ACTIVATEAPP ? (inWParam ? 1 : 0) : 1;
        SDL_PushEvent(&e);
    }
    return theNext ? CallWindowProcA(theNext, inWindow, inMessage, inWParam, inLParam)
                   : DefWindowProcA(inWindow, inMessage, inWParam, inLParam);
}

void Subclass(SDL_Window* inWindow)
{
    HWND theWindow = static_cast<HWND>(
        SDL_GetPointerProperty(SDL_GetWindowProperties(inWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL));
    if (!theWindow)
        return;
    SetPropA(theWindow, kWindowID, reinterpret_cast<HANDLE>(static_cast<uintptr_t>(SDL_GetWindowID(inWindow))));
    SetPropA(theWindow, kNextProc, reinterpret_cast<HANDLE>(GetWindowLongPtrA(theWindow, GWLP_WNDPROC)));
    SetWindowLongPtrA(theWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(SubclassProc));
}
}   // namespace
#endif

extern "C" void PlatWindowSetNativeMessageHook(PlatNativeMessageHook inHook)
{
#ifdef _WIN32
    sNativeHook = inHook;
#else
    (void)inHook;
#endif
}

extern "C" void PlatWindowSetAppName(const char* inName, uint32_t inIconResource)
{
#ifdef _WIN32
    if (inIconResource) {
        char theIcon[16];
        snprintf(theIcon, sizeof(theIcon), "%u", inIconResource);
        SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON, theIcon);
        SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL, theIcon);
    }
    // the window class name (SDL registers it; CS_HREDRAW | CS_VREDRAW | CS_OWNDC as SDL's default and the game's)
    SDL_RegisterApp(inName, 0, NULL);
#else
    (void)inIconResource;
#endif
    SDL_SetAppMetadata(inName, NULL, NULL);
}

// SDL's event watch: SDL calls it where an event arises, before the event is queued. A window's new size arises on
// the window system's thread, inside the system's sizing loop where it has one; in that loop SDL asks for the window
// to be drawn at each tick (PlatWindowSetSizeWatch)
static bool SDLCALL WatchEvent(void*, SDL_Event* inEvent)
{
    if ((inEvent->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
         (inEvent->type == SDL_EVENT_WINDOW_EXPOSED && inEvent->window.data1 == 1)) && sSizeWatch)
        sSizeWatch();
    return true;
}

#ifdef __APPLE__
// port: macOS, through the Objective-C runtime (this file is C++ on every system). Read once, on the thread that
// starts the window system (AppKit's main thread).
namespace {

struct MacRect { double mX, mY, mWidth, mHeight; };         // NSRect
struct MacInsets { double mTop, mLeft, mBottom, mRight; };  // NSEdgeInsets
// a screen's size in points, its notch strip's height in points, and its panel's width and its height below the notch
// strip in physical pixels (0: unknown)
struct MacScreen { int32_t mWidth, mHeight; double mTop; int32_t mPanelWidth, mPanelBelow; };
MacScreen sMacScreens[8];
int sMacScreenCount;

template <class Result> Result MacSendForStruct(id inObject, SEL inSelector)
{
#if defined(__x86_64__)
    return ((Result (*)(id, SEL))objc_msgSend_stret)(inObject, inSelector);   // a struct over 16 bytes
#else
    return ((Result (*)(id, SEL))objc_msgSend)(inObject, inSelector);
#endif
}

id MacSend(id inObject, const char* inSelector)
{
    return inObject ? ((id (*)(id, SEL))objc_msgSend)(inObject, sel_registerName(inSelector)) : nil;
}

long MacCount(id inObject, const char* inSelector)
{
    return inObject ? ((long (*)(id, SEL))objc_msgSend)(inObject, sel_registerName(inSelector)) : 0;
}

id MacAt(id inObject, const char* inSelector, long inIndex)
{
    return ((id (*)(id, SEL, long))objc_msgSend)(inObject, sel_registerName(inSelector), inIndex);
}

// port: the width of a display's panel in physical pixels: that of its native mode (0 when it names none). In a
// scaled display setting the desktop is drawn larger than the panel (points times the backing scale) and the
// system resamples it; the panel's own pixels are what the game is to draw (GetPixelsPerPoint). outBelow is the
// panel's height below its notch strip: a display with a notch lists each of its modes a second time without the
// strip (2880x1864 and 2880x1800), and that is the tallest mode of the panel's width under the native one
int32_t MacPanelWidth(id inScreen, int32_t* outBelow)
{
    *outBelow = 0;
    id theKey = ((id (*)(id, SEL, const char*))objc_msgSend)((id)objc_getClass("NSString"),
                                                             sel_registerName("stringWithUTF8String:"), "NSScreenNumber");
    id theNumber = ((id (*)(id, SEL, id))objc_msgSend)(MacSend(inScreen, "deviceDescription"),
                                                       sel_registerName("objectForKey:"), theKey);
    if (!theNumber)
        return 0;
    CGDirectDisplayID theDisplay = ((unsigned (*)(id, SEL))objc_msgSend)(theNumber, sel_registerName("unsignedIntValue"));
    const void* theKeys[1] = {kCGDisplayShowDuplicateLowResolutionModes};
    const void* theValues[1] = {kCFBooleanTrue};
    CFDictionaryRef theOptions = CFDictionaryCreate(NULL, theKeys, theValues, 1, &kCFTypeDictionaryKeyCallBacks,
                                                    &kCFTypeDictionaryValueCallBacks);
    CFArrayRef theModes = CGDisplayCopyAllDisplayModes(theDisplay, theOptions);
    CFRelease(theOptions);
    int32_t theResult = 0, theHeight = 0;
    CFIndex theCount = theModes ? CFArrayGetCount(theModes) : 0;
    for (CFIndex i = 0; i < theCount; i++) {
        CGDisplayModeRef theMode = (CGDisplayModeRef)CFArrayGetValueAtIndex(theModes, i);
        if ((CGDisplayModeGetIOFlags(theMode) & 0x02000000) &&   // kDisplayModeNativeFlag
            static_cast<int32_t>(CGDisplayModeGetPixelWidth(theMode)) > theResult) {
            theResult = static_cast<int32_t>(CGDisplayModeGetPixelWidth(theMode));
            theHeight = static_cast<int32_t>(CGDisplayModeGetPixelHeight(theMode));
        }
    }
    for (CFIndex i = 0; i < theCount; i++) {
        CGDisplayModeRef theMode = (CGDisplayModeRef)CFArrayGetValueAtIndex(theModes, i);
        int32_t theModeHeight = static_cast<int32_t>(CGDisplayModeGetPixelHeight(theMode));
        if (static_cast<int32_t>(CGDisplayModeGetPixelWidth(theMode)) == theResult && theModeHeight < theHeight)
            *outBelow = std::max(*outBelow, theModeHeight);
    }
    if (theModes)
        CFRelease(theModes);
    return theResult;
}

// port: each screen's size, the height of its notch strip (NSScreen.safeAreaInsets.top, macOS 12; 0 without a notch)
// and its panel's width. A full screen window gets the area below the strip, so that area is the display's size for
// the game (PlatWindowGetDisplaySize)
void MacReadScreens()
{
    sMacScreenCount = 0;
    id theScreens = MacSend((id)objc_getClass("NSScreen"), "screens");
    long theCount = MacCount(theScreens, "count");
    SEL theInsets = sel_registerName("safeAreaInsets");
    for (long i = 0; i < theCount && sMacScreenCount < 8; i++) {
        id theScreen = MacAt(theScreens, "objectAtIndex:", i);
        MacRect theFrame = MacSendForStruct<MacRect>(theScreen, sel_registerName("frame"));
        MacScreen& theEntry = sMacScreens[sMacScreenCount++];
        theEntry.mWidth = static_cast<int32_t>(theFrame.mWidth);
        theEntry.mHeight = static_cast<int32_t>(theFrame.mHeight);
        theEntry.mTop = class_respondsToSelector(object_getClass(theScreen), theInsets)
                            ? MacSendForStruct<MacInsets>(theScreen, theInsets).mTop : 0;
        theEntry.mPanelWidth = MacPanelWidth(theScreen, &theEntry.mPanelBelow);
    }
}

const MacScreen* MacFindScreen(SDL_Window* inWindow)
{
    const SDL_DisplayMode* theMode =
        SDL_GetDesktopDisplayMode(inWindow ? SDL_GetDisplayForWindow(inWindow) : SDL_GetPrimaryDisplay());
    for (int i = 0; theMode && i < sMacScreenCount; i++)
        if (sMacScreens[i].mWidth == theMode->w && sMacScreens[i].mHeight == theMode->h)
            return &sMacScreens[i];
    return NULL;
}

// port: SDL's own Window menu has "Toggle Full Screen" on Control+Command+F. The item is disabled for this window
// (it is not resizable, or it is in SDL's full screen), and a disabled item still takes its key: the system beeps
// and the key never reaches the game, whose own handler changes between full screen and a window
// (EEUserInterface.cpp). Without its key the item stays in the menu and the key arrives as any other
void MacFreeFullscreenKey()
{
    id theApplication = MacSend((id)objc_getClass("NSApplication"), "sharedApplication");
    id theMenu = MacSend(theApplication, "mainMenu");
    SEL theToggle = sel_registerName("toggleFullScreen:");
    id theNoKey = MacSend((id)objc_getClass("NSString"), "string");
    for (long i = 0, theMenus = MacCount(theMenu, "numberOfItems"); i < theMenus; i++) {
        id theSubmenu = MacSend(MacAt(theMenu, "itemAtIndex:", i), "submenu");
        for (long j = 0, theItems = MacCount(theSubmenu, "numberOfItems"); j < theItems; j++) {
            id theItem = MacAt(theSubmenu, "itemAtIndex:", j);
            if (((SEL (*)(id, SEL))objc_msgSend)(theItem, sel_registerName("action")) == theToggle)
                ((void (*)(id, SEL, id))objc_msgSend)(theItem, sel_registerName("setKeyEquivalent:"), theNoKey);
        }
    }
}

}   // namespace
#endif

// The window system's units (points) against the game's (pixels), as a fraction: pixels per point. 1 everywhere but
// on macOS, where it is the panel's physical pixels over the display's points (port: MacPanelWidth): the window is
// not a high-density one, so SDL's own pixels are points there
static void GetPixelsPerPoint(SDL_Window* inWindow, int64_t* outPixels, int64_t* outPoints)
{
    *outPixels = *outPoints = 1;
#ifdef __APPLE__
    const MacScreen* theScreen = MacFindScreen(inWindow);
    if (theScreen && theScreen->mPanelWidth > 0 && theScreen->mWidth > 0) {
        *outPixels = theScreen->mPanelWidth;
        *outPoints = theScreen->mWidth;
    }
#else
    (void)inWindow;
#endif
}

static int32_t ToPixels(SDL_Window* inWindow, int32_t inPoints)
{
    int64_t thePixels, thePoints;
    GetPixelsPerPoint(inWindow, &thePixels, &thePoints);
    return static_cast<int32_t>((inPoints * thePixels + thePoints / 2) / thePoints);
}

static int32_t ToPoints(SDL_Window* inWindow, int32_t inPixels)
{
    int64_t thePixels, thePoints;
    GetPixelsPerPoint(inWindow, &thePixels, &thePoints);
    return static_cast<int32_t>((inPixels * thePoints + thePixels / 2) / thePixels);
}

static float PixelsPerPoint(SDL_Window* inWindow)
{
#ifdef __APPLE__
    int64_t thePixels, thePoints;
    GetPixelsPerPoint(inWindow, &thePixels, &thePoints);
    return static_cast<float>(thePixels) / static_cast<float>(thePoints);
#else
    return SDL_GetWindowPixelDensity(inWindow);
#endif
}

// for PlatCursor.cpp (PlatSDL.h)
float PlatSDLPixelsPerPoint(SDL_Window* inWindow)
{
    return PixelsPerPoint(inWindow);
}

void PlatSDLSetError(const char* inText)
{
    sLastError = inText;
}

// a mouse event's position is in the window system's units
static float MouseScale(SDL_WindowID inWindow)
{
#ifdef __APPLE__
    return PixelsPerPoint(SDL_GetWindowFromID(inWindow));
#else
    (void)inWindow;
    return 1.0f;
#endif
}

static void GetClientPixels(SDL_Window* inWindow, int* outWidth, int* outHeight)
{
#ifdef __ANDROID__
    // the native window's own size: a swap chain must match it, and SDL learns of a change only as its events are read
    ANativeWindow* theNative = static_cast<ANativeWindow*>(
        SDL_GetPointerProperty(SDL_GetWindowProperties(inWindow), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, NULL));
    if (theNative != NULL) {
        *outWidth = ANativeWindow_getWidth(theNative);
        *outHeight = ANativeWindow_getHeight(theNative);
        return;
    }
#endif
    SDL_GetWindowSizeInPixels(inWindow, outWidth, outHeight);
    *outWidth = ToPixels(inWindow, *outWidth);
    *outHeight = ToPixels(inWindow, *outHeight);
}

#ifdef __APPLE__
static id sMacNoAppNapToken = nil;

// Prevent macOS App Nap from throttling game timers, UDP lockstep sockets, and audio when the game
// window is occluded or unfocused (e.g., while switching to Discord during a multiplayer match).
static void MacBeginNoAppNap()
{
    if (sMacNoAppNapToken != nil)
        return;
    Class theProcessInfoClass = objc_getClass("NSProcessInfo");
    Class theStringClass = objc_getClass("NSString");
    if (!theProcessInfoClass || !theStringClass)
        return;
    id theProcessInfo = ((id (*)(id, SEL))objc_msgSend)((id)theProcessInfoClass, sel_registerName("processInfo"));
    id theReason = ((id (*)(id, SEL, const char*))objc_msgSend)((id)theStringClass, sel_registerName("stringWithUTF8String:"),
                                                                "Empire Earth active multiplayer and simulation session");
    if (!theProcessInfo || !theReason)
        return;
    // NSActivityUserInitiatedAllowingIdleSystemSleep (0x00FFFFFFULL & ~(1ULL << 20)) | NSActivityLatencyCritical (0xFF00000000ULL)
    uint64_t theOptions = (0x00FFFFFFULL & ~(1ULL << 20)) | 0xFF00000000ULL;
    id theToken = ((id (*)(id, SEL, uint64_t, id))objc_msgSend)(
        theProcessInfo, sel_registerName("beginActivityWithOptions:reason:"), theOptions, theReason);
    if (theToken != nil)
        sMacNoAppNapToken = ((id (*)(id, SEL))objc_msgSend)(theToken, sel_registerName("retain"));
}

static void MacEndNoAppNap()
{
    if (sMacNoAppNapToken == nil)
        return;
    Class theProcessInfoClass = objc_getClass("NSProcessInfo");
    if (theProcessInfoClass) {
        id theProcessInfo = ((id (*)(id, SEL))objc_msgSend)((id)theProcessInfoClass, sel_registerName("processInfo"));
        if (theProcessInfo)
            ((void (*)(id, SEL, id))objc_msgSend)(theProcessInfo, sel_registerName("endActivity:"), sMacNoAppNapToken);
    }
    ((void (*)(id, SEL))objc_msgSend)(sMacNoAppNapToken, sel_registerName("release"));
    sMacNoAppNapToken = nil;
}
#endif

extern "C" int PlatWindowSystemStart(void)
{
    // the game minimizes itself when it loses the focus (EEUserInterface); SDL must not do it a second time
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    // the game shows the input method's composition in its edit box (PLAT_EVENT_TEXT_EDITING); the system draws the
    // candidate list
    SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition");
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        sLastError = SDL_GetError();
        return 0;
    }
#ifdef _WIN32
    if (!sActivateEvent)
        sActivateEvent = SDL_RegisterEvents(1);
#endif
#ifdef __APPLE__
    MacReadScreens();
    MacFreeFullscreenKey();
    MacBeginNoAppNap();
#endif
    if (!sWakeEvent.load())
        sWakeEvent.store(SDL_RegisterEvents(1));
    SDL_AddEventWatch(WatchEvent, NULL);
    PlatMessageSetHandler(ShowMessage);
    PlatMessageSetAskHandler(AskMessage);
    return 1;
}

extern "C" void PlatWindowSystemStop(void)
{
    PlatMessageSetHandler(NULL);
    PlatMessageSetAskHandler(NULL);
    SDL_RemoveEventWatch(WatchEvent, NULL);
#ifdef __APPLE__
    MacEndNoAppNap();
#endif
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

extern "C" const char* PlatWindowLastError(void)
{
    return sLastError.c_str();
}

// A framed window's client size as its display has room for: the size asked for, or the largest of that shape that
// fits the display's usable area (the desktop without the task bar or the menu bar) with the frame around it -> whether
// it had to be made smaller. The game's picture is shown in the client area in its own shape either way
// (PlatWindowSetPictureSize)
static void CenterOnDisplay(SDL_Window* inWindow, int32_t inWidth, int32_t inHeight);

static bool FitToDisplay(SDL_Window* inWindow, int32_t& ioWidth, int32_t& ioHeight)
{
    SDL_Rect theArea;
    int theTop = 0, theLeft = 0, theBottom = 0, theRight = 0;
    if ((SDL_GetWindowFlags(inWindow) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS)) ||
        !SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(inWindow), &theArea))
        return false;
    SDL_GetWindowBordersSize(inWindow, &theTop, &theLeft, &theBottom, &theRight);
    int32_t theRoomWidth = theArea.w - theLeft - theRight;
    int32_t theRoomHeight = theArea.h - theTop - theBottom;
    if (ioWidth <= theRoomWidth && ioHeight <= theRoomHeight)
        return false;
    if ((int64_t)theRoomWidth * ioHeight < (int64_t)theRoomHeight * ioWidth) {
        ioHeight = (int32_t)((int64_t)ioHeight * theRoomWidth / ioWidth);
        ioWidth = theRoomWidth;
    } else {
        ioWidth = (int32_t)((int64_t)ioWidth * theRoomHeight / ioHeight);
        ioHeight = theRoomHeight;
    }
    CenterOnDisplay(inWindow, ioWidth, ioHeight);
    return true;
}

// Puts a window with a client area of that size, frame and all, in the middle of its display's usable area
static void CenterOnDisplay(SDL_Window* inWindow, int32_t inWidth, int32_t inHeight)
{
    SDL_Rect theArea;
    int theTop = 0, theLeft = 0, theBottom = 0, theRight = 0;
    if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(inWindow), &theArea))
        return;
    SDL_GetWindowBordersSize(inWindow, &theTop, &theLeft, &theBottom, &theRight);
    SDL_SetWindowPosition(inWindow, theArea.x + theLeft + (theArea.w - theLeft - theRight - inWidth) / 2,
                          theArea.y + theTop + (theArea.h - theTop - theBottom - inHeight) / 2);
}

extern "C" PlatWindow* PlatWindowCreate(const char* inTitle, int32_t inWidth, int32_t inHeight, uint32_t inFlags)
{
    return PlatWindowCreateAt(inTitle, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, inWidth, inHeight, inFlags);
}

extern "C" PlatWindow* PlatWindowCreateAt(const char* inTitle, int32_t inX, int32_t inY, int32_t inWidth,
                                          int32_t inHeight, uint32_t inFlags)
{
    SDL_WindowFlags theFlags = 0;
    inWidth = ToPoints(NULL, inWidth);   // the primary display's, where the window is made
    inHeight = ToPoints(NULL, inHeight);
    if (inFlags & PLAT_WINDOW_RESIZABLE) theFlags |= SDL_WINDOW_RESIZABLE;
    if (inFlags & PLAT_WINDOW_FULLSCREEN) theFlags |= SDL_WINDOW_FULLSCREEN;
    if (inFlags & PLAT_WINDOW_HIDDEN) theFlags |= SDL_WINDOW_HIDDEN;
    if (inFlags & PLAT_WINDOW_HIGH_DPI) theFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (inFlags & PLAT_WINDOW_BORDERLESS) theFlags |= SDL_WINDOW_BORDERLESS;
    if (inFlags & PLAT_WINDOW_TOPMOST) theFlags |= SDL_WINDOW_ALWAYS_ON_TOP;
#if defined(__APPLE__)
    theFlags |= SDL_WINDOW_METAL;
#endif
    SDL_PropertiesID theProperties = SDL_CreateProperties();
    std::string theTitle = ToUTF8(inTitle ? inTitle : "");
    SDL_SetStringProperty(theProperties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, theTitle.c_str());
    SDL_SetNumberProperty(theProperties, SDL_PROP_WINDOW_CREATE_X_NUMBER, inX);
    SDL_SetNumberProperty(theProperties, SDL_PROP_WINDOW_CREATE_Y_NUMBER, inY);
    SDL_SetNumberProperty(theProperties, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, inWidth);
    SDL_SetNumberProperty(theProperties, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, inHeight);
    SDL_SetNumberProperty(theProperties, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, theFlags);
    SDL_Window* theWindow = SDL_CreateWindowWithProperties(theProperties);
    SDL_DestroyProperties(theProperties);
    if (!theWindow) {
        sLastError = SDL_GetError();
        return NULL;
    }
    if (inFlags & PLAT_WINDOW_FULLSCREEN)
        SDL_SyncWindow(theWindow);   // made on return, where the window system makes it later (PlatWindowSetFullscreen)
    if (FitToDisplay(theWindow, inWidth, inHeight))
        SDL_SetWindowSize(theWindow, inWidth, inHeight);
    PlatWindow* theResult = new PlatWindow;
    theResult->mWindow = theWindow;
    theResult->mMetalView = NULL;
    theResult->mMetalLayer = NULL;
    theResult->mPictureWidth = theResult->mPictureHeight = 0;
    SDL_SetPointerProperty(SDL_GetWindowProperties(theWindow), kWindowProperty, theResult);
#ifdef _WIN32
    Subclass(theWindow);
#endif
    return theResult;
}

extern "C" void PlatWindowDestroy(PlatWindow* inWindow)
{
    if (!inWindow)
        return;
    if (inWindow->mMetalView)
        SDL_Metal_DestroyView(inWindow->mMetalView);
#ifdef __APPLE__
    bool theHadKeys = SDL_GetKeyboardFocus() == inWindow->mWindow;
#endif
    SDL_DestroyWindow(inWindow->mWindow);
    delete inWindow;
#ifdef __APPLE__
    // port: macOS gives the keyboard to no window when the one that had it goes; Windows activates the next one.
    // Every set-up of the screen makes a small window and destroys it (DX7Screen::Test32BitSupport), which took the
    // keyboard from the game's window for good: no key reached the game until a click, at the start and after each
    // change between full screen and a window
    if (theHadKeys) {
        int theCount = 0;
        SDL_Window** theWindows = SDL_GetWindows(&theCount);
        for (int i = 0; theWindows && i < theCount; i++)
            if (!(SDL_GetWindowFlags(theWindows[i]) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED))) {
                SDL_RaiseWindow(theWindows[i]);
                break;
            }
        SDL_free(theWindows);
    }
#endif
}

extern "C" void PlatWindowSetTitle(PlatWindow* inWindow, const char* inTitle)
{
    SDL_SetWindowTitle(inWindow->mWindow, ToUTF8(inTitle ? inTitle : "").c_str());
}

extern "C" void PlatWindowShow(PlatWindow* inWindow, int inShow)
{
    if (inShow)
        SDL_ShowWindow(inWindow->mWindow);
    else
        SDL_HideWindow(inWindow->mWindow);
}

extern "C" int PlatWindowSetFullscreen(PlatWindow* inWindow, int inFullscreen)
{
    SDL_SetWindowFullscreenMode(inWindow->mWindow, NULL);   // borderless desktop full screen, no mode change
    if (!SDL_SetWindowFullscreen(inWindow->mWindow, inFullscreen != 0))
        return 0;
    SDL_SyncWindow(inWindow->mWindow);   // where the window system makes the change later: it is made on return
    return 1;
}

extern "C" int PlatWindowIsFullscreen(PlatWindow* inWindow)
{
    return (SDL_GetWindowFlags(inWindow->mWindow) & SDL_WINDOW_FULLSCREEN) ? 1 : 0;
}

extern "C" int PlatWindowHasPointerFocus(PlatWindow* inWindow)
{
    if (!inWindow || !inWindow->mWindow)
        return 0;
    return SDL_GetKeyboardFocus() == inWindow->mWindow && SDL_GetMouseFocus() == inWindow->mWindow ? 1 : 0;
}

extern "C" void PlatWindowSetSize(PlatWindow* inWindow, int32_t inWidth, int32_t inHeight)
{
    // a client area that has the size already is left as it is (a size the user gave the window, or its maximized one)
    int theWidth = 0, theHeight = 0;
    GetClientPixels(inWindow->mWindow, &theWidth, &theHeight);
    if (theWidth == inWidth && theHeight == inHeight)
        return;
    if (SDL_GetWindowFlags(inWindow->mWindow) & SDL_WINDOW_FULLSCREEN)   // the display gives a full screen window its size
        return;
    inWidth = ToPoints(inWindow->mWindow, inWidth);
    inHeight = ToPoints(inWindow->mWindow, inHeight);
    FitToDisplay(inWindow->mWindow, inWidth, inHeight);
    SDL_SetWindowSize(inWindow->mWindow, inWidth, inHeight);
}

extern "C" void PlatWindowSetMinimumSize(PlatWindow* inWindow, int32_t inWidth, int32_t inHeight)
{
    SDL_SetWindowMinimumSize(inWindow->mWindow, ToPoints(inWindow->mWindow, inWidth), ToPoints(inWindow->mWindow, inHeight));
}

extern "C" void PlatWindowSetResizable(PlatWindow* inWindow, int inResizable)
{
    SDL_SetWindowResizable(inWindow->mWindow, inResizable != 0);
}

extern "C" void PlatWindowCenter(PlatWindow* inWindow)
{
    int theWidth = 0, theHeight = 0;
    GetClientPixels(inWindow->mWindow, &theWidth, &theHeight);
    CenterOnDisplay(inWindow->mWindow, ToPoints(inWindow->mWindow, theWidth), ToPoints(inWindow->mWindow, theHeight));
}

extern "C" void PlatWindowSetSizeWatch(PlatWindowSizeWatch inWatch)
{
    sSizeWatch = inWatch;
}

extern "C" void PlatWindowGetPosition(PlatWindow* inWindow, int32_t* outX, int32_t* outY)
{
    int x = 0, y = 0;
    SDL_GetWindowPosition(inWindow->mWindow, &x, &y);   // the client area's origin (SDL3 excludes the frame)
    *outX = x;
    *outY = y;
}

extern "C" void PlatWindowSetPosition(PlatWindow* inWindow, int32_t inX, int32_t inY)
{
    SDL_SetWindowPosition(inWindow->mWindow, inX, inY);
}

extern "C" void PlatWindowMinimize(PlatWindow* inWindow)
{
    SDL_MinimizeWindow(inWindow->mWindow);
}

#ifdef _WIN32
// DEVIATION: the watch behind PlatWindowMinimizeInBackground. The original minimised the moment it lost the focus,
// so the snipping tool (Win+Shift+S), the Game Bar or the emoji panel put the game away under the player's hands.
namespace {
// what takes the foreground only in passing: these programs, and the shell's own switcher windows
const wchar_t* const kPassingPrograms[] = {L"ScreenClippingHost.exe", L"SnippingTool.exe",  L"GameBar.exe",
                                           L"GameBarFTServer.exe",    L"TextInputHost.exe", L"ShellExperienceHost.exe"};
const char* const kPassingClasses[] = {"MultitaskingViewFrame", "XamlExplorerHostIslandWindow", "ForegroundStaging"};
std::atomic<HWND> sMinimizePending(NULL);   // the window a watch is running for

bool ForegroundIsPassing(HWND inForeground)
{
    DWORD theProcessID = 0;
    if (inForeground == NULL || !GetWindowThreadProcessId(inForeground, &theProcessID) || theProcessID == 0)
        return true;   // between two foreground windows
    char theClass[64] = "";
    GetClassNameA(inForeground, theClass, sizeof(theClass));
    for (const char* thePassing : kPassingClasses)
        if (!strcmp(theClass, thePassing))
            return true;
    bool theResult = false;
    HANDLE theProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, theProcessID);
    if (theProcess != NULL) {
        wchar_t thePath[MAX_PATH] = L"";
        DWORD theLength = MAX_PATH;
        if (QueryFullProcessImageNameW(theProcess, 0, thePath, &theLength)) {
            const wchar_t* theName = wcsrchr(thePath, L'\\');
            theName = theName ? theName + 1 : thePath;
            for (const wchar_t* thePassing : kPassingPrograms)
                if (!_wcsicmp(theName, thePassing))
                    theResult = true;
        }
        CloseHandle(theProcess);
    }
    return theResult;
}

// Every 200 ms while a minimise is pending (SDL's timer thread): dropped once the window is in front again, kept
// waiting under a passing overlay, else carried out
Uint32 SDLCALL MinimizeWatch(void* inUnused, SDL_TimerID inTimer, Uint32 inInterval)
{
    HWND theWindow = sMinimizePending.load();
    HWND theForeground = GetForegroundWindow();
    DWORD theProcessID = 0;
    if (theForeground != NULL)
        GetWindowThreadProcessId(theForeground, &theProcessID);
    if (theWindow == NULL || theForeground == theWindow || theProcessID == GetCurrentProcessId() || IsIconic(theWindow)) {
        sMinimizePending = NULL;
        return 0;
    }
    if (ForegroundIsPassing(theForeground))
        return inInterval;
    sMinimizePending = NULL;
    CloseWindow(theWindow);   // minimises: the original's call
    return 0;
}
}   // namespace
#endif

extern "C" void PlatWindowMinimizeInBackground(PlatWindow* inWindow)
{
#ifdef _WIN32
    HWND theWindow = static_cast<HWND>(
        SDL_GetPointerProperty(SDL_GetWindowProperties(inWindow->mWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL));
    if (theWindow != NULL && sMinimizePending.exchange(theWindow) == NULL)
        SDL_AddTimer(200, MinimizeWatch, NULL);
#else
    (void)inWindow;   // Linux, macOS and Android: the window is not minimised
#endif
}

extern "C" void PlatWindowRaise(PlatWindow* inWindow)
{

    SDL_RaiseWindow(inWindow->mWindow);
}

extern "C" void PlatWindowGetClientSize(PlatWindow* inWindow, int32_t* outWidth, int32_t* outHeight)
{
    int w = 0, h = 0;
    GetClientPixels(inWindow->mWindow, &w, &h);
    *outWidth = w;
    *outHeight = h;
}

extern "C" void PlatWindowGetPictureArea(PlatWindow* inWindow, int32_t* outX, int32_t* outY, int32_t* outWidth,
                                         int32_t* outHeight)
{
    int32_t theWidth = 0, theHeight = 0;
    PlatWindowGetClientSize(inWindow, &theWidth, &theHeight);
    *outWidth = theWidth;
    *outHeight = theHeight;
    if (inWindow->mPictureWidth > 0 && inWindow->mPictureHeight > 0) {
        *outWidth = static_cast<int32_t>(
            std::min<int64_t>(theWidth, static_cast<int64_t>(theHeight) * inWindow->mPictureWidth / inWindow->mPictureHeight));
        *outHeight = static_cast<int32_t>(
            std::min<int64_t>(theHeight, static_cast<int64_t>(theWidth) * inWindow->mPictureHeight / inWindow->mPictureWidth));
    }
    *outX = (theWidth - *outWidth) / 2;
    *outY = (theHeight - *outHeight) / 2;
}

// a confined pointer is kept in the picture's area, not the whole window
static void ConfineToPicture(PlatWindow* inWindow)
{
    int32_t theX = 0, theY = 0, theWidth = 0, theHeight = 0;
    float theScale = PixelsPerPoint(inWindow->mWindow);
    if (!SDL_GetWindowMouseGrab(inWindow->mWindow) || theScale <= 0) {
        SDL_SetWindowMouseRect(inWindow->mWindow, NULL);
        return;
    }
    PlatWindowGetPictureArea(inWindow, &theX, &theY, &theWidth, &theHeight);
    SDL_Rect theArea = {static_cast<int>(theX / theScale), static_cast<int>(theY / theScale),
                        static_cast<int>(theWidth / theScale), static_cast<int>(theHeight / theScale)};
#ifdef __APPLE__
    // port: a point is not a whole number of the panel's pixels here (2880 / 1710), so the area rounded down left
    // the picture's last columns and rows out of reach and its first rows outside the picture. The area is the
    // whole points that cover the picture; PlatMouseGetState brings the pointer back into it
    theArea.x = static_cast<int>(floorf(theX / theScale));
    theArea.y = static_cast<int>(floorf(theY / theScale));
    theArea.w = static_cast<int>(ceilf((theX + theWidth) / theScale)) - theArea.x;
    theArea.h = static_cast<int>(ceilf((theY + theHeight) / theScale)) - theArea.y;
#endif
    SDL_SetWindowMouseRect(inWindow->mWindow, &theArea);
}

extern "C" void PlatWindowSetPictureSize(PlatWindow* inWindow, int32_t inWidth, int32_t inHeight)
{
    inWindow->mPictureWidth = inWidth;
    inWindow->mPictureHeight = inHeight;
    ConfineToPicture(inWindow);
}

extern "C" void PlatWindowGetPictureSize(PlatWindow* inWindow, int32_t* outWidth, int32_t* outHeight)
{
    *outWidth = inWindow->mPictureWidth;
    *outHeight = inWindow->mPictureHeight;
}

extern "C" int PlatWindowGetDisplaySize(PlatWindow* inWindow, int32_t* outWidth, int32_t* outHeight)
{
    SDL_DisplayID theDisplay = inWindow ? SDL_GetDisplayForWindow(inWindow->mWindow) : SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* theMode = SDL_GetDesktopDisplayMode(theDisplay);
    if (!theMode)
        return 0;
    float theDensity = theMode->pixel_density > 0 ? theMode->pixel_density : 1.0f;
    *outWidth = static_cast<int32_t>(theMode->w * theDensity);
    *outHeight = static_cast<int32_t>(theMode->h * theDensity);
#ifdef __APPLE__
    // port: the size is the area below the notch strip, where the display has one: that is what a full screen window
    // gets, and a picture of the full height would be fitted into it with bars at both sides. It is in the panel's
    // physical pixels where they are known, as a window's size is (GetPixelsPerPoint): the panel's own height below
    // the strip, which a scaled setting's whole points miss by a few pixels (the picture is centred in the window)
    SDL_Window* theWindow = inWindow ? inWindow->mWindow : NULL;
    if (const MacScreen* theScreen = MacFindScreen(theWindow)) {
        int32_t theHeight = static_cast<int32_t>(floor(theMode->h - theScreen->mTop));
        if (theScreen->mPanelWidth > 0) {
            *outWidth = ToPixels(theWindow, theMode->w);
            *outHeight = theScreen->mTop > 0 && theScreen->mPanelBelow > 0 ? theScreen->mPanelBelow
                                                                           : ToPixels(theWindow, theHeight);
        } else
            *outHeight = static_cast<int32_t>(theHeight * theDensity);
    }
#endif
    return 1;
}

extern "C" int PlatWindowGetNative(PlatWindow* inWindow, PlatNativeWindow* outNative)
{
    memset(outNative, 0, sizeof(*outNative));
    SDL_PropertiesID theProperties = SDL_GetWindowProperties(inWindow->mWindow);
#if defined(_WIN32)
    outNative->mKind = PLAT_NATIVE_WIN32;
    outNative->mDisplay = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER, NULL);
    outNative->mWindow = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#elif defined(__APPLE__)
    if (!inWindow->mMetalView) {   // (made once, on the window's thread: later calls only read what it gave)
        inWindow->mMetalView = SDL_Metal_CreateView(inWindow->mWindow);
        inWindow->mMetalLayer = inWindow->mMetalView ? SDL_Metal_GetLayer(inWindow->mMetalView) : NULL;
    }
    outNative->mKind = PLAT_NATIVE_METAL;
    outNative->mWindow = inWindow->mMetalLayer;
#elif defined(__ANDROID__)
    outNative->mKind = PLAT_NATIVE_ANDROID;
    outNative->mWindow = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, NULL);
#else
    const char* theDriver = SDL_GetCurrentVideoDriver();
    if (theDriver && strcmp(theDriver, "wayland") == 0) {
        outNative->mKind = PLAT_NATIVE_WAYLAND;
        outNative->mDisplay = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL);
        outNative->mWindow = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
    } else if (theDriver && strcmp(theDriver, "x11") == 0) {
        outNative->mKind = PLAT_NATIVE_X11;
        outNative->mDisplay = SDL_GetPointerProperty(theProperties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
        outNative->mWindow = reinterpret_cast<void*>(
            static_cast<uintptr_t>(SDL_GetNumberProperty(theProperties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0)));
    }
#endif
    if (outNative->mKind == PLAT_NATIVE_NONE || !outNative->mWindow) {
        sLastError = "no native window handle for this video driver";
        return 0;
    }
    return 1;
}

extern "C" int PlatWindowPollEvent(PlatInputEvent* outEvent)
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
        if (Translate(e, outEvent))
            return 1;
    return 0;
}

extern "C" int PlatWindowWaitEvent(PlatInputEvent* outEvent, uint32_t inTimeoutMs)
{
    uint32_t theStart = PlatTimeMilliseconds();
    for (;;) {
        SDL_Event e;
        int32_t theLeft = -1;
        if (inTimeoutMs != PLAT_WAIT_INFINITE) {
            uint32_t theElapsed = PlatTimeMilliseconds() - theStart;
            if (theElapsed >= inTimeoutMs)
                return PlatWindowPollEvent(outEvent);
            theLeft = static_cast<int32_t>(inTimeoutMs - theElapsed);
        }
        if (!SDL_WaitEventTimeout(&e, theLeft))
            return 0;
        if (Translate(e, outEvent))
            return 1;
    }
}

extern "C" int PlatScanCodeIsDown(uint32_t inScanCode)
{
    const bool* theState = SDL_GetKeyboardState(NULL);
    for (const KeyMap& k : kKeys)
        if (k.mDIK == inScanCode && theState[k.mScanCode])
            return 1;
    return 0;
}

extern "C" int PlatKeyIsDown(uint32_t inVirtualKey)
{
    if (inVirtualKey >= VK_LBUTTON && inVirtualKey <= VK_MBUTTON && inVirtualKey != VK_CANCEL) {
        SDL_MouseButtonFlags theButtons = SDL_GetMouseState(NULL, NULL);
        return inVirtualKey == VK_LBUTTON ? (theButtons & SDL_BUTTON_LMASK) != 0
            : inVirtualKey == VK_RBUTTON  ? (theButtons & SDL_BUTTON_RMASK) != 0
                                          : (theButtons & SDL_BUTTON_MMASK) != 0;
    }
    const bool* theState = SDL_GetKeyboardState(NULL);
    switch (inVirtualKey) {
    case VK_SHIFT: return theState[SDL_SCANCODE_LSHIFT] || theState[SDL_SCANCODE_RSHIFT];
    case VK_CONTROL: return theState[SDL_SCANCODE_LCTRL] || theState[SDL_SCANCODE_RCTRL];
    case VK_MENU: return theState[SDL_SCANCODE_LALT] || theState[SDL_SCANCODE_RALT];
    default: break;
    }
    if ((inVirtualKey >= 'A' && inVirtualKey <= 'Z') || (inVirtualKey >= '0' && inVirtualKey <= '9')) {
        SDL_Keycode theKey = inVirtualKey >= 'A' ? static_cast<SDL_Keycode>(inVirtualKey - 'A' + 'a') : inVirtualKey;
        SDL_Scancode theScanCode = SDL_GetScancodeFromKey(theKey, NULL);
        return theScanCode != SDL_SCANCODE_UNKNOWN && theState[theScanCode];
    }
    for (const KeyMap& k : kKeys)
        if (k.mVK == inVirtualKey && theState[k.mScanCode])
            return 1;
    return 0;
}

extern "C" int PlatKeyIsToggled(uint32_t inVirtualKey)
{
    SDL_Keymod theMod = SDL_GetModState();
    switch (inVirtualKey) {
    case VK_CAPITAL: return (theMod & SDL_KMOD_CAPS) != 0;
    case VK_NUMLOCK: return (theMod & SDL_KMOD_NUM) != 0;
    case VK_SCROLL: return (theMod & SDL_KMOD_SCROLL) != 0;
    default: return 0;
    }
}

extern "C" uint32_t PlatModifiers(void)
{
    return ModifiersOf(SDL_GetModState());
}

extern "C" uint32_t PlatMouseGetState(PlatWindow* inWindow, int32_t* outX, int32_t* outY)
{
    float x = 0, y = 0;
    SDL_MouseButtonFlags theButtons = SDL_GetGlobalMouseState(&x, &y);
    if (inWindow) {
        int wx = 0, wy = 0;
        SDL_GetWindowPosition(inWindow->mWindow, &wx, &wy);
        float theScale = PixelsPerPoint(inWindow->mWindow);
        x = (x - static_cast<float>(wx)) * theScale;
        y = (y - static_cast<float>(wy)) * theScale;
#ifdef __APPLE__
        // port: a confined pointer is in the picture: the system keeps it to whole points around it
        // (ConfineToPicture) and not at all out of the strip beside the camera housing, so a pointer past an edge
        // counts as on that edge. Without this the game's pointer stopped where it was last seen in the picture
        if (SDL_GetWindowMouseGrab(inWindow->mWindow)) {
            int32_t theLeft = 0, theTop = 0, theWidth = 0, theHeight = 0;
            PlatWindowGetPictureArea(inWindow, &theLeft, &theTop, &theWidth, &theHeight);
            if (theWidth > 0 && theHeight > 0) {
                x = std::min(std::max(x, static_cast<float>(theLeft)), static_cast<float>(theLeft + theWidth - 1));
                y = std::min(std::max(y, static_cast<float>(theTop)), static_cast<float>(theTop + theHeight - 1));
            }
        }
#endif
    }
    if (outX)
        *outX = static_cast<int32_t>(x);
    if (outY)
        *outY = static_cast<int32_t>(y);
    uint32_t theResult = 0;
    if (theButtons & SDL_BUTTON_LMASK) theResult |= 1;
    if (theButtons & SDL_BUTTON_MMASK) theResult |= 2;
    if (theButtons & SDL_BUTTON_RMASK) theResult |= 4;
    return theResult;
}

extern "C" int PlatMouseSetRelative(PlatWindow* inWindow, int inRelative)
{
    return SDL_SetWindowRelativeMouseMode(inWindow->mWindow, inRelative != 0) ? 1 : 0;
}

extern "C" void PlatMouseWarp(PlatWindow* inWindow, int32_t inX, int32_t inY)
{
    float theScale = PixelsPerPoint(inWindow->mWindow);
    if (theScale <= 0)
        theScale = 1;
    SDL_WarpMouseInWindow(inWindow->mWindow, static_cast<float>(inX) / theScale, static_cast<float>(inY) / theScale);
}

extern "C" void PlatMouseConfine(PlatWindow* inWindow, int inConfine)
{
    SDL_SetWindowMouseGrab(inWindow->mWindow, inConfine != 0);
    ConfineToPicture(inWindow);
}

extern "C" int PlatClipboardSetText(const char* inText)
{
    return SDL_SetClipboardText(ToUTF8(inText ? inText : "").c_str()) ? 1 : 0;
}

extern "C" char* PlatClipboardGetText(void)
{
    if (!SDL_HasClipboardText())
        return NULL;
    char* theText = SDL_GetClipboardText();
    if (!theText)
        return NULL;
    size_t theSize = strlen(theText) + 1;
    char* theResult = static_cast<char*>(malloc(theSize));
    if (theResult)
        ToGameText(theText, theResult, theSize);
    SDL_free(theText);
    return theResult;
}

extern "C" void PlatTextInputStart(PlatWindow* inWindow, int32_t inX, int32_t inY, int32_t inWidth, int32_t inHeight)
{
    SDL_Rect theArea = {inX, inY, inWidth, inHeight};
    SDL_SetTextInputArea(inWindow->mWindow, &theArea, 0);
    SDL_StartTextInput(inWindow->mWindow);
}

extern "C" void PlatTextInputStop(PlatWindow* inWindow)
{
    SDL_StopTextInput(inWindow->mWindow);
}

extern "C" void PlatTextInputCancel(PlatWindow* inWindow)
{
    if (inWindow)
        SDL_ClearComposition(inWindow->mWindow);
}

extern "C" void PlatWindowWake(void)
{
    Uint32 theType = sWakeEvent.load();
    if (!theType)
        return;
    SDL_Event e;
    SDL_zero(e);
    e.type = theType;
    SDL_PushEvent(&e);   // thread-safe
}

extern "C" void PlatCursorScaledSize(int inWidth, int inHeight, float inScale, int* outWidth, int* outHeight)
{
    *outWidth = std::max(1, (int)(inWidth * inScale + 0.5f));
    *outHeight = std::max(1, (int)(inHeight * inScale + 0.5f));
}

extern "C" void PlatCursorScale(const uint32_t* inBGRA, int inWidth, int inHeight, float inScale, uint32_t* outBGRA)
{
    int theWidth = 0, theHeight = 0;
    PlatCursorScaledSize(inWidth, inHeight, inScale, &theWidth, &theHeight);
    if (theWidth == inWidth && theHeight == inHeight) {
        memcpy(outBGRA, inBGRA, (size_t)inWidth * inHeight * sizeof(uint32_t));
        return;
    }
    // each pixel is its colours times its alpha while it is smoothed: a clear pixel gives no colour
    double theStepX = (double)inWidth / theWidth, theStepY = (double)inHeight / theHeight;
    for (int j = 0; j < theHeight; j++) {
        double theV = (j + 0.5) * theStepY - 0.5;
        int theV0 = (int)floor(theV);
        double theFY = theV - theV0;
        for (int i = 0; i < theWidth; i++) {
            double theU = (i + 0.5) * theStepX - 0.5;
            int theU0 = (int)floor(theU);
            double theFX = theU - theU0;
            double theSum[4] = {0.0, 0.0, 0.0, 0.0};
            for (int n = 0; n < 4; n++) {
                int theX = std::min(std::max(theU0 + (n & 1), 0), inWidth - 1);
                int theY = std::min(std::max(theV0 + (n >> 1), 0), inHeight - 1);
                double theShare = ((n & 1) ? theFX : 1.0 - theFX) * ((n >> 1) ? theFY : 1.0 - theFY);
                uint32_t thePixel = inBGRA[(size_t)theY * inWidth + theX];
                double theAlpha = (thePixel >> 24) * theShare;
                theSum[3] += theAlpha;
                theSum[2] += ((thePixel >> 16) & 0xff) * theAlpha;
                theSum[1] += ((thePixel >> 8) & 0xff) * theAlpha;
                theSum[0] += (thePixel & 0xff) * theAlpha;
            }
            uint32_t theOut = 0;
            if (theSum[3] >= 0.5) {
                theOut = (uint32_t)(theSum[3] + 0.5) << 24;
                for (int c = 0; c < 3; c++)
                    theOut |= (uint32_t)std::min(255, (int)(theSum[c] / theSum[3] + 0.5)) << (c * 8);
            }
            outBGRA[(size_t)j * theWidth + i] = theOut;
        }
    }
}

extern "C" void* PlatCursorCreateScaled(const uint32_t* inBGRA, int inWidth, int inHeight, int inHotX, int inHotY,
                                        float inScale)
{
    if (!inBGRA || inWidth <= 0 || inHeight <= 0)
        return NULL;
    int theWidth = 0, theHeight = 0;
    PlatCursorScaledSize(inWidth, inHeight, inScale, &theWidth, &theHeight);
    int theHotX = (int)(inHotX * inScale + 0.5f), theHotY = (int)(inHotY * inScale + 0.5f);
    if (theWidth == inWidth && theHeight == inHeight)
        return PlatCursorCreate(inBGRA, inWidth, inHeight, inHotX, inHotY);
    std::vector<uint32_t> thePixels((size_t)theWidth * theHeight);
    PlatCursorScale(inBGRA, inWidth, inHeight, inScale, thePixels.data());
    return PlatCursorCreate(thePixels.data(), theWidth, theHeight, theHotX, theHotY);
}

extern "C" int PlatOpenURL(const char* inURL)
{
    if (!inURL || !SDL_OpenURL(inURL)) {
        sLastError = inURL ? SDL_GetError() : "no URL";
        return 0;
    }
    return 1;
}
