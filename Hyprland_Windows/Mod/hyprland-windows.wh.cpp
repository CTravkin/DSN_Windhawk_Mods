// ==WindhawkMod==
// @id              hyprland-windows
// @name            Hyprland Windows
// @description     Hyprland-style window handling: move, resize, maximize and close windows with Win + mouse from anywhere on them, hide title bars, color window borders, and go round the virtual desktops with Win+Tab
// @version         1.10.24
// @author          hiword9
// @github          https://github.com/HiWord9
// @homepage        https://github.com/HiWord9/hyprland-windows
// @include         *
// @compilerOptions -lcomctl32 -ldwmapi -lgdi32 -lole32 -luuid
// @license         GPL-3.0
// ==/WindhawkMod==
// Build: 158

// ==WindhawkModReadme==
/*
# Hyprland Windows

Window handling the way Hyprland does it, on Windows.

![Hyprland Windows in action](https://raw.githubusercontent.com/HiWord9/hyprland-windows/extra/demo/1.2.0.gif)

* **Win + left mouse button** - drag a window from anywhere on it, not just by
  its title bar.
* **Win + right mouse button** - resize a window from anywhere on it, from
  whichever corner is closest to the cursor. With a setting turned on,
  **Win + Alt + left mouse button** does the same, which a touchpad can hold
  through a drag.
* **Win + mouse wheel** - scale a resizable window around its center or the
  cursor. Two-finger scrolling works on a touchpad.
* **Win + double click** - maximize a window, or restore it. The title bar is
  gone, so the double click that used to be on it now works anywhere on the
  window; the settings offer other things for it to do.
* **Win + middle click** - close the window under the cursor by default. Enable
  **Use additional shortcuts** to assign several key or mouse combinations to
  different actions, including minimize. The first matching entry takes
  priority. An empty list disables the window shortcuts while the list is in use.
* **Ctrl+Alt+H** - hide the focused window's title bar; press it again to bring
  the title bar back.
* **Win+Tab** - go to the next virtual desktop that has windows on it, at once;
  Win+Shift+Tab goes back. With no other one that has windows, it goes to an
  empty desktop - a new one, if there is no other desktop at all, which stays
  like one made with Win+Ctrl+D. Task View moves to Win+Ctrl+Tab.

Moving and resizing feel like the real thing: windows still snap to the screen
edges, dragging one to the top still offers the Windows 11 snap layouts, and
`Esc` cancels a drag in progress. A window you are dragging fades to slightly
translucent while you hold it, the way a Hyprland window does. Hold `Ctrl` as
well and its edges turn magnetic: bring one close to another window or to the
edge of the screen and it lines up with it. Hold `Shift` while resizing to
keep the window's proportions.

Enable **Use translucency and magnetic edges on the title bar** to apply the
same settings when moving a window by its title bar.

Hide title bars automatically for all eligible windows or for selected apps.
Both app lists accept up to 256 entries by executable name or full path and
skip blank rows. Exclusions take priority. Paint and the Snipping Tool are
excluded by default. Restoring a
title bar with a shortcut keeps it visible for that window.

Turn on **Drag from the top edge** to move a window with a hidden title bar
without a modifier. With both top-edge options on, the window resizes from
the upper half of the system resize strip and moves from the adjustable
strip below it. Right-click opens the system menu and double-click maximizes
or restores the window by default. Both actions can be configured below the
switch, along with using the same translucency and magnetic edge settings.

**Show window buttons on hover** reveals the system icons in the upper-right
corner of a window with a hidden title bar, including inactive windows. The
panel stays hidden if the app keeps its own drag area or title-bar buttons.
Unavailable buttons are omitted and the remaining buttons align to the right.
The reveal area starts at the top and right edges and can be sized separately
from the buttons. The fade-in and fade-out times are adjustable.

Give windows a border color - your own, or `accent` to follow the Windows
accent color - and it fades from one color to the other as focus moves, the
way a Hyprland border does. That goes for every window with a frame, or only
for the ones whose title bar is hidden, whichever the settings say.

Everything is configurable in the settings - the hotkey, the modifier key, the
translucency, the magnet, the border, and how much of the frame goes away with
the title bar.

## Good to know

* Apps that draw their own title bar instead of using the system one (Chrome,
  Electron apps, VS Code, Office) are not affected by the hotkey.
* Windows whose message delivery is owned by InputHost keep their native title
  bar and move and resize controls. Subclass-based options are skipped for
  those windows.
* A window with a classic menu bar (File, Edit, ...) can't keep that menu where it
  is once the title bar is gone, so by default it is hidden along with it and
  stays reachable from the keyboard: letting go of `Alt`, or `F10`, brings it
  up over the window until you are done with it. The settings offer the other
  choices.
* Win+Tab switches desktops through a part of Windows that Microsoft doesn't
  publish. It is known for Windows 10 and for Windows 11 from 22H2 on; on a
  build the mod doesn't recognize, Win+Tab stays Task View.
* File Explorer scrolls with two fingers on a touchpad its own way, which the
  mod has no say in: there, Win + two fingers scroll as they always do, and
  the mouse wheel is what scales the window.
* The hotkey, and a window shortcut that is a key, are taken everywhere: a
  program that uses the same keys for something of its own doesn't get them
  while the mod is on. Pick other keys in the settings if one does.

## Conflicts

* [AltDrag](https://windhawk.net/mods/alt-drag) moves and resizes windows with
  a key and the mouse as well, and
  [Slick Window Arrangement](https://windhawk.net/mods/slick-window-arrangement)
  snaps windows while they are dragged. Running either of them alongside this
  mod, two mods act on the same drag: use one of them at a time - or, with
  Slick Window Arrangement, turn this mod's magnetic edges off.

## Source and feedback

The source is on [GitHub](https://github.com/HiWord9/hyprland-windows) -
feedback is welcome.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- drag:
  - modifier: win
    $name: Drag modifier
    $description: >-
      Hold this key and drag with the left mouse button to move a window or
      the right button to resize it
    $options:
    - win: Win (Super)
    - alt: Alt
  - keepAspect: shift
    $name: Keep aspect ratio
    $description: >-
      Hold this key while resizing to keep the window's proportions and
      temporarily disable magnetic edges
    $options:
    - shift: Shift
    - ctrl: Ctrl
    - alt: Alt
    - none: Off
  - translucency: fade
    $name: Translucency while dragging
    $description: Choose which gestures use the opacity and fade times below
    $options:
    - fade: Moving and resizing
    - move: Moving only
    - opaque: Off
  - opacity: 85
    $name: Opacity while dragging
    $description: Window opacity from 10% (nearly transparent) to 100% (fully opaque)
  - fadeIn: 120
    $name: Fade-in time
    $description: Time in milliseconds to reach the selected opacity when a drag starts
  - fadeOut: 60
    $name: Fade-out time
    $description: Time in milliseconds to restore the original opacity when a drag ends
  - fadeTitleBar: false
    $name: Use translucency and magnetic edges on the title bar
    $description: Applies the same translucency and snapping settings as dragging with the modifier
  - click: auto
    $name: Modifier + click without dragging
    $options:
    - auto: Pass the click to the app with Alt or grab the window with Win
    - app: Pass the click to the app
    - window: Grab the window
  - wheel: true
    $name: Resize with modifier + mouse wheel
    $description: >-
      Hold the drag modifier and scroll over a resizable window
  - wheelStep: 10
    $name: Wheel resize step
    $description: Resize step per wheel notch, as a percentage
  - wheelAround: center
    $name: Wheel resize anchor
    $description: Point that stays in place as the wheel resizes the window
    $options:
    - center: Window center (grab point while dragging)
    - cursor: Pointer (grab point while dragging)
    - centerAlways: Window center at all times
  - leftResize: false
    $name: Resize with the left mouse button
    $description: >-
      Hold Win and Alt and drag with the left button to resize, leaving Alt
      unassigned to aspect ratio or snapping if Win is the drag modifier
  $name: Moving and resizing
- snap:
  - mode: both
    $name: Snap targets
    $description: >-
      Snap a window to nearby edges while moving or resizing it
    $options:
    - both: Window and screen edges
    - windows: Window edges only
    - monitor: Screen edges only
    - none: Off
  - modifier: ctrl
    $name: Magnetic edges modifier
    $description: Key that controls when edges snap during a drag
    $options:
    - ctrl: Ctrl
    - shift: Shift
    - alt: Alt
    - none: Snap without an extra key
  - modifierWhen: hold
    $name: When to snap
    $options:
    - hold: While the magnetic edges modifier is held
    - suppress: Unless the magnetic edges modifier is held
  - distance: 12
    $name: Snap distance
    $description: Maximum distance between edges for snapping, in pixels at 100% scaling
  - windowGap: 0
    $name: Gap between windows
    $description: Gap in pixels after snapping to another window
  - monitorGap: 0
    $name: Gap at screen edges
    $description: Gap in pixels after snapping to a screen edge
  $name: Magnetic edges
- gestures:
  - doubleClickAction: maximize
    $name: Modifier + double-click action
    $description: >-
      Double-click a window while holding the drag modifier to run the selected action
    $options:
    - maximize: Maximize or restore the window
    - minimize: Minimize the window
    - titleBar: Hide or restore the title bar
    - close: Close the window
    - none: Do nothing
  - doubleClickTime: 0
    $name: Double-click interval
    $description: >-
      Maximum time between clicks in milliseconds, with 0 using the Windows mouse setting
  - shortcut: Win+MButton
    $name: Single window shortcut
    $description: >-
      Keyboard shortcuts target the focused window and mouse shortcuts target
      the window under the pointer, with "none" turning the shortcut off
  - shortcutAction: close
    $name: Single window shortcut action
    $options:
    - close: Close the window
    - maximize: Maximize or restore the window
    - minimize: Minimize the window
    - titleBar: Hide or restore the title bar
    - none: Do nothing
  - useShortcutList: false
    $name: Use additional shortcuts
    $description: >-
      Switch from the single shortcut to the list below, with an empty list
      turning window shortcuts off
  - shortcuts:
    - - shortcut: ""
        $name: Shortcut
      - action: none
        $name: Action
        $options:
        - close: Close the window
        - maximize: Maximize or restore the window
        - minimize: Minimize the window
        - titleBar: Hide or restore the title bar
        - none: Do nothing
    $name: Additional shortcuts
    $description: >-
      Keyboard shortcuts such as Alt+Q act on the focused window and mouse
      shortcuts such as Win+MButton act on the window under the pointer, with
      the first matching entry taking priority
  $name: Gestures
- titleBar:
  - hotkey: Ctrl+Alt+H
    $name: Title bar shortcut
    $description: >-
      Keyboard shortcut for hiding or restoring the focused window's title bar,
      with "none" turning it off
  - hideByDefault: false
    $name: Hide title bars by default
    $description: >-
      Hide title bars on eligible new windows outside the exception list, with
      the title bar shortcut available to restore them
  - exclude:
    - mspaint.exe
    - SnippingTool.exe
    $name: Apps excluded from automatic hiding
    $description: >-
      Enter executable names or full paths for apps that should keep their
      title bars during automatic hiding
  - include:
    - ""
    $name: Apps with automatic title bar hiding
    $description: >-
      Enter executable names or full paths for apps that should hide their title
      bars even when the global switch is off, with exclusions taking priority
  - menuBar: hide
    $name: Windows with a classic menu bar
    $description: Choose which bars stay visible in windows with menus like File and Edit
    $options:
    - hide: Hide both bars (use Alt or F10 to open the menu)
    - keepMenu: Keep the menu bar
    - skip: Keep both bars
  - corners: default
    $name: Window corners
    $description: Corner style for windows with a hidden title bar
    $options:
    - default: System default
    - round: Rounded
    - roundsmall: Slightly rounded
    - none: Square
  - topEdgeResize: false
    $name: Resize from the top edge
    $description: >-
      Use the top few pixels as a resize handle when the title bar is hidden,
      taking precedence over app controls in that strip
  - topEdgeDrag: false
    $name: Drag from the top edge
    $description: >-
      With both options on, the full drag strip starts below the halved resize
      strip on restored, resizable windows
  - topEdgeDragOptions:
    - height: 8
      $name: Drag strip height
      $description: Height in pixels at 100% scaling, from 1 to 64
    - cursor: false
      $name: Show the move cursor
    - systemMenu: true
      $name: Open the system menu with a right-click
      $description: The menu opens at the pointer
    - doubleClick: true
      $name: Maximize or restore with a double-click
      $description: Double-clicks with the drag modifier use the action in Gestures
    - translucency: false
      $name: Use translucency and magnetic edges
      $description: Applies the same translucency and snapping settings as dragging with the modifier
    $name: " "
  - captionPanel: false
    $name: Show window buttons on hover
    $description: Show the available window buttons in the upper-right corner when the title bar is hidden
  - captionPanelOptions:
    - revealHeight: 8
      $name: Reveal area height
      $description: Distance from the top edge in pixels at 100% scaling, with 0 using the height of the buttons
    - revealWidth: 0
      $name: Reveal area width
      $description: Distance from the right edge in pixels at 100% scaling, with 0 using the width of the buttons
    - fadeIn: 60
      $name: Fade-in time
      $description: Time to show the buttons in milliseconds, with 0 for an instant transition
    - fadeOut: 120
      $name: Fade-out time
      $description: Time to hide the buttons in milliseconds, with 0 for an instant transition
    $name: " "
  $name: Title bar
- border:
  - active: ""
    $name: Active window border
  - inactive: ""
    $name: Inactive window border
  - framelessOnly: false
    $name: Only windows with a hidden title bar
    $description: Turn this off to apply the colors to all framed windows
  - fadeDuration: 150
    $name: Border color fade time
    $description: >-
      Time in milliseconds for the color to change when focus moves, with 0 for
      an instant change
  $name: Border colors
  $description: >-
    Use #RRGGBB for a custom color, "accent" for the Windows accent color,
    "none" for no border or a blank field for the system default
- desktops:
  - winTab: true
    $name: Switch desktops with Win+Tab
    $description: >-
      Use Win+Tab and Win+Shift+Tab to cycle between desktops that have windows
      and Win+Ctrl+Tab to open Task View
  - toEmpty: true
    $name: Switch to an empty desktop
    $description: >-
      When no other desktop has windows, switch to an empty desktop and create
      one if needed, or open Task View when this setting is off
  $name: Virtual desktops
*/
// ==/WindhawkModSettings==

// Assembled by Tools/bundle.py from the modules in Mod/Source/ -
// https://github.com/HiWord9/hyprland-windows

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/common.h
////////////////////////////////////////////////////////////////////////////////
// Everything the modules share: the system headers they all need, the settings
// they all read, and a declaration for every function or global that crosses a
// file boundary.
//
// Each Mod/Source/*.cpp includes only this header, which keeps every module a valid
// translation unit on its own (so an IDE resolves references and can check a
// single file), while Tools/bundle.py concatenates them into the one
// mod.wh.cpp file Windhawk wants.

#include <windhawk_utils.h>

#include <dwmapi.h>
#include <objectarray.h>
#include <servprov.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <windowsx.h>

#include <algorithm>
#include <atomic>
#include <bitset>
#include <cmath>
#include <cstdlib>
#include <cwctype>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

////////////////////////////////////////////////////////////////////////////////
// Unloading

// Set before anything is torn down. Everything that installs a hook or a
// subclass checks it (holding the same lock the teardown takes) so that
// nothing of ours is put back in place behind the teardown's back.
extern std::atomic<bool> g_uninitializing;
extern std::mutex g_registrationMutex;
extern std::mutex g_modLogMutex;

// Deferred callbacks can outlive the Windhawk engine context that owns Wh_Log.
#define ModLog(...)                                \
    do {                                           \
        std::lock_guard logLock(g_modLogMutex);      \
        if (!g_uninitializing) {                   \
            Wh_Log(__VA_ARGS__);                   \
        }                                          \
    } while (false)

// How many hook procedures and worker threads of ours are running right now.
// UnhookWindowsHookEx does not wait for a hook procedure that is executing on
// another thread, so Wh_ModUninit waits for this to reach zero before letting
// the image go.
extern std::atomic<int> g_modRefCount;

struct ModRef {
    ModRef();
    ~ModRef();
    ModRef(const ModRef&) = delete;
    ModRef& operator=(const ModRef&) = delete;

private:
    bool duringShutdown;
};

// Starts a worker thread that holds a reference, which the thread drops as
// it ends, and keeps its handle for Wh_ModUninit to wait on.
bool StartModThread(LPTHREAD_START_ROUTINE proc,
                    void* param,
                    DWORD* threadId = nullptr);
HANDLE CreateModReadyEvent(HANDLE* workerReady);
bool MatchesModTeardownToken(LPARAM token);
bool IsModTeardownRequest(LPARAM token);
bool CanTeardownOnCurrentThread();
bool RestoreDragInput();
bool RecordModCallbackThread();
bool AcknowledgeCallbackReturns(DWORD start, DWORD budget, bool readyToAcknowledge);
void AbandonCallbackReturnProof();

////////////////////////////////////////////////////////////////////////////////
// Animation

// How far along an animation is, eased in and out (smoothstep) so that a short
// one reads as a movement rather than a jump. Every animation in the mod runs
// on this curve, so they all feel like the same piece of work.
inline double AnimationProgress(int elapsedMs, int durationMs) {
    if (durationMs <= 0 || elapsedMs >= durationMs) {
        return 1.0;
    }
    if (elapsedMs <= 0) {
        return 0.0;
    }
    double t = (double)elapsedMs / durationMs;
    return t * t * (3.0 - 2.0 * t);
}

////////////////////////////////////////////////////////////////////////////////
// Settings

enum class DragModifier { Win, Alt };
enum class MenuBarMode { Hide, KeepMenu, Skip };
// What a mouse gesture with the modifier held does to a window.
enum class WindowAction { None, ToggleMaximize, ToggleTitleBar, Close, Minimize };
// Which drags fade the window they are dragging.
enum class DragTranslucency { Both, MoveOnly, Off };
// What the mouse wheel grows and shrinks a window around: its center - or
// the point the cursor holds it by while it is moved - the cursor, or its
// center even while it is moved.
enum class WheelAnchor { CenterOrHold, Cursor, Center };
// Where a click with the modifier held goes when the mouse doesn't move.
enum class ModifierClick { Auto, App, Window };
// What a dragged window's edges are magnetic to.
enum class SnapMode { Both, Monitor, Windows, Off };

// Sentinel for "leave the DWM attribute alone" (not a valid DWM color value).
constexpr COLORREF kColorUntouched = 0xFFFFFFFD;
// And for "whatever the Windows accent color is". Kept as a sentinel rather
// than resolved when the settings are read, so that an accent color that
// changes afterwards is followed without reparsing anything.
constexpr COLORREF kColorAccent = 0xFFFFFFFC;

// The translucency of a dragged window, and how long it takes to get there
// and back. Also what a setting Windhawk has never written out means, since
// none of the three is usefully zero.
constexpr int kDefaultDragOpacity = 85;
constexpr int kDefaultDragFadeIn = 120;
constexpr int kDefaultDragFadeOut = 60;
constexpr int kDefaultWheelStep = 10;  // percent per notch
constexpr int kDefaultTopEdgeDragHeight = 8;  // pixels at 96 DPI

// How long the border color takes to cross from one setting to the other when
// focus moves.
constexpr int kDefaultBorderFade = 150;

// How close an edge has to come before it sticks, in units of a 96 dpi pixel
// so that the pull feels the same whatever a monitor is scaled to.
constexpr int kDefaultSnapDistance = 12;

// A parsed combination of modifiers and one key or mouse button. vk == 0
// means there is no binding. Small and trivially copyable, so the settings
// can hold one whole rather than a field at a time.
struct Hotkey {
    UINT vk = 0;
    bool ctrl = false;
    bool alt = false;
    bool shift = false;
    bool win = false;
};

struct WindowShortcut {
    Hotkey hotkey;
    WindowAction action = WindowAction::None;
};

constexpr PCWSTR kDefaultHotkey = L"Ctrl+Alt+H";
constexpr PCWSTR kDefaultWindowShortcut = L"Win+MButton";

struct Settings {
    std::atomic<Hotkey> hotkey{};
    std::mutex windowShortcutsMutex;
    std::vector<WindowShortcut> windowShortcuts;
    std::atomic<DragModifier> dragModifier{DragModifier::Win};
    std::atomic<ModifierClick> modifierClick{ModifierClick::Auto};
    // The other one of Win and Alt held as well: the left button resizes.
    std::atomic<bool> leftResize{false};
    std::atomic<bool> topEdgeResize{false};
    std::atomic<bool> topEdgeDrag{false};
    std::atomic<int> topEdgeDragHeight{kDefaultTopEdgeDragHeight};
    std::atomic<bool> topEdgeDragCursor{false};
    std::atomic<bool> topEdgeDragSystemMenu{true};
    std::atomic<bool> topEdgeDragDoubleClick{true};
    std::atomic<bool> topEdgeDragEffects{false};
    std::atomic<bool> captionPanelEnabled{false};
    std::atomic<int> captionPanelRevealHeight{8};
    std::atomic<int> captionPanelRevealWidth{0};
    std::atomic<int> captionPanelFadeIn{60};
    std::atomic<int> captionPanelFadeOut{120};
    std::atomic<WindowAction> doubleClickAction{WindowAction::ToggleMaximize};
    std::atomic<int> doubleClickTime{0};  // 0: the Windows double-click speed
    std::atomic<DragTranslucency> dragTranslucency{DragTranslucency::Both};
    std::atomic<int> dragOpacity{kDefaultDragOpacity};
    std::atomic<int> dragFadeIn{kDefaultDragFadeIn};
    std::atomic<int> dragFadeOut{kDefaultDragFadeOut};
    std::atomic<bool> titleBarDragEffects{false};
    std::atomic<bool> wheelScale{true};
    std::atomic<int> wheelStep{kDefaultWheelStep};
    std::atomic<WheelAnchor> wheelAnchor{WheelAnchor::CenterOrHold};
    std::atomic<MenuBarMode> menuBarMode{MenuBarMode::Hide};
    std::atomic<bool> hideByDefault{false};
    std::atomic<COLORREF> borderActive{kColorUntouched};
    std::atomic<COLORREF> borderInactive{kColorUntouched};
    // Off: the border colors apply to every window with a frame. On: only to
    // the ones the mod has taken the title bar from.
    std::atomic<bool> borderFramelessOnly{false};
    std::atomic<int> borderFadeDuration{kDefaultBorderFade};
    std::atomic<bool> desktopWinTab{true};
    std::atomic<bool> desktopToEmpty{true};  // with nowhere to go
    std::atomic<int> corners{DWMWCP_DEFAULT};
    std::atomic<SnapMode> snap{SnapMode::Both};
    std::atomic<int> snapDistance{kDefaultSnapDistance};
    std::atomic<int> snapWindowGap{0};
    std::atomic<int> snapMonitorGap{0};
    std::atomic<UINT> keepAspectVk{VK_SHIFT};   // 0: never keep the ratio
    std::atomic<UINT> snapModifierVk{VK_CONTROL};  // 0: no extra key at all
    std::atomic<bool> snapModifierHold{true};   // false: it suppresses instead
};

extern Settings g_settings;

std::wstring NormalizeSettingString(PCWSTR raw);
std::wstring ThisProgramName();
UINT ParseKeyName(PCWSTR raw);
// An empty setting means the documented default, which is not the same one
// for every binding - Windhawk hands out an empty string for a setting it has
// never written.
Hotkey ParseHotkey(PCWSTR raw, PCWSTR whenEmpty = kDefaultHotkey);
COLORREF ParseBorderColor(PCWSTR raw);
MenuBarMode ParseMenuBarMode(PCWSTR raw);
int ParseCorners(PCWSTR raw);
DragTranslucency ParseDragTranslucency(PCWSTR raw);
WheelAnchor ParseWheelAnchor(PCWSTR raw);
ModifierClick ParseModifierClick(PCWSTR raw);
SnapMode ParseSnapMode(PCWSTR raw);
bool ParseSnapModifierHold(PCWSTR raw);
// A single modifier key, as a virtual key; 0 when the setting turns it off.
UINT ParseModifierVk(PCWSTR raw, UINT whenEmpty);
WindowAction ParseWindowAction(PCWSTR raw, WindowAction whenEmpty);
int ClampedSetting(int value, int fallback, int low, int high);
void LoadSettings();

////////////////////////////////////////////////////////////////////////////////
// Which windows we may touch, and their metrics

bool IsExcludedClass(HWND hwnd);
bool HasFrameStyles(LONG_PTR style);
bool IsFrameWindow(HWND hwnd);
bool IsAutoHideCandidate(HWND hwnd);
UINT WindowDpi(HWND hwnd);
int ResizeHandleHeightForDpi(UINT dpi);
int ResizeHandleHeight(HWND hwnd);

////////////////////////////////////////////////////////////////////////////////
// Non-client layout of a window with a hidden title bar

int MaximizedTopInset(HWND hwnd, const RECT& proposed);
bool IsNativeCaptionHidden(HWND hwnd);
RECT CaptionFrameOf(HWND hwnd);
LRESULT OnNcCalcSize(HWND hwnd, WPARAM wParam, LPARAM lParam);
LRESULT AdjustHitTest(HWND hwnd, LRESULT hit, LPARAM lParam, bool keepMenu);
bool IsTopResizeHit(LRESULT hit);
enum class CaptionSource { None, Window, Mod };
CaptionSource GetFramelessCaptionSource(HWND hwnd, LPARAM point);

////////////////////////////////////////////////////////////////////////////////
// DWM decorations

bool BorderColorsWanted();
bool IsBorderColorTarget(HWND hwnd);
COLORREF AccentBorderColor();
COLORREF BorderColorFor(bool active);
// The border color last written to a window, which is where a fade starts
// from. kColorUntouched when nothing of ours is on it.
COLORREF CurrentBorderColor(HWND hwnd);
bool IsBlendableColor(COLORREF color);
COLORREF BlendColor(COLORREF from, COLORREF to, double t);
void ApplyBorderColor(HWND hwnd, bool active);
void RestoreBorderColor(HWND hwnd);
void RefreshBorderColor(HWND hwnd);
void RefreshBorderColors();
void RestoreAllBorderColors();
void ReapplyBorderColorAfterActivation(HWND hwnd);
std::vector<HWND> SnapshotColoredWindows();
void ForgetBorderColor(HWND hwnd);
// A window's own thread reporting that it has gained or lost focus.
void OnWindowActivation(HWND hwnd, bool active);
// The border color on a focus change, faded across instead of switched.
void AnimateBorderColor(HWND hwnd, bool active);
void CancelBorderFade(HWND hwnd);
void FinishBorderFades();
void ApplyCorners(HWND hwnd);

////////////////////////////////////////////////////////////////////////////////
// Hiding / restoring the title bar

// Every request to hide/restore a title bar is posted to the window as
// `g_msgFrameless` and handled on the window's own thread, which is the only
// thread that may (un)subclass it.
// kActionAutoHide is the "hide by default" path. Unlike the explicit actions it
// is re-checked when it runs, because by then the window may have turned out to
// be something we should not touch.
enum FramelessAction : WPARAM {
    kActionToggle = 0,
    kActionHide = 1,
    kActionShow = 2,
    kActionAutoHide = 3,
    kActionCaptionHover = 4,
    kActionRestoreAutoHidden = 5,
    kActionRefreshLayout = 6,
    kActionRefreshBorder = 7,
};

extern UINT g_msgFrameless;  // RegisterWindowMessage, set in Wh_ModInit
extern UINT g_msgEdgeInput;

constexpr UINT_PTR kSubclassId = 0x48597072;  // 'Hypr'
inline constexpr PCWSTR kManagedFrameProperty = L"HyprlandWindows.ManagedFrame_" WH_MOD_ID;

bool IsFrameless(HWND hwnd);
ULONGLONG FramelessWindowId(HWND hwnd);
bool CanAutomaticallyHide(HWND hwnd);
bool CanInstallWindowSubclass(HWND hwnd);
bool TryInstallWindowSubclass(HWND hwnd, SUBCLASSPROC proc, UINT_PTR id, DWORD_PTR data);
bool HasManuallyShownWindows();
void ForgetManuallyShownWindow(HWND hwnd);
void TrackFramelessEdgeChild(HWND child);
bool FillsClientArea(HWND child, HWND root);
std::vector<HWND> SnapshotFramelessWindows(bool autoHiddenOnly = false);
void RefreshFrame(HWND hwnd);
bool MakeFrameless(HWND hwnd, bool autoHidden);
void RestoreFrame(HWND hwnd);
void ReconcileFramelessLayout(HWND hwnd);
bool IsCaptionPanelWindow(HWND hwnd);
void CancelCaptionPanelPressFromOtherWindow();
bool HasAppCaptionButtons(HWND owner, DWORD now = GetTickCount(), bool refresh = false);
bool HasAppCaptionControls(HWND owner, DWORD now, bool refresh = false);
enum class AppCaptionPart { Buttons, DragArea };
bool ProbeAppCaption(HWND owner, AppCaptionPart part);
bool IsProbingAppCaption();
void OnCaptionPanelMouseMove(HWND hwnd, POINT point);
void DismissCaptionPanel(HWND owner);
bool UnregisterCaptionPanelClass();
void HandleFramelessRequest(HWND hwnd, WPARAM action);
void RequestFrameless(HWND hwnd, WPARAM action);
void AutoHideExistingWindows();
void RestoreAutoHiddenWindows();

////////////////////////////////////////////////////////////////////////////////
// Hotkey

bool HandleHotkey(const MSG* msg);
void TrackModifierDoubleClickInput(const MSG* msg);
void ResetModifierDoubleClick();

////////////////////////////////////////////////////////////////////////////////
// Win + mouse: Start-menu suppression and the drags themselves

constexpr WORD kMaskVk = 0xE8;  // unassigned VK, only used as "a key was hit"
// Marks the keystrokes the mod injects to keep the Start menu shut, so its
// own low-level hook lets them through.
constexpr ULONG_PTR kInjectedMarker = 0x48797072;  // 'Hypr'
// And a press the shell's mouse hook took, pressed again by the window it was
// for - see mouse.cpp. An ordinary press for everything but that hook.
constexpr ULONG_PTR kReplayMarker = 0x48797073;  // 'Hyps'

void ArmWinMask(bool usingWin, bool usingAlt = false);
void MaskModifierTap();
bool WinKeyDown();
bool AltKeyDown();
bool IsShellProcess();
bool IsElevatedProcess();
void StartKeyboardServer();
void StartKeyboardServerForWindow();
void ShutdownKeyboardServer();
bool HandleBindingKey(UINT vk, bool down);

// Win+Tab through the virtual desktops - see desktops.cpp.
void StartDesktopThread();
void DesktopSettingsChanged();
void ShutdownDesktopThread();
bool HandleDesktopHotkey(const MSG* msg);
void BringDesktopForwardForKey(UINT vk);

// A drag is requested with this message, posted to the window that is to be
// moved or resized - see the comment at the top of drag.cpp.
extern UINT g_msgDrag;  // RegisterWindowMessage, set in Wh_ModInit

enum DragKind : WPARAM {
    kDragMove = 0,
    kDragResize = 1,
    // Not a drag: the drag is over, and the window's own thread is the only
    // one that may take the mod's WS_EX_LAYERED back off - see drag_fade.cpp.
    kDragUnfade = 2,
    // Nor is this one: a gesture that asks the window to do something to
    // itself, with the WindowAction in lParam - see actions.cpp.
    kDragAction = 3,
    // Sent, not posted, and answered by the drag subclass rather than by the
    // message hook: the teardown taking that subclass off - see snap.cpp.
    kDragUnsnap = 4,
    // From the shell's mouse hook: a press it took over content that gets its
    // input past the message queue, to be pressed again where the window sees
    // it, with the MOUSEEVENTF_ flag of the left or right button going down
    // in lParam - see mouse.cpp.
    kDragUncover = 5,
    // And once that press has gone through: the window covers up again.
    kDragCover = 6,
    // From the shell's mouse hook as well: the modifier held and the wheel
    // turned over the window, by the wheel delta in lParam - see actions.cpp.
    kDragScale = 7,
    // Sent by the teardown: a subclass waiting for a touchpad's question,
    // taken off - see mouse.cpp.
    kDragUntouch = 8,
    // A resize, with the left button held rather than the right - see
    // drag.cpp.
    kDragResizeLeft = 9,
    // A private queue packet rewritten by the owner after removing it.
    // Code 10 was used by an earlier release and is retired.
    kDragDispatch = 11,
    kDragStop = 12,
};

bool IsDragModifierDown();
bool IsLeftResizeDown();
LRESULT CALLBACK LowLevelMouseProc(int code, WPARAM wParam, LPARAM lParam);
void FlushLateMouseReleases();
bool HasCompositionContentWindow();
void EndWheelTurn();
void KeepTouchpadFromApp(HWND hwnd, WPARAM pointerHitTest);
std::vector<HWND> SnapshotTouchpadWindows();
void UncoverAndPress(HWND root, const MSG* msg);
void RestoreUncoveredAfterReplay();
void RestoreUncovered(bool allThreads = false);
void RestoreAllUncovered();
bool HasUncoveredWindows();
bool IsThreadInMoveSizeLoop(DWORD threadId);
bool IsInMoveSizeLoop();
int PhysicalButtonVk(bool right);
void ForceLeftButtonDown();
UINT ResizeEdgeForPoint(const RECT& rc, POINT pt);
bool RequestDrag(HWND root, WPARAM kind, POINT pt);
bool CanRequestModifierDrag(HWND root);
bool QueueModifierDragDispatch(MSG* msg);
bool MakeModifierDragCommand(HWND root, WPARAM kind, POINT point, WPARAM* command);
bool PrepareModifierDragInput(WPARAM kind);
bool RestoreModifierDragPreparation();
void BeginModifierDrag(HWND root, WPARAM kind, POINT pt);
std::vector<HWND> SnapshotModifierDragWindows();
void ClearModifierDragReadiness();

// Runs on the target window's thread and rewrites the request into the system
// command that starts a move or size loop. Returns false if there is nothing
// to start, which means the message is to be swallowed.

bool HandleDragRequest(MSG* msg);
bool HandleScaleTimer(const MSG* msg);
void CancelPendingScale();
// After a drag: the left button the loop needed held, let go again.
void ReleaseForcedLeftButton();
// Alt, kept from a move loop that would take it for a snap modifier.
void TrackAltInMove(const MSG* msg);
void RestoreHiddenAlt();
bool HandleModifierButtonDown(const MSG* msg, bool right);
// A held press that turned out to be a click, handed to the application.
bool ReplayHeldPress(MSG* msg, bool right);
bool HandleButtonUp(bool right);
bool HandleLeftButtonUp();

////////////////////////////////////////////////////////////////////////////////
// Gestures with the modifier held, and what they do to a window

// A binding matches when its key or button is the one that just arrived and
// the modifiers are held.
bool IsMouseButtonVk(UINT vk);
UINT ButtonVkForMessage(UINT message, WPARAM wParam);
bool MatchesShortcut(const Hotkey& binding, UINT vk, bool now = false);
WindowShortcut FindWindowShortcut(UINT vk, bool now = false);
bool HandleShortcutButton(const MSG* msg);
bool HandleShortcutButtonUp(const MSG* msg);

int DoubleClickTimeMs();
// Whether this press and the one before it on this thread are a double click.
// Takes the tick instead of reading the clock, so the rules are testable.
bool IsDoubleClickAt(HWND root, POINT pt, DWORD tick);
bool TakeWindowAction(MSG* msg, WindowAction action);
bool CanTakeAction(HWND root, WindowAction action);
bool IsSystemCommandEnabled(HWND hwnd, UINT command);
bool CanTakeActionUnderCursor(HWND root, WindowAction action);
bool CanScale(HWND root);
void ScaleWindow(HWND root, int wheelDelta);
void RequestWindowAction(HWND root, WindowAction action);

////////////////////////////////////////////////////////////////////////////////
// Magnetic edges, and the aspect ratio while resizing

RECT VisibleFrameOf(HWND hwnd);
RECT FrameInsetOf(HWND hwnd);
RECT WindowToFrame(const RECT& rc, const RECT& inset);
RECT FrameToWindow(const RECT& rc, const RECT& inset);
bool SnapAllowedWith(bool modifierDown);
bool SnapAllowed();
enum class DragSource { Modifier, Caption };
void BeginDragSnap(HWND root, WPARAM kind, POINT pt, DragSource source = DragSource::Modifier);
void EndDragSnap(HWND hwnd);
bool ScaleDraggedWindow(HWND hwnd, double factor);
std::vector<HWND> SnapshotSnappedWindows();

////////////////////////////////////////////////////////////////////////////////
// Translucency while dragging

BYTE DragAlphaFor(BYTE baseAlpha, int opacityPercent);
BYTE FadeAlphaAt(BYTE from, BYTE to, int durationMs, int elapsedMs);
void BeginDragFade(HWND root, WPARAM kind);
void EndDragFade(HWND hwnd);
std::vector<HWND> SnapshotFadedWindows();

////////////////////////////////////////////////////////////////////////////////
// The hooked APIs

void ProcessRetrievedMessage(MSG* msg);
void OnWindowCreated(HWND hwnd, DWORD dwStyle);

// Message interception lives in a WH_GETMESSAGE hook, one per pumping thread -
// see the comment at the top of hooks.cpp for why it is not an API hook.
void InstallMessageHookForThread();
void InstallMessageHooks();
void RemoveMessageHooks();

using CreateWindowExW_t = decltype(&CreateWindowExW);
using CreateWindowExA_t = decltype(&CreateWindowExA);

extern CreateWindowExW_t CreateWindowExW_Original;
extern CreateWindowExA_t CreateWindowExA_Original;

HWND WINAPI CreateWindowExW_Hook(DWORD dwExStyle,
                                 LPCWSTR lpClassName,
                                 LPCWSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam);
HWND WINAPI CreateWindowExA_Hook(DWORD dwExStyle,
                                 LPCSTR lpClassName,
                                 LPCSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam);

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/settings.cpp
////////////////////////////////////////////////////////////////////////////////
// Reading and parsing the mod's user settings.

Settings g_settings;

static std::wstring TrimSettingString(PCWSTR raw) {
    std::wstring s = raw ? raw : L"";
    auto notSpace = [](wchar_t c) { return !std::iswspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

std::wstring NormalizeSettingString(PCWSTR raw) {
    std::wstring s = TrimSettingString(raw);
    for (auto& c : s) {
        c = (wchar_t)std::towupper(c);
    }
    return s;
}

static void NormalizeProgramPath(std::wstring& path) {
    std::replace(path.begin(), path.end(), L'/', L'\\');
    if (path.starts_with(L"\\\\?\\")) {
        if (path.size() >= 8 &&
            CompareStringOrdinal(path.c_str() + 4, 4, L"UNC\\", 4, TRUE) == CSTR_EQUAL) {
            path.replace(0, 8, L"\\\\");
        } else if (path.size() >= 7 && path[5] == L':' && path[6] == L'\\') {
            path.erase(0, 4);
        }
    }
}

static const std::wstring& ThisProgramPath() {
    static const std::wstring path = [] {
        constexpr size_t maxLength = 32768;
        std::wstring buffer(MAX_PATH, L'\0');
        for (;;) {
            const auto length = GetModuleFileNameW(nullptr, buffer.data(),
                                                   static_cast<DWORD>(buffer.size()));
            if (!length) {
                return std::wstring{};
            }
            if (length < buffer.size()) {
                buffer.resize(length);
                NormalizeProgramPath(buffer);
                return buffer;
            }
            if (buffer.size() == maxLength) {
                return std::wstring{};
            }
            buffer.resize(std::min(buffer.size() * 2, maxLength));
        }
    }();
    return path;
}

static PCWSTR ProgramFileName(const std::wstring& path) {
    const auto slash = path.find_last_of(L"\\/");
    return path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1);
}

std::wstring ThisProgramName() {
    return ProgramFileName(ThisProgramPath());
}

static bool ProgramEntryMatches(PCWSTR entry, const std::wstring& programPath) {
    std::wstring pattern = TrimSettingString(entry);
    if (pattern.size() >= 2 && pattern.front() == L'"' && pattern.back() == L'"') {
        pattern = pattern.substr(1, pattern.size() - 2);
    }
    if (pattern.empty() || programPath.empty()) {
        return false;
    }
    const bool isPath = pattern.find_first_of(L"\\/:") != std::wstring::npos;
    if (isPath) {
        NormalizeProgramPath(pattern);
    }
    PCWSTR target = isPath ? programPath.c_str() : ProgramFileName(programPath);
    return CompareStringOrdinal(pattern.c_str(), -1, target, -1, TRUE) == CSTR_EQUAL;
}

// Windhawk's indexed settings API has no way to enumerate rows or distinguish
// an empty entry from a missing one. Support indices 0 through 255.
constexpr int kMaxProgramListEntries = 256;

static bool ProgramInListSetting(PCWSTR name) {
    const auto& program = ThisProgramPath();
    for (int i = 0; i < kMaxProgramListEntries; i++) {
        WindhawkUtils::StringSetting entry(
            Wh_GetStringSetting(L"%s[%d]", name, i));
        if (*entry.get() && ProgramEntryMatches(entry, program)) {
            return true;
        }
    }
    return false;
}

// Turns the "key" setting into a virtual key code, 0 if unusable.
UINT ParseKeyName(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s.empty()) {
        return 0;
    }

    if (s.rfind(L"VK_", 0) == 0) {
        s = s.substr(3);
    }

    if (s.size() == 1) {
        wchar_t c = s[0];
        if ((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9')) {
            return c;
        }
        SHORT vk = VkKeyScanW(c);
        return vk == -1 ? 0 : (vk & 0xFF);
    }

    if (s.size() > 2 && s[0] == L'0' && s[1] == L'X') {
        return (UINT)wcstoul(s.c_str() + 2, nullptr, 16) & 0xFF;
    }

    if (s[0] == L'F' && s.size() <= 3 &&
        std::all_of(s.begin() + 1, s.end(),
                    [](wchar_t c) { return std::iswdigit(c) != 0; })) {
        int n = _wtoi(s.c_str() + 1);
        if (n >= 1 && n <= 24) {
            return VK_F1 + n - 1;
        }
        return 0;
    }

    static const struct {
        PCWSTR name;
        UINT vk;
    } kNames[] = {
        {L"SPACE", VK_SPACE},        {L"TAB", VK_TAB},
        {L"ENTER", VK_RETURN},       {L"RETURN", VK_RETURN},
        {L"ESC", VK_ESCAPE},         {L"ESCAPE", VK_ESCAPE},
        {L"BACKSPACE", VK_BACK},     {L"BACK", VK_BACK},
        {L"INSERT", VK_INSERT},      {L"INS", VK_INSERT},
        {L"DELETE", VK_DELETE},      {L"DEL", VK_DELETE},
        {L"HOME", VK_HOME},          {L"END", VK_END},
        {L"PAGEUP", VK_PRIOR},       {L"PRIOR", VK_PRIOR},
        {L"PAGEDOWN", VK_NEXT},      {L"NEXT", VK_NEXT},
        {L"UP", VK_UP},              {L"DOWN", VK_DOWN},
        {L"LEFT", VK_LEFT},          {L"RIGHT", VK_RIGHT},
        {L"PAUSE", VK_PAUSE},        {L"SCROLLLOCK", VK_SCROLL},
        {L"SCROLL", VK_SCROLL},      {L"PRINTSCREEN", VK_SNAPSHOT},
        {L"SNAPSHOT", VK_SNAPSHOT},  {L"CAPSLOCK", VK_CAPITAL},
        {L"CAPITAL", VK_CAPITAL},    {L"NUMLOCK", VK_NUMLOCK},
        {L"APPS", VK_APPS},          {L"MENU", VK_APPS},
        {L"NUMPAD0", VK_NUMPAD0},    {L"NUMPAD1", VK_NUMPAD1},
        {L"NUMPAD2", VK_NUMPAD2},    {L"NUMPAD3", VK_NUMPAD3},
        {L"NUMPAD4", VK_NUMPAD4},    {L"NUMPAD5", VK_NUMPAD5},
        {L"NUMPAD6", VK_NUMPAD6},    {L"NUMPAD7", VK_NUMPAD7},
        {L"NUMPAD8", VK_NUMPAD8},    {L"NUMPAD9", VK_NUMPAD9},
        {L"MULTIPLY", VK_MULTIPLY},  {L"ADD", VK_ADD},
        {L"SUBTRACT", VK_SUBTRACT},  {L"DECIMAL", VK_DECIMAL},
        {L"DIVIDE", VK_DIVIDE},
        // Mouse buttons, so that a binding can be a click as easily as a key.
        {L"MBUTTON", VK_MBUTTON},    {L"MIDDLE", VK_MBUTTON},
        {L"XBUTTON1", VK_XBUTTON1},  {L"X1", VK_XBUTTON1},
        {L"XBUTTON2", VK_XBUTTON2},  {L"X2", VK_XBUTTON2},
        {L"LBUTTON", VK_LBUTTON},    {L"RBUTTON", VK_RBUTTON},
    };
    for (const auto& entry : kNames) {
        if (s == entry.name) {
            return entry.vk;
        }
    }

    return 0;
}

// "" / "default" -> untouched, "none" -> DWMWA_COLOR_NONE, "#RRGGBB" -> color.
COLORREF ParseBorderColor(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s.empty() || s == L"DEFAULT") {
        return kColorUntouched;
    }
    if (s == L"NONE") {
        return DWMWA_COLOR_NONE;
    }
    if (s == L"ACCENT") {
        return kColorAccent;
    }
    if (s[0] == L'#') {
        s.erase(0, 1);
    }
    if (s.size() == 3) {
        s = {s[0], s[0], s[1], s[1], s[2], s[2]};
    }
    if (s.size() != 6 || !std::all_of(s.begin(), s.end(), [](wchar_t c) {
            return std::iswxdigit(c) != 0;
        })) {
        return kColorUntouched;
    }
    unsigned long v = wcstoul(s.c_str(), nullptr, 16);
    return RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

MenuBarMode ParseMenuBarMode(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"KEEPMENU") {
        return MenuBarMode::KeepMenu;
    }
    if (s == L"SKIP") {
        return MenuBarMode::Skip;
    }
    return MenuBarMode::Hide;
}

// Anything unrecognized fades both drags, so a setting Windhawk has never
// written out - an empty string - means what the settings say it does.
DragTranslucency ParseDragTranslucency(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"OPAQUE" || s == L"OFF" || s == L"NONE") {
        return DragTranslucency::Off;
    }
    if (s == L"MOVE" || s == L"MOVEONLY") {
        return DragTranslucency::MoveOnly;
    }
    return DragTranslucency::Both;
}

// Anything unrecognized is the default, the center or the hold.
WheelAnchor ParseWheelAnchor(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"CURSOR") {
        return WheelAnchor::Cursor;
    }
    if (s == L"CENTERALWAYS") {
        return WheelAnchor::Center;
    }
    return WheelAnchor::CenterOrHold;
}

ModifierClick ParseModifierClick(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"APP") {
        return ModifierClick::App;
    }
    if (s == L"WINDOW") {
        return ModifierClick::Window;
    }
    return ModifierClick::Auto;
}

SnapMode ParseSnapMode(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"OFF" || s == L"NONE") {
        return SnapMode::Off;
    }
    if (s == L"MONITOR" || s == L"SCREEN") {
        return SnapMode::Monitor;
    }
    if (s == L"WINDOWS") {
        return SnapMode::Windows;
    }
    return SnapMode::Both;
}

// "suppress" turns the extra key around: magnetic unless it is held.
bool ParseSnapModifierHold(PCWSTR raw) {
    return NormalizeSettingString(raw) != L"SUPPRESS";
}

UINT ParseModifierVk(PCWSTR raw, UINT whenEmpty) {
    std::wstring s = NormalizeSettingString(raw);
    if (s.empty()) {
        return whenEmpty;
    }
    if (s == L"SHIFT") {
        return VK_SHIFT;
    }
    if (s == L"CTRL" || s == L"CONTROL") {
        return VK_CONTROL;
    }
    if (s == L"ALT") {
        return VK_MENU;
    }
    return 0;  // "off", and anything else nobody can hold down
}

// A setting Windhawk has never written out reads as zero, which is why zero
// means "the documented default" rather than a value of its own.
int ClampedSetting(int value, int fallback, int low, int high) {
    return value <= 0 ? fallback : std::clamp(value, low, high);
}

int ParseCorners(PCWSTR raw) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"ROUND") {
        return DWMWCP_ROUND;
    }
    if (s == L"ROUNDSMALL") {
        return DWMWCP_ROUNDSMALL;
    }
    if (s == L"NONE") {
        return DWMWCP_DONOTROUND;
    }
    return DWMWCP_DEFAULT;
}

// Splits "Ctrl+Alt+H" into the key and its modifiers. An empty setting means
// "use the default", so the hotkey works even before Windhawk has written the
// settings out; "none" is how you turn it off.
Hotkey ParseHotkey(PCWSTR raw, PCWSTR whenEmpty) {
    std::wstring spec = NormalizeSettingString(raw);
    if (spec.empty()) {
        spec = NormalizeSettingString(whenEmpty);
    }
    if (spec == L"NONE" || spec == L"OFF" || spec == L"-") {
        return {};
    }

    Hotkey hotkey{};
    size_t pos = 0;
    while (pos <= spec.size()) {
        size_t plus = spec.find(L'+', pos);
        std::wstring token =
            spec.substr(pos, plus == std::wstring::npos ? plus : plus - pos);
        pos = plus == std::wstring::npos ? spec.size() + 1 : plus + 1;

        token = NormalizeSettingString(token.c_str());
        if (token.empty()) {
            continue;  // a stray or trailing "+"
        }
        if (token == L"CTRL" || token == L"CONTROL") {
            hotkey.ctrl = true;
        } else if (token == L"ALT") {
            hotkey.alt = true;
        } else if (token == L"SHIFT") {
            hotkey.shift = true;
        } else if (token == L"WIN" || token == L"SUPER" || token == L"META") {
            hotkey.win = true;
        } else {
            hotkey.vk = ParseKeyName(token.c_str());
        }
    }
    return hotkey;
}

static int ReadCaptionPanelRevealWidth() {
    constexpr PCWSTR key = L"titleBar.captionPanelOptions.revealWidth";
    const int pixels = Wh_GetIntSetting(key);
    if (pixels != 0) {
        return std::max(0, pixels);
    }

    // Windhawk preserves saved setting types when updating a mod.
    WindhawkUtils::StringSetting previous(Wh_GetStringSetting(key));
    const auto width = NormalizeSettingString(previous);
    wchar_t* end = nullptr;
    const long distance = wcstol(width.c_str(), &end, 10);
    return *end || distance < 0 ? 0 : distance;
}

void LoadSettings() {
    WindhawkUtils::StringSetting hotkey(Wh_GetStringSetting(L"titleBar.hotkey"));
    g_settings.hotkey = ParseHotkey(hotkey, kDefaultHotkey);

    bool useShortcutList = Wh_GetIntSetting(L"gestures.useShortcutList") != 0;
    std::vector<WindowShortcut> shortcuts;
    if (useShortcutList) {
        for (int i = 0;; i++) {
            WindhawkUtils::StringSetting shortcut(
                Wh_GetStringSetting(L"gestures.shortcuts[%d].shortcut", i));
            WindhawkUtils::StringSetting action(
                Wh_GetStringSetting(L"gestures.shortcuts[%d].action", i));
            // Even a blank row has an action value from the dropdown.
            if (!*shortcut.get() && !*action.get()) {
                break;
            }
            WindowShortcut entry{
                ParseHotkey(shortcut, L""),
                ParseWindowAction(action, WindowAction::None),
            };
            if (entry.hotkey.vk && entry.action != WindowAction::None) {
                shortcuts.push_back(entry);
            }
        }
    } else {
        WindhawkUtils::StringSetting shortcut(
            Wh_GetStringSetting(L"gestures.shortcut"));
        WindhawkUtils::StringSetting action(
            Wh_GetStringSetting(L"gestures.shortcutAction"));
        WindowShortcut entry{
            ParseHotkey(shortcut, kDefaultWindowShortcut),
            ParseWindowAction(action, WindowAction::Close),
        };
        if (entry.hotkey.vk && entry.action != WindowAction::None) {
            shortcuts.push_back(entry);
        }
    }
    size_t shortcutCount = shortcuts.size();
    {
        std::lock_guard lock(g_settings.windowShortcutsMutex);
        g_settings.windowShortcuts = std::move(shortcuts);
    }

    WindhawkUtils::StringSetting modifier(Wh_GetStringSetting(L"drag.modifier"));
    g_settings.dragModifier = NormalizeSettingString(modifier) == L"ALT"
                                  ? DragModifier::Alt
                                  : DragModifier::Win;
    WindhawkUtils::StringSetting click(Wh_GetStringSetting(L"drag.click"));
    g_settings.modifierClick = ParseModifierClick(click);
    g_settings.leftResize = Wh_GetIntSetting(L"drag.leftResize") != 0;

    g_settings.topEdgeResize = Wh_GetIntSetting(L"titleBar.topEdgeResize") != 0;
    g_settings.topEdgeDrag = Wh_GetIntSetting(L"titleBar.topEdgeDrag") != 0;
    const int topEdgeHeight =
        Wh_GetIntSetting(L"titleBar.topEdgeDragOptions.height");
    // The old height is a fallback for this field alone. An integer zero from
    // the settings API can also be the saved value of an independent option.
    g_settings.topEdgeDragHeight = ClampedSetting(
        topEdgeHeight ? topEdgeHeight : Wh_GetIntSetting(L"titleBar.topEdgeDragHeight"),
        kDefaultTopEdgeDragHeight, 1, 64);
    g_settings.topEdgeDragCursor =
        Wh_GetIntSetting(L"titleBar.topEdgeDragOptions.cursor") != 0;
    g_settings.topEdgeDragSystemMenu =
        Wh_GetIntSetting(L"titleBar.topEdgeDragOptions.systemMenu") != 0;
    g_settings.topEdgeDragDoubleClick =
        Wh_GetIntSetting(L"titleBar.topEdgeDragOptions.doubleClick") != 0;
    g_settings.topEdgeDragEffects =
        Wh_GetIntSetting(L"titleBar.topEdgeDragOptions.translucency") != 0;
    g_settings.captionPanelRevealHeight = std::max(
        0, Wh_GetIntSetting(L"titleBar.captionPanelOptions.revealHeight"));
    g_settings.captionPanelRevealWidth = ReadCaptionPanelRevealWidth();
    g_settings.captionPanelFadeIn = std::clamp(
        Wh_GetIntSetting(L"titleBar.captionPanelOptions.fadeIn"), 0, 2000);
    g_settings.captionPanelFadeOut = std::clamp(
        Wh_GetIntSetting(L"titleBar.captionPanelOptions.fadeOut"), 0, 2000);
    g_settings.captionPanelEnabled = Wh_GetIntSetting(L"titleBar.captionPanel") != 0;

    WindhawkUtils::StringSetting doubleClick(
        Wh_GetStringSetting(L"gestures.doubleClickAction"));
    g_settings.doubleClickAction =
        ParseWindowAction(doubleClick, WindowAction::ToggleMaximize);
    // Zero is a value of its own here - "whatever the mouse settings say" -
    // so it survives the clamp.
    g_settings.doubleClickTime =
        ClampedSetting(Wh_GetIntSetting(L"gestures.doubleClickTime"), 0, 100, 2000);

    WindhawkUtils::StringSetting translucency(
        Wh_GetStringSetting(L"drag.translucency"));
    g_settings.dragTranslucency = ParseDragTranslucency(translucency);
    g_settings.dragOpacity = ClampedSetting(Wh_GetIntSetting(L"drag.opacity"),
                                            kDefaultDragOpacity, 10, 100);
    g_settings.dragFadeIn = ClampedSetting(Wh_GetIntSetting(L"drag.fadeIn"),
                                           kDefaultDragFadeIn, 1, 2000);
    g_settings.dragFadeOut = ClampedSetting(Wh_GetIntSetting(L"drag.fadeOut"),
                                            kDefaultDragFadeOut, 1, 2000);
    g_settings.titleBarDragEffects = Wh_GetIntSetting(L"drag.fadeTitleBar") != 0;
    g_settings.wheelScale = Wh_GetIntSetting(L"drag.wheel") != 0;
    g_settings.wheelStep = ClampedSetting(Wh_GetIntSetting(L"drag.wheelStep"),
                                          kDefaultWheelStep, 1, 100);
    WindhawkUtils::StringSetting wheelAnchor(
        Wh_GetStringSetting(L"drag.wheelAround"));
    g_settings.wheelAnchor = ParseWheelAnchor(wheelAnchor);

    WindhawkUtils::StringSetting menuBar(Wh_GetStringSetting(L"titleBar.menuBar"));
    g_settings.menuBarMode = ParseMenuBarMode(menuBar);
    // Both lists describe the current process; exclusions always win.
    g_settings.hideByDefault = !ProgramInListSetting(L"titleBar.exclude") &&
        (Wh_GetIntSetting(L"titleBar.hideByDefault") != 0 ||
         ProgramInListSetting(L"titleBar.include"));

    WindhawkUtils::StringSetting active(Wh_GetStringSetting(L"border.active"));
    WindhawkUtils::StringSetting inactive(
        Wh_GetStringSetting(L"border.inactive"));
    g_settings.borderActive = ParseBorderColor(active);
    g_settings.borderInactive = ParseBorderColor(inactive);

    g_settings.borderFramelessOnly =
        Wh_GetIntSetting(L"border.framelessOnly") != 0;
    // Zero is a value of its own here - no fade - so it is not the fallback
    // other settings make of it.
    g_settings.borderFadeDuration =
        std::clamp(Wh_GetIntSetting(L"border.fadeDuration"), 0, 2000);

    g_settings.desktopWinTab = Wh_GetIntSetting(L"desktops.winTab") != 0;
    g_settings.desktopToEmpty = Wh_GetIntSetting(L"desktops.toEmpty") != 0;

    WindhawkUtils::StringSetting corners(Wh_GetStringSetting(L"titleBar.corners"));
    g_settings.corners = ParseCorners(corners);

    WindhawkUtils::StringSetting snap(Wh_GetStringSetting(L"snap.mode"));
    g_settings.snap = ParseSnapMode(snap);
    g_settings.snapDistance = ClampedSetting(Wh_GetIntSetting(L"snap.distance"),
                                             kDefaultSnapDistance, 1, 64);
    // Zero is a gap of its own here, so it survives the clamp.
    g_settings.snapWindowGap =
        ClampedSetting(Wh_GetIntSetting(L"snap.windowGap"), 0, 0, 64);
    g_settings.snapMonitorGap =
        ClampedSetting(Wh_GetIntSetting(L"snap.monitorGap"), 0, 0, 64);
    WindhawkUtils::StringSetting keepAspect(
        Wh_GetStringSetting(L"drag.keepAspect"));
    g_settings.keepAspectVk = ParseModifierVk(keepAspect, VK_SHIFT);
    WindhawkUtils::StringSetting snapModifier(
        Wh_GetStringSetting(L"snap.modifier"));
    g_settings.snapModifierVk = ParseModifierVk(snapModifier, VK_CONTROL);
    WindhawkUtils::StringSetting snapModifierWhen(
        Wh_GetStringSetting(L"snap.modifierWhen"));
    g_settings.snapModifierHold = ParseSnapModifierHold(snapModifierWhen);

    Hotkey key = g_settings.hotkey;
    ModLog(L"Settings: hotkey vk=0x%02X ctrl=%d alt=%d shift=%d win=%d, "
           L"dragModifier=%s, modifierClick=%d, topEdgeResize=%d, menuBar=%d, hideByDefault=%d, "
           L"dragTranslucency=%d, dragOpacity=%d",
           key.vk, (int)key.ctrl, (int)key.alt, (int)key.shift, (int)key.win,
           g_settings.dragModifier == DragModifier::Alt ? L"alt" : L"win",
           (int)g_settings.modifierClick.load(),
           (int)g_settings.topEdgeResize, (int)g_settings.menuBarMode.load(),
           (int)g_settings.hideByDefault,
           (int)g_settings.dragTranslucency.load(),
           g_settings.dragOpacity.load());
    ModLog(L"Settings: doubleClickAction=%d, doubleClickTime=%d (%d ms), "
           L"useShortcutList=%d, windowShortcuts=%zu",
           (int)g_settings.doubleClickAction.load(),
           g_settings.doubleClickTime.load(), DoubleClickTimeMs(),
           (int)useShortcutList, shortcutCount);
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/window_info.cpp
////////////////////////////////////////////////////////////////////////////////
// Deciding which windows the mod may touch, and basic window metrics.

bool CanInstallWindowSubclass(HWND hwnd) {
    // InputHost's delivery adapter can require its own WndProc to stay at
    // the head of the chain. It fail-fasts on a mismatch even when messages
    // are passed through unchanged by the comctl32 subclass dispatcher.
    return !GetPropW(hwnd, L"Microsoft.Windows.System.WindowsMessageDeliveryAdapter");
}

bool TryInstallWindowSubclass(HWND hwnd, SUBCLASSPROC proc, UINT_PTR id, DWORD_PTR data) {
    return CanInstallWindowSubclass(hwnd) && SetWindowSubclass(hwnd, proc, id, data);
}

bool IsExcludedClass(HWND hwnd) {
    WCHAR cls[64];
    if (!GetClassNameW(hwnd, cls, ARRAYSIZE(cls))) {
        return false;
    }

    static constexpr PCWSTR kExcluded[] = {
        L"Progman",                      // desktop
        L"WorkerW",                      // desktop (wallpaper host)
        L"Shell_TrayWnd",                // taskbar
        L"Shell_SecondaryTrayWnd",       // taskbar on other monitors
        L"#32768",                       // popup menus
        L"tooltips_class32",             // tooltips
        L"Windows.UI.Core.CoreWindow",   // Start menu, search, etc.
        L"Xaml_WindowedPopupClass",      // XAML popups
        L"SysShadow",                    // menu shadows
    };
    for (PCWSTR excluded : kExcluded) {
        if (_wcsicmp(cls, excluded) == 0) {
            return true;
        }
    }
    return false;
}

bool HasFrameStyles(LONG_PTR style) {
    return (style & WS_CAPTION) == WS_CAPTION || (style & WS_THICKFRAME);
}

// Top-level windows with a real frame: those may be moved/resized with the
// modifier key and may have their title bar hidden.
bool IsFrameWindow(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) {
        return false;
    }
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (style & WS_CHILD) {
        return false;
    }
    // KeepMenu removes part of WS_CAPTION even from a fixed-size window.
    // The property lets the input hook in another process recognize it too.
    return (HasFrameStyles(style) || GetPropW(hwnd, kManagedFrameProperty) ||
            IsFrameless(hwnd)) && !IsExcludedClass(hwnd);
}

// Stricter rule for "hide by default": only ordinary windows with a real
// title bar, no tool windows and no non-activatable helper windows.
bool IsAutoHideCandidate(HWND hwnd) {
    if (!IsFrameWindow(hwnd) || !CanInstallWindowSubclass(hwnd)) {
        return false;
    }
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if ((style & WS_CAPTION) != WS_CAPTION) {
        return false;
    }
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (exStyle & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) {
        return false;
    }
    return true;
}
UINT WindowDpi(HWND hwnd) {
    UINT dpi = GetDpiForWindow(hwnd);
    return dpi ? dpi : 96;
}

// Thickness of the (invisible) resize frame around a window.
int ResizeHandleHeightForDpi(UINT dpi) {
    return GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) +
           GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}

int ResizeHandleHeight(HWND hwnd) {
    return ResizeHandleHeightForDpi(WindowDpi(hwnd));
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/frame_geometry.cpp
////////////////////////////////////////////////////////////////////////////////
// Non-client layout of a window whose title bar is hidden: where the
// client area starts and which edges still resize.

static thread_local bool g_probingAppCaption;

bool IsProbingAppCaption() {
    return g_probingAppCaption;
}

static bool IsAppCaptionButtonHit(LRESULT hit) {
    return hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE || hit == HTHELP;
}

RECT CaptionFrameOf(HWND hwnd) {
    RECT frame = VisibleFrameOf(hwnd);
    if (IsZoomed(hwnd)) {
        MONITORINFO monitor{sizeof(monitor)};
        if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor)) {
            IntersectRect(&frame, &frame, &monitor.rcWork);
        }
    }
    return frame;
}

static bool IsAppCaptionPartAt(HWND owner, POINT screen, ULONGLONG id, AppCaptionPart part) {
    const DWORD thread = GetCurrentThreadId();
    for (HWND window = owner; window &&
         GetWindowThreadProcessId(window, nullptr) == thread;) {
        POINT hitPoint = screen;
        if (!AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(owner),
                                          GetWindowDpiAwarenessContext(window)) &&
            (!LogicalToPhysicalPointForPerMonitorDPI(owner, &hitPoint) ||
             !PhysicalToLogicalPointForPerMonitorDPI(window, &hitPoint))) {
            break;
        }
        const LRESULT hit = SendMessageW(window, WM_NCHITTEST, 0,
                                         MAKELPARAM(hitPoint.x, hitPoint.y));
        if (FramelessWindowId(owner) != id) {
            return false;
        }
        if (part == AppCaptionPart::Buttons ? IsAppCaptionButtonHit(hit) : hit == HTCAPTION) {
            return true;
        }
        // The hit test may have destroyed or reparented the child.
        if (window != owner && GetAncestor(window, GA_ROOT) != owner) {
            break;
        }
        POINT client = screen;
        MapWindowPoints(nullptr, window, &client, 1);
        const HWND child = ChildWindowFromPointEx(window, client,
                                                 CWP_SKIPDISABLED | CWP_SKIPINVISIBLE);
        if (child == window) {
            break;
        }
        window = child;
    }
    return false;
}

bool ProbeAppCaption(HWND owner, AppCaptionPart part) {
    const ULONGLONG id = FramelessWindowId(owner);
    if (!id || g_probingAppCaption ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        return false;
    }
    const RECT frame = CaptionFrameOf(owner);
    if (IsRectEmpty(&frame)) {
        return false;
    }
    const UINT dpi = WindowDpi(owner);
    const bool buttons = part == AppCaptionPart::Buttons;
    const LONG width = frame.right - frame.left;
    const LONG step = buttons ? std::min<LONG>(GetSystemMetricsForDpi(SM_CXSIZE, dpi), width / 3)
                              : width / 4;
    const LONG height = std::min<LONG>(GetSystemMetricsForDpi(SM_CYSIZE, dpi),
                                       frame.bottom - frame.top);
    if (step <= 0 || height <= 0) {
        return false;
    }
    // Sample the system title-bar height independently of the reveal strip.
    // Take the app's original hit tests before the mod can add its drag area.
    g_probingAppCaption = true;
    const LONG rows[] = {frame.top + height - 1, frame.top + height / 2,
                         frame.top + height / 4};
    bool found = false;
    for (int i = 0; i < 3 && !found && FramelessWindowId(owner) == id; ++i) {
        const LONG x = buttons ? frame.right - 1 - step / 2 - i * step
                               : frame.left + (i + 1) * step;
        const int rowCount = buttons ? 2 : 3;
        for (int row = 0; row < rowCount && FramelessWindowId(owner) == id; ++row) {
            if ((row == 0 || rows[row] != rows[row - 1]) &&
                IsAppCaptionPartAt(owner, {x, rows[row]}, id, part)) {
                found = true;
                break;
            }
        }
    }
    g_probingAppCaption = false;
    return found;
}

// A maximized window is positioned so that its resize frame lies outside the
// monitor. Without a caption the client area would start in that invisible
// strip, so push it down to where the monitor's work area begins.
int MaximizedTopInset(HWND hwnd, const RECT& proposed) {
    if (!(GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_MAXIMIZE)) {
        return 0;
    }

    int handle = ResizeHandleHeight(hwnd);
    HMONITOR monitor = MonitorFromRect(&proposed, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if (!monitor || !GetMonitorInfoW(monitor, &info)) {
        return handle;
    }
    return (int)std::clamp<LONG>(info.rcWork.top - proposed.top, 0, handle);
}

struct TopEdgeBands {
    int resize;
    int drag;
};

static TopEdgeBands GetTopEdgeBands(HWND hwnd, bool canResize) {
    const int handle = ResizeHandleHeight(hwnd);
    const bool drag = g_settings.topEdgeDrag;
    return {
        g_settings.topEdgeResize && canResize ? (drag ? (handle + 1) / 2 : handle) : 0,
        drag ? std::max(1, MulDiv(g_settings.topEdgeDragHeight, handle,
                                 ResizeHandleHeightForDpi(USER_DEFAULT_SCREEN_DPI))) : 0,
    };
}

bool IsNativeCaptionHidden(HWND hwnd) {
    // Keep-menu mode removes WS_CAPTION. Otherwise the native title bar is
    // removed by extending the client area to the top of the visible frame.
    if ((GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION) != WS_CAPTION) {
        return true;
    }
    RECT frame{};
    POINT clientTop{};
    return GetWindowRect(hwnd, &frame) && ClientToScreen(hwnd, &clientTop) &&
           clientTop.y <= frame.top + MaximizedTopInset(hwnd, frame);
}

LRESULT OnNcCalcSize(HWND hwnd, WPARAM wParam, LPARAM lParam) {
    RECT* rc = wParam ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam)->rgrc[0]
                      : reinterpret_cast<RECT*>(lParam);
    const RECT proposed = *rc;
    const ULONGLONG id = FramelessWindowId(hwnd);

    // Let the app / DefWindowProc lay out the frame as usual, then take the
    // whole top part away. A remaining non-client strip lets DWM paint
    // parts of the old caption when the pointer hovers there.
    LRESULT result = DefSubclassProc(hwnd, WM_NCCALCSIZE, wParam, lParam);
    if (!id || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return result;
    }

    const LONG top = proposed.top + MaximizedTopInset(hwnd, proposed);
    if (top < rc->top && top < rc->bottom) {
        rc->top = top;
        if (wParam && (result & WVR_VALIDRECTS)) {
            return WVR_REDRAW;
        }
    }

    return result;
}

// Keep the native side edges and use the remaining width for the caption.
// If both options are on, the caption starts just below the resized strip.
LRESULT AdjustHitTest(HWND hwnd, LRESULT hit, LPARAM lParam, bool keepMenu) {
    const bool drag = g_settings.topEdgeDrag;
    const bool resize = g_settings.topEdgeResize;
    if (!drag && (!resize || keepMenu)) {
        return hit;
    }
    const bool nativeTop =
        hit == HTTOP || hit == HTTOPLEFT || hit == HTTOPRIGHT;
    if (hit != HTCLIENT && hit != HTLEFT && hit != HTRIGHT &&
        !(drag && (nativeTop || hit == HTBORDER))) {
        return hit;
    }

    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const bool maximized = (style & WS_MAXIMIZE) != 0;
    const bool canResize = !maximized && (style & WS_THICKFRAME);
    if (!drag && !canResize) {
        return hit;
    }

    const POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    RECT rc{};
    if (!GetWindowRect(hwnd, &rc) || !PtInRect(&rc, pt)) {
        return hit;
    }

    const int offset = pt.y - rc.top - (maximized ? MaximizedTopInset(hwnd, rc) : 0);
    if (offset < 0) {
        return hit;
    }

    const int handle = ResizeHandleHeight(hwnd);
    const auto bands = GetTopEdgeBands(hwnd, canResize);
    const int resizeHeight = bands.resize;
    if (offset < resizeHeight) {
        if (hit == HTLEFT || hit == HTTOPLEFT || pt.x < rc.left + 2 * handle) {
            return HTTOPLEFT;
        }
        if (hit == HTRIGHT || hit == HTTOPRIGHT || pt.x >= rc.right - 2 * handle) {
            return HTTOPRIGHT;
        }
        return HTTOP;
    }
    if (!drag || hit == HTLEFT || hit == HTRIGHT) {
        return hit;
    }

    const int dragHeight = bands.drag;
    if (canResize && nativeTop) {
        if (pt.x < rc.left + handle) {
            return HTLEFT;
        }
        if (pt.x >= rc.right - handle) {
            return HTRIGHT;
        }
        if (offset >= resizeHeight + dragHeight) {
            return HTBORDER;
        }
    }
    return offset < resizeHeight + dragHeight ? HTCAPTION : hit;
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/caption_panel.cpp
////////////////////////////////////////////////////////////////////////////////
// Owned, non-activating caption buttons for a frameless window.

static constexpr WCHAR kCaptionPanelClass[] = L"HyprlandWindowsCaptionPanel_" WH_MOD_ID;
// Missing from the MinGW headers bundled with Windhawk.
static constexpr DWORD kNoRedirectionBitmap = 0x00200000L;
static constexpr UINT_PTR kCaptionPanelTimer = 1;
static constexpr UINT kCaptionPanelInterval = 16;
static constexpr WindowAction kCaptionPanelActions[] = {
    WindowAction::Minimize, WindowAction::ToggleMaximize, WindowAction::Close,
};
static constexpr unsigned kAllCaptionPanelButtons = (1u << ARRAYSIZE(kCaptionPanelActions)) - 1;

struct CaptionPanelLayout {
    RECT bounds{};
    RECT reveal{};
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
    int buttonWidth = 0;
    unsigned buttons = 0;
};

struct CaptionPanelSurface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ stockBitmap = nullptr;
    DWORD* pixels = nullptr;
    SIZE size{};

    ~CaptionPanelSurface() {
        if (bitmap) {
            SelectObject(dc, stockBitmap);
            DeleteObject(bitmap);
        }
        if (dc) {
            DeleteDC(dc);
        }
    }

    bool Resize(SIZE requested) {
        if (size.cx == requested.cx && size.cy == requested.cy && bitmap) {
            return true;
        }
        if (!dc) {
            dc = CreateCompatibleDC(nullptr);
        }
        if (!dc) {
            return false;
        }
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = requested.cx;
        info.bmiHeader.biHeight = -requested.cy;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP next = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!next) {
            return false;
        }
        HGDIOBJ previous = SelectObject(dc, next);
        if (!previous || previous == HGDI_ERROR) {
            DeleteObject(next);
            return false;
        }
        if (bitmap) {
            DeleteObject(bitmap);
        } else {
            stockBitmap = previous;
        }
        bitmap = next;
        pixels = static_cast<DWORD*>(bits);
        size = requested;
        return true;
    }
};

struct CaptionPanelFade {
    BYTE from = 0;
    BYTE target = 0;
    DWORD start = 0;
    int duration = 0;

    BYTE AlphaAt(DWORD now) const {
        const DWORD elapsed = now - start;
        if (elapsed >= static_cast<DWORD>(duration)) {
            return target;
        }
        return static_cast<BYTE>(std::lround(
            from + (target - from) * AnimationProgress(elapsed, duration)));
    }

    void SetTarget(BYTE alpha, DWORD now, int time) {
        if (alpha != target) {
            *this = {AlphaAt(now), alpha, now, time};
        }
    }
};

struct CaptionPanel : std::enable_shared_from_this<CaptionPanel> {
    CaptionPanel(HWND owner, HWND window, HWND visual, ULONGLONG ownerId,
                 CaptionPanelLayout layout)
        : owner(owner), window(window), visual(visual), ownerId(ownerId), layout(layout) {}

    HWND owner = nullptr;
    HWND window = nullptr;
    HWND visual = nullptr;
    ULONGLONG ownerId = 0;
    CaptionPanelLayout layout;
    CaptionPanelFade fade;
    BYTE alpha = 0;
    int hot = -1;
    WindowAction pressed = WindowAction::None;
    bool captured = false;
    bool zoomed = false;
    bool dirty = true;
    bool updating = false;
    CaptionPanelSurface surface;
};

static thread_local CaptionPanel* g_captionPanel;
static thread_local bool g_creatingCaptionPanel;
static thread_local bool g_destroyingCaptionPanel;
static std::mutex g_captionPanelClassMutex;
static HINSTANCE g_captionPanelModule;

static int CaptionRevealDistance(int configured, int fallback, int available, UINT dpi) {
    if (configured == 0) {
        return fallback;
    }
    const int scaled = MulDiv(configured, dpi, USER_DEFAULT_SCREEN_DPI);
    return scaled < 0 ? available : std::clamp(scaled, 1, available);
}

static CaptionPanelLayout MakeCaptionPanelLayout(RECT frame, UINT dpi,
                                                 unsigned buttons = kAllCaptionPanelButtons) {
    const int count = std::bitset<ARRAYSIZE(kCaptionPanelActions)>(buttons).count();
    if (!count || IsRectEmpty(&frame)) {
        return {};
    }
    const int width = std::min<int>(GetSystemMetricsForDpi(SM_CXSIZE, dpi),
                                    (frame.right - frame.left) / count);
    const int height = std::min<int>(
        GetSystemMetricsForDpi(SM_CYSIZE, dpi), frame.bottom - frame.top);
    if (width <= 0 || height <= 0) {
        return {};
    }
    const int revealWidth = CaptionRevealDistance(g_settings.captionPanelRevealWidth,
        count * width, frame.right - frame.left, dpi);
    const int revealHeight = CaptionRevealDistance(g_settings.captionPanelRevealHeight,
        height, frame.bottom - frame.top, dpi);
    return {{frame.right - count * width, frame.top, frame.right, frame.top + height},
            {frame.right - revealWidth, frame.top, frame.right, frame.top + revealHeight},
            dpi, width, buttons};
}

static CaptionPanelLayout GetCaptionPanelLayout(HWND owner) {
    const RECT frame = CaptionFrameOf(owner);
    unsigned buttons = 0;
    for (size_t i = 0; i < ARRAYSIZE(kCaptionPanelActions); ++i) {
        if (CanTakeAction(owner, kCaptionPanelActions[i])) {
            buttons |= 1u << i;
        }
    }
    return MakeCaptionPanelLayout(frame, WindowDpi(owner), buttons);
}

static bool CaptionPanelEligible(HWND owner) {
    return !g_uninitializing && g_settings.captionPanelEnabled && owner &&
           IsWindowVisible(owner) && IsWindowEnabled(owner) &&
           !IsIconic(owner) && IsFrameless(owner) && IsNativeCaptionHidden(owner);
}

static bool CaptionPanelOwnsPoint(HWND owner, HWND panel, POINT point) {
    HWND hit = WindowFromPoint(point);
    return hit && (hit == panel || GetAncestor(hit, GA_ROOT) == owner);
}

static int CaptionPanelButtonAt(const CaptionPanelLayout& layout, POINT point) {
    return PtInRect(&layout.bounds, point) && layout.buttonWidth > 0
               ? (point.x - layout.bounds.left) / layout.buttonWidth
               : -1;
}

static WindowAction CaptionPanelActionAt(const CaptionPanelLayout& layout, int slot) {
    if (slot < 0) {
        return WindowAction::None;
    }
    for (size_t i = 0; i < ARRAYSIZE(kCaptionPanelActions); ++i) {
        if ((layout.buttons & (1u << i)) && slot-- == 0) {
            return kCaptionPanelActions[i];
        }
    }
    return WindowAction::None;
}

static HFONT CaptionPanelFont(HDC dc, int height) {
    for (PCWSTR family : {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"}) {
        HFONT font = CreateFontW(-height,
            0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH, family);
        if (!font) {
            continue;
        }
        const auto previous = SelectObject(dc, font);
        WCHAR actual[LF_FACESIZE]{};
        GetTextFaceW(dc, ARRAYSIZE(actual), actual);
        SelectObject(dc, previous);
        if (_wcsicmp(actual, family) == 0) {
            return font;
        }
        DeleteObject(font);
    }
    return nullptr;
}

struct CaptionPanelInk {
    COLORREF color;
    BYTE opacity;
};

struct CaptionPanelPalette {
    CaptionPanelInk normal;
    CaptionPanelInk hover;
};

// WinUI Common_themeresources_any.xaml: TextFillColorTertiary and Primary.
static constexpr CaptionPanelPalette kCaptionPanelLight = {
    {RGB(0, 0, 0), 0x72}, {RGB(0, 0, 0), 0xE4},
};
static constexpr CaptionPanelPalette kCaptionPanelDark = {
    {RGB(255, 255, 255), 0x87}, {RGB(255, 255, 255), 0xFF},
};

static CaptionPanelPalette GetCaptionPanelPalette(HWND owner) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON)) {
        return {{GetSysColor(COLOR_WINDOWTEXT), 255}, {GetSysColor(COLOR_HOTLIGHT), 255}};
    }
    BOOL supportsDark = FALSE;
    DwmGetWindowAttribute(owner, DWMWA_USE_IMMERSIVE_DARK_MODE,
                          &supportsDark, sizeof(supportsDark));
    DWORD light = 1;
    DWORD size = sizeof(light);
    const bool dark = supportsDark && RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS &&
        !light;
    return dark ? kCaptionPanelDark : kCaptionPanelLight;
}

static bool PaintCaptionPanel(CaptionPanel& panel, const CaptionPanelPalette& palette) {
    auto& surface = panel.surface;
    HDC dc = surface.dc;
    HFONT font = CaptionPanelFont(dc, MulDiv(10, panel.layout.dpi, USER_DEFAULT_SCREEN_DPI));
    if (!font) {
        return false;
    }
    const auto previous = SelectObject(dc, font);
    const RECT client{0, 0, surface.size.cx, surface.size.cy};
    FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    const bool zoomed = IsZoomed(panel.owner);
    const WCHAR glyphs[] = {L'\uE921', zoomed ? L'\uE923' : L'\uE922', L'\uE8BB'};
    CaptionPanelInk colors[ARRAYSIZE(glyphs)]{};
    int slot = 0;
    for (size_t i = 0; i < ARRAYSIZE(glyphs); ++i) {
        if (!(panel.layout.buttons & (1u << i))) {
            continue;
        }
        RECT tile{slot * panel.layout.buttonWidth, 0,
                  (slot + 1) * panel.layout.buttonWidth, client.bottom};
        colors[slot] = panel.hot == slot ? palette.hover : palette.normal;
        DrawTextW(dc, glyphs + i, 1, &tile,
                  DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        ++slot;
    }
    SelectObject(dc, previous);
    DeleteObject(font);
    GdiFlush();

    // GDI draws the system font into a grayscale mask. Use it for coverage
    // and write premultiplied colors so the areas around the glyphs stay clear.
    for (LONG y = 0; y < surface.size.cy; ++y) {
        for (LONG x = 0; x < surface.size.cx; ++x) {
            DWORD& pixel = surface.pixels[y * surface.size.cx + x];
            const auto [ink, opacity] = colors[x / panel.layout.buttonWidth];
            const DWORD coverage = ((pixel & 0xFF) * opacity + 127) / 255;
            pixel = (coverage << 24) |
                    ((GetRValue(ink) * coverage / 255) << 16) |
                    ((GetGValue(ink) * coverage / 255) << 8) |
                    (GetBValue(ink) * coverage / 255);
        }
    }
    return true;
}

static bool IsLiveCaptionPanel(const CaptionPanel& panel) {
    return g_captionPanel == &panel && !g_uninitializing &&
           FramelessWindowId(panel.owner) == panel.ownerId;
}

struct CaptionPanelOperation {
    explicit CaptionPanelOperation(bool& active) : active(active), previous(active) {
        active = true;
    }
    ~CaptionPanelOperation() { active = previous; }
    bool& active;
    bool previous;
};

static void CancelCaptionPanelPress(CaptionPanel& panel) {
    panel.pressed = WindowAction::None;
    if (std::exchange(panel.captured, false) && GetCapture() == panel.window) {
        ReleaseCapture();
    }
}

void CancelCaptionPanelPressFromOtherWindow() {
    if (g_captionPanel && g_captionPanel->pressed != WindowAction::None) {
        const auto panel = g_captionPanel->shared_from_this();
        CancelCaptionPanelPress(*panel);
    }
}

static bool PlaceCaptionPanel(const CaptionPanel& panel) {
    // Keep the glyphs and click area beside their owner in the z-order so
    // an overlapping window also covers the corresponding part of the panel.
    HWND above = GetWindow(panel.owner, GW_HWNDPREV);
    if (above == panel.window && GetWindow(panel.window, GW_HWNDPREV) == panel.visual &&
        IsWindowVisible(panel.window) && IsWindowVisible(panel.visual)) {
        return true;
    }
    while (above == panel.window || above == panel.visual) {
        above = GetWindow(above, GW_HWNDPREV);
    }
    const bool topmost = GetWindowLongPtrW(panel.owner, GWL_EXSTYLE) & WS_EX_TOPMOST;
    if (!above || (!topmost && (GetWindowLongPtrW(above, GWL_EXSTYLE) & WS_EX_TOPMOST))) {
        above = topmost ? HWND_TOPMOST : HWND_TOP;
    }

    constexpr UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE |
                           SWP_NOOWNERZORDER | SWP_SHOWWINDOW;
    return SetWindowPos(panel.window, above, 0, 0, 0, 0, flags) &&
           IsLiveCaptionPanel(panel) &&
           SetWindowPos(panel.visual, above, 0, 0, 0, 0, flags) &&
           IsLiveCaptionPanel(panel);
}

static void UpdateCaptionPanel(CaptionPanel& panel, POINT point, DWORD now) {
    const auto lifetime = panel.shared_from_this();
    if (panel.updating || !IsLiveCaptionPanel(panel)) {
        return;
    }
    const CaptionPanelOperation updating(panel.updating);
    if (!CaptionPanelEligible(panel.owner)) {
        DestroyWindow(panel.window);
        return;
    }
    const auto layout = GetCaptionPanelLayout(panel.owner);
    if (IsRectEmpty(&layout.bounds)) {
        DestroyWindow(panel.window);
        return;
    }
    const bool hasAppControls = HasAppCaptionControls(panel.owner, now);
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
    if (hasAppControls) {
        DestroyWindow(panel.window);
        return;
    }
    // The z-order can change after the panel opens. Put it beside its owner
    // before treating a hit on the panel as a hit on that owner.
    if (IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel)) {
        if (IsLiveCaptionPanel(panel)) {
            DestroyWindow(panel.window);
        }
        return;
    }
    const bool over = (PtInRect(&layout.bounds, point) || PtInRect(&layout.reveal, point)) &&
                      CaptionPanelOwnsPoint(panel.owner, panel.window, point);
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
    const BYTE target = over ? 255 : 0;
    panel.fade.SetTarget(target, now, target ? g_settings.captionPanelFadeIn.load()
                                            : g_settings.captionPanelFadeOut.load());
    const BYTE alpha = panel.fade.AlphaAt(now);
    if (alpha == 0 && target == 0) {
        DestroyWindow(panel.window);
        return;
    }
    const bool resized = !EqualRect(&layout.bounds, &panel.layout.bounds) ||
                         layout.dpi != panel.layout.dpi;
    const bool changed = resized || layout.buttons != panel.layout.buttons;
    const int hot = over ? CaptionPanelButtonAt(layout, point) : -1;
    const bool zoomed = IsZoomed(panel.owner);
    if (panel.pressed != WindowAction::None &&
        (changed || zoomed != panel.zoomed ||
         (!panel.captured && CaptionPanelActionAt(layout, hot) != panel.pressed))) {
        CancelCaptionPanelPress(panel);
        if (!IsLiveCaptionPanel(panel)) {
            return;
        }
    }
    panel.layout = layout;
    if (changed || hot != panel.hot || zoomed != panel.zoomed) {
        panel.hot = hot;
        panel.zoomed = zoomed;
        panel.dirty = true;
    }
    if (alpha == 0 || (!panel.dirty && alpha == panel.alpha)) {
        return;
    }
    const RECT& r = layout.bounds;
    SIZE size{r.right - r.left, r.bottom - r.top};
    if (panel.dirty && (!panel.surface.Resize(size) ||
                        !PaintCaptionPanel(panel, GetCaptionPanelPalette(panel.owner)))) {
        DestroyWindow(panel.window);
        return;
    }
    POINT position{r.left, r.top};
    POINT source{};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(panel.visual, nullptr, &position, &size,
                             panel.surface.dc, &source, 0, &blend, ULW_ALPHA) ||
        !IsLiveCaptionPanel(panel) ||
        (resized && !SetWindowPos(panel.window, nullptr, position.x, position.y,
                                 size.cx, size.cy, SWP_NOACTIVATE | SWP_NOZORDER))) {
        if (IsLiveCaptionPanel(panel)) {
            DestroyWindow(panel.window);
        }
        return;
    }
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
    panel.alpha = alpha;
    panel.dirty = false;
    if (!IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel) &&
        IsLiveCaptionPanel(panel)) {
        DestroyWindow(panel.window);
    }
}

static LRESULT CALLBACK CaptionPanelProc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    ModRef ref;
    auto* data = reinterpret_cast<std::shared_ptr<CaptionPanel>*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!data || (g_uninitializing && message != WM_NCDESTROY)) {
        return DefWindowProcW(window, message, wp, lp);
    }
    const auto panel = *data;
    switch (message) {
        case WM_NCHITTEST:
            return HTCLIENT;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            return TRUE;
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEMOVE:
        case WM_TIMER: {
            // Button-up can still be queued when the timer runs. Use the
            // button state attached to mouse input to cancel a stale press.
            if (message == WM_MOUSEMOVE && panel->pressed != WindowAction::None &&
                !(wp & MK_LBUTTON)) {
                CancelCaptionPanelPress(*panel);
                if (!IsLiveCaptionPanel(*panel)) {
                    return 0;
                }
            }
            POINT point{};
            if (GetCursorPos(&point)) {
                UpdateCaptionPanel(*panel, point, GetTickCount());
            } else {
                DestroyWindow(window);
            }
            return 0;
        }
        case WM_CANCELMODE:
        case WM_CAPTURECHANGED:
            CancelCaptionPanelPress(*panel);
            return 0;
        case WM_MOUSELEAVE:
            if (!panel->captured) {
                CancelCaptionPanelPress(*panel);
            }
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP: {
            POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            if (!ClientToScreen(window, &point)) {
                CancelCaptionPanelPress(*panel);
                return 0;
            }
            const auto action = CaptionPanelActionAt(panel->layout,
                CaptionPanelButtonAt(panel->layout, point));
            if (message == WM_LBUTTONDOWN) {
                CancelCaptionPanelPress(*panel);
                if (action == WindowAction::None || !IsLiveCaptionPanel(*panel) ||
                    !CanTakeAction(panel->owner, action)) {
                    return 0;
                }
                // An inactive popup can't capture the outside of its bounds.
                // Keep it non-activating and cancel on leave instead.
                if (GetForegroundWindow() == panel->owner) {
                    SetCapture(window);
                    if (!IsLiveCaptionPanel(*panel)) {
                        if (GetCapture() == window) {
                            ReleaseCapture();
                        }
                        return 0;
                    }
                    panel->captured = GetCapture() == window;
                }
                TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE, window, 0};
                if (panel->captured || TrackMouseEvent(&tracking)) {
                    panel->pressed = action;
                }
            } else {
                const auto pressed = panel->pressed;
                const bool captureIntact = !panel->captured || GetCapture() == window;
                CancelCaptionPanelPress(*panel);
                if (!captureIntact || action == WindowAction::None || pressed != action ||
                    !IsLiveCaptionPanel(*panel) || !CaptionPanelEligible(panel->owner)) {
                    return 0;
                }
                const auto currentLayout = GetCaptionPanelLayout(panel->owner);
                if (!EqualRect(&currentLayout.bounds, &panel->layout.bounds) ||
                    currentLayout.buttons != panel->layout.buttons ||
                    currentLayout.dpi != panel->layout.dpi ||
                    IsZoomed(panel->owner) != panel->zoomed) {
                    UpdateCaptionPanel(*panel, point, GetTickCount());
                    return 0;
                }
                if (!HasAppCaptionControls(panel->owner, GetTickCount(), true) &&
                    IsLiveCaptionPanel(*panel) && PlaceCaptionPanel(*panel) &&
                    CaptionPanelOwnsPoint(panel->owner, window, point) &&
                    IsLiveCaptionPanel(*panel) &&
                    CaptionPanelActionAt(panel->layout, CaptionPanelButtonAt(panel->layout, point)) == action &&
                    CanTakeAction(panel->owner, action)) {
                    RequestWindowAction(panel->owner, action);
                }
            }
            return 0;
        }
        case WM_PAINT:
            ValidateRect(window, nullptr);
            return 0;
        case WM_THEMECHANGED:
        case WM_SETTINGCHANGE:
        case WM_SYSCOLORCHANGE:
            panel->dirty = true;
            break;
        case WM_NCDESTROY: {
            const CaptionPanelOperation destroying(g_destroyingCaptionPanel);
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            if (g_captionPanel == panel.get()) {
                g_captionPanel = nullptr;
            }
            CancelCaptionPanelPress(*panel);
            delete data;
            return DefWindowProcW(window, message, wp, lp);
        }
    }
    return DefWindowProcW(window, message, wp, lp);
}

static HINSTANCE RegisterCaptionPanelClass() {
    std::lock_guard lock(g_captionPanelClassMutex);
    if (g_uninitializing) {
        return nullptr;
    }
    if (!g_captionPanelModule) {
        HMODULE module;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<PCWSTR>(CaptionPanelProc), &module)) {
            return nullptr;
        }
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = CaptionPanelProc;
        windowClass.hInstance = module;
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.lpszClassName = kCaptionPanelClass;
        if (RegisterClassW(&windowClass)) {
            g_captionPanelModule = module;
        }
    }
    return g_captionPanelModule;
}

bool UnregisterCaptionPanelClass() {
    std::lock_guard lock(g_captionPanelClassMutex);
    if (g_captionPanelModule && !UnregisterClassW(kCaptionPanelClass, g_captionPanelModule)) {
        return false;
    }
    g_captionPanelModule = nullptr;
    return true;
}

bool IsCaptionPanelWindow(HWND hwnd) {
    return g_captionPanel && (g_captionPanel->window == hwnd || g_captionPanel->visual == hwnd);
}

void DismissCaptionPanel(HWND owner) {
    if (g_captionPanel && g_captionPanel->owner == owner) {
        DestroyWindow(g_captionPanel->window);
    }
}

struct CaptionPanelDpiContext {
    DPI_AWARENESS_CONTEXT previous = nullptr;

    explicit CaptionPanelDpiContext(HWND owner) {
        const auto context = GetWindowDpiAwarenessContext(owner);
        if (context && !AreDpiAwarenessContextsEqual(context, GetThreadDpiAwarenessContext())) {
            previous = SetThreadDpiAwarenessContext(context);
        }
    }

    ~CaptionPanelDpiContext() {
        if (previous) {
            SetThreadDpiAwarenessContext(previous);
        }
    }
};

void OnCaptionPanelMouseMove(HWND hwnd, POINT point) {
    if (g_uninitializing || g_creatingCaptionPanel || g_destroyingCaptionPanel ||
        IsProbingAppCaption()) {
        return;
    }
    const HWND owner = GetAncestor(hwnd, GA_ROOT);
    const DWORD now = GetTickCount();
    if (g_captionPanel && g_captionPanel->owner != owner) {
        DismissCaptionPanel(g_captionPanel->owner);
    }
    if (owner && GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        // The shared property is visible even from an embedded view in a
        // different process. The owner rechecks eligibility and the cursor.
        if (GetPropW(owner, kManagedFrameProperty)) {
            const auto layout = MakeCaptionPanelLayout(CaptionFrameOf(owner), WindowDpi(owner));
            if (PtInRect(&layout.reveal, point)) {
                PostMessageW(owner, g_msgFrameless, kActionCaptionHover, 0);
            }
        }
        return;
    }
    const CaptionPanelDpiContext dpi(owner);
    if (dpi.previous && !GetCursorPos(&point)) {
        return;
    }
    if (g_captionPanel && g_captionPanel->owner == owner) {
        UpdateCaptionPanel(*g_captionPanel, point, now);
        return;
    }
    if (!CaptionPanelEligible(owner)) {
        return;
    }
    const CaptionPanelOperation creating(g_creatingCaptionPanel);
    const ULONGLONG id = FramelessWindowId(owner);
    const auto layout = GetCaptionPanelLayout(owner);
    if (!id || IsRectEmpty(&layout.bounds) || !PtInRect(&layout.reveal, point) ||
        !CaptionPanelOwnsPoint(owner, nullptr, point)) {
        return;
    }
    if (HasAppCaptionControls(owner, now) || g_captionPanel ||
        !CaptionPanelEligible(owner) || FramelessWindowId(owner) != id) {
        return;
    }
    const HINSTANCE module = RegisterCaptionPanelClass();
    if (!module) {
        return;
    }
    const RECT& r = layout.bounds;
    constexpr DWORD popupStyle = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    // Layered windows pass clicks through alpha-zero pixels. Use a separate
    // window with no redirection bitmap to receive input over the whole panel.
    const HWND window = CreateWindowExW(kNoRedirectionBitmap | popupStyle, kCaptionPanelClass,
        L"", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top,
        owner, nullptr, module, nullptr);
    if (!window) {
        return;
    }
    if (g_uninitializing || FramelessWindowId(owner) != id) {
        if (IsWindow(window)) {
            DestroyWindow(window);
        }
        return;
    }
    const HWND visual = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | popupStyle, kCaptionPanelClass,
        L"", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top,
        window, nullptr, module, nullptr);
    if (!visual || !SetTimer(window, kCaptionPanelTimer, kCaptionPanelInterval, nullptr)) {
        DestroyWindow(window);
        return;
    }
    const auto panel = std::make_shared<CaptionPanel>(owner, window, visual, id, layout);
    auto handle = std::make_unique<std::shared_ptr<CaptionPanel>>(panel);
    {
        std::lock_guard admission(g_registrationMutex);
        if (!g_uninitializing && FramelessWindowId(owner) == id &&
            IsWindow(window) && IsWindow(visual)) {
            SetLastError(ERROR_SUCCESS);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(handle.get()));
            if (GetLastError() == ERROR_SUCCESS) {
                g_captionPanel = panel.get();
                handle.release();
            }
        }
    }
    if (!g_captionPanel) {
        if (IsWindow(window)) {
            DestroyWindow(window);
        }
        return;
    }
    UpdateCaptionPanel(*panel, point, now);
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/decorations.cpp
////////////////////////////////////////////////////////////////////////////////
// DWM border color and the fade between colors when focus moves.
//
// Anything set here has to be written back as the system default when the
// setting is cleared, not merely skipped: the window keeps whatever was last
// written to it, so a border that is no longer configured would otherwise stay
// on screen until its title bar comes back.

// The Windows accent color, as a real color to paint with.
//
// AccentColor in the registry is 0xAABBGGRR - a COLORREF with an alpha on top
// of it - so the alpha is all that has to come off. That it is that way round
// and not ARGB is measurable: ColorizationColor next to it holds the same
// color, is documented as ARGB, and the two values are byte-swapped copies of
// each other. DwmGetColorizationColor, the fallback here, is ARGB as well, so
// that one does need its red and blue exchanged.
COLORREF AccentBorderColor() {
    DWORD accent = 0;
    DWORD size = sizeof(accent);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\DWM",
                     L"AccentColor", RRF_RT_REG_DWORD, nullptr, &accent,
                     &size) == ERROR_SUCCESS) {
        return accent & 0x00FFFFFF;
    }

    DWORD colorization = 0;
    BOOL opaque = FALSE;
    if (SUCCEEDED(DwmGetColorizationColor(&colorization, &opaque))) {
        return RGB((colorization >> 16) & 0xFF, (colorization >> 8) & 0xFF,
                   colorization & 0xFF);
    }
    return kColorUntouched;  // no accent to be had; leave the border alone
}

// The color a window's border is meant to have, the way DWM wants it: a color,
// or DWMWA_COLOR_DEFAULT when the setting is empty.
COLORREF BorderColorFor(bool active) {
    COLORREF color =
        active ? g_settings.borderActive : g_settings.borderInactive;
    if (color == kColorAccent) {
        color = AccentBorderColor();
    }
    return color == kColorUntouched ? (COLORREF)DWMWA_COLOR_DEFAULT : color;
}

// Whether a color is one that can be faded through. The sentinels - "leave it
// alone", "system default", "no border" - are states rather than colors, and
// there is no halfway between a color and no border at all, so those switch
// at once. A real COLORREF has nothing in its top byte.
bool IsBlendableColor(COLORREF color) {
    return (color & 0xFF000000) == 0;
}

COLORREF BlendColor(COLORREF from, COLORREF to, double t) {
    auto channel = [&](int shift) {
        int a = (from >> shift) & 0xFF;
        int b = (to >> shift) & 0xFF;
        return (COLORREF)(int)(a + (b - a) * t + 0.5) << shift;
    };
    return channel(0) | channel(8) | channel(16);
}

////////////////////////////////////////////////////////////////////////////////
// Which windows carry a border color of ours
//
// Every window with a frame, or only the ones the mod has taken the title bar
// from when the setting says so. The bookkeeping lives here rather than with
// the title bars, because a window with a border color of ours is not
// necessarily one the mod has touched in any other way - and the color it
// last got is where a fade to the other one starts from.

std::mutex g_coloredMutex;
std::unordered_map<HWND, COLORREF> g_colored;

bool BorderColorsWanted() {
    return g_settings.borderActive != kColorUntouched ||
           g_settings.borderInactive != kColorUntouched;
}

bool IsBorderColorTarget(HWND hwnd) {
    if (!BorderColorsWanted()) {
        return false;
    }
    return g_settings.borderFramelessOnly ? IsFrameless(hwnd)
                                          : IsFrameWindow(hwnd);
}

COLORREF CurrentBorderColor(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_coloredMutex);
    auto it = g_colored.find(hwnd);
    return it == g_colored.end() ? kColorUntouched : it->second;
}

std::vector<HWND> SnapshotColoredWindows() {
    std::lock_guard<std::mutex> lock(g_coloredMutex);
    std::vector<HWND> result;
    result.reserve(g_colored.size());
    for (const auto& [hwnd, color] : g_colored) {
        result.push_back(hwnd);
    }
    return result;
}

void WriteBorderColor(HWND hwnd, COLORREF color) {
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &color, sizeof(color));
    std::lock_guard<std::mutex> lock(g_coloredMutex);
    if (color == (COLORREF)DWMWA_COLOR_DEFAULT) {
        g_colored.erase(hwnd);  // the border is the system's own again
        return;
    }
    g_colored[hwnd] = color;
}

////////////////////////////////////////////////////////////////////////////////
// The fade between the two colors
//
// One thread drives every window that is fading right now and stops as soon as
// there is nothing left to fade, so alt-tabbing through ten windows costs one
// thread rather than ten. A window that is already fading is retargeted rather
// than restarted: focus that comes back mid-fade turns the color around from
// where it is instead of jumping to the far end first.
//
// DwmSetWindowAttribute sends the window nothing. Hold g_borderMutex across
// each write and its state update, so cancellation, retargeting and restoration
// see the last write. g_coloredMutex is always acquired inside g_borderMutex
// when both are needed.

struct BorderFade {
    COLORREF from;
    COLORREF to;
    DWORD startTick;
    int durationMs;
};

std::mutex g_borderMutex;
std::unordered_map<HWND, BorderFade> g_borderFades;
bool g_borderThreadRunning;        // guarded by g_borderMutex

constexpr DWORD kBorderStepMs = 16;    // ~60 Hz

// Stops the fade and waits for any color already on its way to the window, so
// that whatever the caller writes next is what stays on it.
void CancelBorderFade(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_borderMutex);
    g_borderFades.erase(hwnd);
}

void ForgetBorderColor(HWND hwnd) {
    std::lock_guard borderLock(g_borderMutex);
    g_borderFades.erase(hwnd);
    std::lock_guard colorLock(g_coloredMutex);
    g_colored.erase(hwnd);
}

DWORD WINAPI BorderFadeThread(LPVOID param) {
    bool more = true;
    while (more) {
        {
            std::lock_guard<std::mutex> lock(g_borderMutex);
            if (g_uninitializing) {
                // The teardown writes the default back over every window of
                // ours, and a color landing after that would stay on it for
                // good.
                g_borderFades.clear();
            }
            DWORD now = GetTickCount();
            for (auto it = g_borderFades.begin(); it != g_borderFades.end();) {
                const auto& [hwnd, fade] = *it;
                double t = AnimationProgress((int)(now - fade.startTick),
                                             fade.durationMs);
                bool alive = IsWindow(hwnd);
                if (alive) {
                    WriteBorderColor(hwnd, BlendColor(fade.from, fade.to, t));
                }
                if (!alive || t >= 1.0) {
                    it = g_borderFades.erase(it);
                } else {
                    ++it;
                }
            }
            more = !g_borderFades.empty();
            if (!more) {
                g_borderThreadRunning = false;
            }
        }
        if (more) {
            Sleep(kBorderStepMs);
        }
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// Caller holds g_borderMutex.
void ApplyBorderColorLocked(HWND hwnd, COLORREF target) {
    g_borderFades.erase(hwnd);
    if (target == (COLORREF)DWMWA_COLOR_DEFAULT &&
        CurrentBorderColor(hwnd) == kColorUntouched) {
        return;  // nothing to set, and nothing of ours to undo
    }
    WriteBorderColor(hwnd, target);
}

void ApplyBorderColor(HWND hwnd, bool active) {
    const COLORREF target = BorderColorFor(active);
    std::lock_guard lock(g_borderMutex);
    if (!g_uninitializing) {
        ApplyBorderColorLocked(hwnd, target);
    }
}

// Hands the border back to the system, if the mod had it at all.
void RestoreBorderColor(HWND hwnd) {
    std::lock_guard lock(g_borderMutex);
    ApplyBorderColorLocked(hwnd, (COLORREF)DWMWA_COLOR_DEFAULT);
}

// Puts one window's border where the settings say it belongs: colored when it
// is a window they apply to, and the system's own when it is not one any more.
void RefreshBorderColor(HWND hwnd) {
    if (!g_uninitializing && IsBorderColorTarget(hwnd)) {
        ApplyBorderColor(hwnd, GetForegroundWindow() == hwnd);
    } else {
        RestoreBorderColor(hwnd);
    }
}

// What a window's own thread reports through the hook on sent messages, which
// is the only place a window that the mod has not otherwise touched says
// anything about its focus - see hooks.cpp.
void OnWindowActivation(HWND hwnd, bool active) {
    if (IsBorderColorTarget(hwnd)) {
        AnimateBorderColor(hwnd, active);
    }
}

void ReapplyBorderColorAfterActivation(HWND hwnd) {
    if (!IsBorderColorTarget(hwnd)) {
        return;
    }

    std::lock_guard lock(g_borderMutex);
    // An in-flight fade already reapplies the color on its next step.
    if (!g_uninitializing && !g_borderFades.contains(hwnd)) {
        ApplyBorderColorLocked(hwnd, BorderColorFor(GetForegroundWindow() == hwnd));
    }
}

BOOL CALLBACK RefreshBorderColorProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == (DWORD)lParam) {
        RefreshBorderColor(hwnd);
    }
    return TRUE;
}

// Every window of this process at once: at start-up, and whenever the
// settings change what the answer is.
void RefreshBorderColors() {
    for (HWND hwnd : SnapshotColoredWindows()) {
        if (!IsBorderColorTarget(hwnd)) {
            RestoreBorderColor(hwnd);
        }
    }
    EnumWindows(RefreshBorderColorProc, (LPARAM)GetCurrentProcessId());
}

// The teardown. DwmSetWindowAttribute sends the window nothing, so unlike a
// subclass this needs no round trip to anybody's thread.
void RestoreAllBorderColors() {
    for (HWND hwnd : SnapshotColoredWindows()) {
        RestoreBorderColor(hwnd);
    }
}

// The same color, reached over the configured time instead of at once. Used
// when focus moves; the frame being taken over, or the settings changing, sets
// the color outright - a screenful of windows fading in at once on start-up is
// not what anybody asked for.
void AnimateBorderColor(HWND hwnd, bool active) {
    COLORREF to = BorderColorFor(active);
    int durationMs = g_settings.borderFadeDuration;
    {
        std::lock_guard<std::mutex> lock(g_borderMutex);
        if (g_uninitializing) {
            return;
        }
        const COLORREF from = CurrentBorderColor(hwnd);
        if (durationMs <= 0 || from == to || !IsBlendableColor(from) ||
            !IsBlendableColor(to)) {
            ApplyBorderColorLocked(hwnd, to);
            return;
        }
        g_borderFades[hwnd] = BorderFade{from, to, GetTickCount(), durationMs};
        if (g_borderThreadRunning) {
            return;  // the thread picks this one up on its next step
        }
        g_borderThreadRunning = true;
    }

    if (!StartModThread(BorderFadeThread, nullptr)) {
        std::lock_guard lock(g_borderMutex);
        if (g_uninitializing) {
            g_borderFades.clear();
        } else {
            while (!g_borderFades.empty()) {
                const auto& [window, fade] = *g_borderFades.begin();
                WriteBorderColor(window, fade.to);
                g_borderFades.erase(g_borderFades.begin());
            }
        }
        g_borderThreadRunning = false;
    }
}

// The teardown waits here, with g_uninitializing already set, before the
// windows get their defaults back.
void FinishBorderFades() {
    std::lock_guard lock(g_borderMutex);
    g_borderFades.clear();
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/titlebar.cpp
////////////////////////////////////////////////////////////////////////////////
// Hiding and restoring a window's title bar, and the per-window
// bookkeeping that goes with it. Runs on the window's own thread.

UINT g_msgFrameless;  // RegisterWindowMessage, set in Wh_ModInit
UINT g_msgEdgeInput;

struct CornerOverride {
    DWM_WINDOW_CORNER_PREFERENCE original = DWMWCP_DEFAULT;
    DWM_WINDOW_CORNER_PREFERENCE applied = DWMWCP_DEFAULT;
};

struct CaptionProbe {
    bool known = false;
    bool found = false;
    DWORD checked = 0;
};

struct FramelessState {
    ULONGLONG id = 0;
    CornerOverride corners;
    // The current automatic policy can restore this window if it stops matching.
    bool autoHidden = false;
    // Style bits removed from the window (KeepMenu mode), restored later.
    DWORD removedStyle = 0;
    bool keepMenu = false;
    bool changingMenuStyle = false;
    bool restoreAfterStyleChange = false;
    bool reconcileAfterStyleChange = false;
    // Hide mode: the menu bar is drawn for now, while the keyboard is in it.
    bool menuBarShown = false;
    LONG heightCompensation = 0;
    UINT compensationDpi = USER_DEFAULT_SCREEN_DPI;
    struct {
        CaptionProbe buttons;
        CaptionProbe dragArea;
    } captionProbes;
};
std::mutex g_windowsMutex;
std::unordered_map<HWND, FramelessState> g_windows;
static std::unordered_map<HWND, HWND> g_edgeChildren;
static std::unordered_set<HWND> g_manuallyShownWindows;
static ULONGLONG g_nextFramelessWindowId;

static HANDLE ManagedFrameMarker() {
    // Wh_ModUninit can leave an older image mapped while its window's thread
    // is unresponsive. Only that image may restore and release the frame.
    return reinterpret_cast<HANDLE>(&g_windows);
}

struct CaptionQuery {
    HWND hwnd;
    LPARAM point;
    CaptionSource source = CaptionSource::None;
};

static thread_local CaptionQuery* g_captionQuery;
static thread_local CaptionQuery g_lastCaptionHit{};
static thread_local ULONGLONG g_lastCaptionHitId;
static thread_local DWORD g_lastCaptionHitTime;
static constexpr DWORD kCaptionCheckInterval = 100;

ULONGLONG FramelessWindowId(HWND hwnd) {
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    return it != g_windows.end() ? it->second.id : 0;
}

static void InvalidateCaptionHit(HWND hwnd) {
    if (g_lastCaptionHit.hwnd == hwnd) {
        g_lastCaptionHitId = 0;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (it != g_windows.end()) {
        it->second.captionProbes = {};
    }
}

static bool HasAppCaptionPart(HWND owner, AppCaptionPart part, DWORD now, bool refresh) {
    if (g_uninitializing || IsProbingAppCaption() ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        return false;
    }
    const bool buttons = part == AppCaptionPart::Buttons;
    const auto probeFor = [buttons](FramelessState& state) -> CaptionProbe& {
        return buttons ? state.captionProbes.buttons : state.captionProbes.dragArea;
    };
    ULONGLONG id;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(owner);
        if (it == g_windows.end()) {
            return false;
        }
        const auto& probe = probeFor(it->second);
        if (!refresh && probe.known && now - probe.checked < kCaptionCheckInterval) {
            return probe.found;
        }
        id = it->second.id;
    }

    const bool found = ProbeAppCaption(owner, part);
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(owner);
    if (it == g_windows.end() || it->second.id != id) {
        return false;
    }
    auto& probe = probeFor(it->second);
    if (probe.known && probe.found != found && g_lastCaptionHit.hwnd == owner) {
        g_lastCaptionHitId = 0;
    }
    probe = {true, found, now};
    return found;
}

bool HasAppCaptionButtons(HWND owner, DWORD now, bool refresh) {
    return HasAppCaptionPart(owner, AppCaptionPart::Buttons, now, refresh);
}

bool HasAppCaptionControls(HWND owner, DWORD now, bool refresh) {
    return HasAppCaptionButtons(owner, now, refresh) ||
           HasAppCaptionPart(owner, AppCaptionPart::DragArea, now, refresh);
}

static LRESULT QueryFramelessHit(CaptionQuery& query) {
    g_captionQuery = &query;
    const LRESULT hit = SendMessageW(query.hwnd, WM_NCHITTEST, 0, query.point);
    g_captionQuery = nullptr;
    return hit;
}

CaptionSource GetFramelessCaptionSource(HWND hwnd, LPARAM point) {
    if (g_uninitializing || g_captionQuery || IsProbingAppCaption() ||
        GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        return CaptionSource::None;
    }
    const ULONGLONG id = FramelessWindowId(hwnd);
    if (!id) {
        return CaptionSource::None;
    }
    // An app-owned caption returns the same HTCAPTION as a strip added by
    // the mod. Observe the origin of the result for this exact hit test.
    CaptionQuery query{hwnd, point};
    const LRESULT hit = QueryFramelessHit(query);
    if (hit != HTCAPTION || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return CaptionSource::None;
    }
    return query.source == CaptionSource::None ? CaptionSource::Window : query.source;
}

static bool IsModTopEdgeDragPoint(HWND hwnd, LPARAM point) {
    if (!g_settings.topEdgeDrag || g_uninitializing || IsProbingAppCaption() ||
        AdjustHitTest(hwnd, HTCLIENT, point, false) != HTCAPTION) {
        return false;
    }
    // Cursor and mouse-move notifications immediately follow the hit test.
    // Use its exact result instead of sending it again for each notification.
    if (g_lastCaptionHit.hwnd == hwnd && g_lastCaptionHit.point == point &&
        g_lastCaptionHitId && g_lastCaptionHitId == FramelessWindowId(hwnd) &&
        GetTickCount() - g_lastCaptionHitTime < kCaptionCheckInterval) {
        return g_lastCaptionHit.source == CaptionSource::Mod;
    }
    return GetFramelessCaptionSource(hwnd, point) == CaptionSource::Mod;
}

static bool IsMenuBarShown(HWND hwnd);
static bool MenuBarRect(HWND hwnd, RECT* rect, bool withEdges);

static LRESULT ClassifyFramelessHit(HWND hwnd, ULONGLONG id, LRESULT original,
                                    LPARAM point, bool keepMenu) {
    if (!id || g_uninitializing || IsProbingAppCaption() ||
        FramelessWindowId(hwnd) != id) {
        return original;
    }
    const LRESULT adjusted = AdjustHitTest(hwnd, original, point, keepMenu);
    // Some custom title bars report HTCAPTION for their drag area but keep
    // their buttons in the client. A synthetic drag strip would cover them.
    if (adjusted == original || !IsNativeCaptionHidden(hwnd) ||
        (adjusted == HTCAPTION ? HasAppCaptionControls(hwnd, GetTickCount())
                               : HasAppCaptionButtons(hwnd)) ||
        FramelessWindowId(hwnd) != id ||
        g_uninitializing) {
        return original;
    }
    if (!keepMenu && GetMenu(hwnd) && IsMenuBarShown(hwnd)) {
        RECT bar{};
        const POINT pt{GET_X_LPARAM(point), GET_Y_LPARAM(point)};
        if (MenuBarRect(hwnd, &bar, false) && PtInRect(&bar, pt)) {
            return original;
        }
    }
    return adjusted;
}

bool IsFrameless(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    return g_windows.count(hwnd) != 0;
}

bool CanAutomaticallyHide(HWND hwnd) {
    if (!g_settings.hideByDefault || !IsAutoHideCandidate(hwnd)) {
        return false;
    }
    std::lock_guard lock(g_windowsMutex);
    return !g_manuallyShownWindows.contains(hwnd) && !g_windows.contains(hwnd);
}

bool HasManuallyShownWindows() {
    std::lock_guard lock(g_windowsMutex);
    return !g_manuallyShownWindows.empty();
}

void ForgetManuallyShownWindow(HWND hwnd) {
    std::lock_guard lock(g_windowsMutex);
    g_manuallyShownWindows.erase(hwnd);
}

bool IsTopResizeHit(LRESULT hit) {
    return hit == HTTOP || hit == HTTOPLEFT || hit == HTTOPRIGHT;
}

static LRESULT FramelessEdgeHit(HWND hwnd, LPARAM point) {
    if (g_uninitializing || g_captionQuery || IsProbingAppCaption() ||
        !IsWindowEnabled(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd)) {
        return HTNOWHERE;
    }
    const auto wanted = AdjustHitTest(hwnd, HTCLIENT, point, false);
    const auto id = FramelessWindowId(hwnd);
    if (!id || wanted == HTCLIENT || !IsNativeCaptionHidden(hwnd)) {
        return HTNOWHERE;
    }
    CaptionQuery query{hwnd, point};
    const auto hit = QueryFramelessHit(query);
    if (g_uninitializing || FramelessWindowId(hwnd) != id) {
        return HTNOWHERE;
    }
    if (wanted == HTCAPTION && hit == HTCAPTION && query.source == CaptionSource::Mod) {
        return HTCAPTION;
    }
    return IsTopResizeHit(wanted) && IsTopResizeHit(hit) ? hit : HTNOWHERE;
}

bool FillsClientArea(HWND child, HWND root) {
    RECT client{}, childBounds{};
    POINT origin{};
    if (!GetClientRect(root, &client) || !ClientToScreen(root, &origin) ||
        !GetWindowRect(child, &childBounds)) {
        return false;
    }
    OffsetRect(&client, origin.x, origin.y);
    return EqualRect(&client, &childBounds);
}

static LRESULT CALLBACK EdgeChildSubclass(HWND child, UINT message, WPARAM wp,
                                          LPARAM lp, UINT_PTR id, DWORD_PTR refData) {
    ModRef ref;
    const bool toolbar = refData != 0;
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(child, EdgeChildSubclass, id);
        std::lock_guard lock(g_windowsMutex);
        const auto edge = g_edgeChildren.find(child);
        if (edge != g_edgeChildren.end()) {
            const auto frame = g_windows.find(edge->second);
            if (frame != g_windows.end()) {
                frame->second.captionProbes = {};
            }
            g_edgeChildren.erase(edge);
        }
    } else if (message == WM_NCHITTEST && !g_uninitializing &&
               !IsProbingAppCaption() && !g_captionQuery &&
               (g_settings.topEdgeResize || g_settings.topEdgeDrag)) {
        const HWND root = GetAncestor(child, GA_ROOT);
        const ULONGLONG rootId = FramelessWindowId(root);
        const auto hit = DefSubclassProc(child, message, wp, lp);
        if (!rootId || hit != HTCLIENT || GetAncestor(child, GA_ROOT) != root) {
            return hit;
        }
        bool keepMenu;
        {
            std::lock_guard lock(g_windowsMutex);
            const auto frame = g_windows.find(root);
            const auto edge = g_edgeChildren.find(child);
            if (frame == g_windows.end() || frame->second.id != rootId ||
                edge == g_edgeChildren.end() || edge->second != root) {
                return hit;
            }
            keepMenu = frame->second.keepMenu;
        }
        const LRESULT adjusted = AdjustHitTest(root, hit, lp, keepMenu);
        if (adjusted == hit ||
            !AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(child),
                                          GetWindowDpiAwarenessContext(root))) {
            return hit;
        }
        if (!toolbar) {
            // Embedded views can cover the entire client. Let a same-thread
            // frame receive hits in its active drag and resize bands.
            if (FillsClientArea(child, root) && FramelessEdgeHit(root, lp) != HTNOWHERE &&
                FramelessWindowId(root) == rootId && GetAncestor(child, GA_ROOT) == root) {
                return HTTRANSPARENT;
            }
            return hit;
        }
        POINT client{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        // A standard toolbar can share its empty area with the edge.
        // Actual toolbar buttons (including disabled ones) keep input.
        if (ScreenToClient(child, &client) &&
            SendMessageW(child, TB_HITTEST, 0, reinterpret_cast<LPARAM>(&client)) < 0 &&
            GetAncestor(child, GA_ROOT) == root &&
            ClassifyFramelessHit(root, rootId, hit, lp, keepMenu) != hit &&
            GetAncestor(child, GA_ROOT) == root) {
            return HTTRANSPARENT;
        }
        return hit;
    }
    return DefSubclassProc(child, message, wp, lp);
}

void TrackFramelessEdgeChild(HWND child) {
    const HWND root = GetAncestor(child, GA_ROOT);
    if (!root || root == child) {
        return;
    }
    const DWORD thread = GetCurrentThreadId();
    if (GetWindowThreadProcessId(root, nullptr) != thread ||
        GetWindowThreadProcessId(child, nullptr) != thread) {
        return;
    }
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing) {
        return;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto frame = g_windows.find(root);
    const auto edge = g_edgeChildren.find(child);
    if (frame == g_windows.end() || (edge != g_edgeChildren.end() && edge->second == root)) {
        return;
    }
    // Keep the toolbar distinction for the empty-area drag behavior.
    WCHAR windowClass[32];
    const bool toolbar = RealGetWindowClassW(child, windowClass, ARRAYSIZE(windowClass)) &&
                         _wcsicmp(windowClass, TOOLBARCLASSNAMEW) == 0;
    if (!TryInstallWindowSubclass(child, EdgeChildSubclass, kSubclassId, toolbar ? 1 : 0)) {
        return;
    }
    g_edgeChildren[child] = root;
    frame->second.captionProbes = {};
}

static BOOL CALLBACK TrackFramelessEdgeChildProc(HWND child, LPARAM) {
    TrackFramelessEdgeChild(child);
    return TRUE;
}

static void RemoveEdgeChildren(HWND root) {
    std::vector<HWND> children;
    {
        std::lock_guard lock(g_windowsMutex);
        std::erase_if(g_edgeChildren, [&](const auto& entry) {
            if (entry.second != root) {
                return false;
            }
            children.push_back(entry.first);
            return true;
        });
    }
    for (HWND child : children) {
        RemoveWindowSubclass(child, EdgeChildSubclass, kSubclassId);
    }
}

static bool ReadWindowCorners(HWND hwnd, DWM_WINDOW_CORNER_PREFERENCE* corners) {
    return SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                           corners, sizeof(*corners)));
}

static bool WriteWindowCorners(HWND hwnd, DWM_WINDOW_CORNER_PREFERENCE corners) {
    return SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                           &corners, sizeof(corners)));
}

void ApplyCorners(HWND hwnd) {
    const auto wanted = static_cast<DWM_WINDOW_CORNER_PREFERENCE>(g_settings.corners.load());
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (g_uninitializing || it == g_windows.end()) {
        return;
    }

    auto& corners = it->second.corners;
    if (wanted == DWMWCP_DEFAULT && corners.applied == DWMWCP_DEFAULT) {
        return;
    }
    DWM_WINDOW_CORNER_PREFERENCE current{};
    if (!ReadWindowCorners(hwnd, &current)) {
        return;
    }
    if (current != corners.applied) {
        corners = {};  // the application changed its preference
    }
    if (wanted == DWMWCP_DEFAULT) {
        if (corners.applied != DWMWCP_DEFAULT && WriteWindowCorners(hwnd, corners.original)) {
            corners = {};
        }
    } else if (current != wanted && WriteWindowCorners(hwnd, wanted)) {
        if (corners.applied == DWMWCP_DEFAULT) {
            corners.original = current;
        }
        corners.applied = wanted;
    }
}


std::vector<HWND> SnapshotFramelessWindows(bool autoHiddenOnly) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    std::vector<HWND> result;
    if (!autoHiddenOnly) {
        result.reserve(g_windows.size());
    }
    for (const auto& [hwnd, state] : g_windows) {
        if (!autoHiddenOnly || state.autoHidden) {
            result.push_back(hwnd);
        }
    }
    return result;
}
static constexpr UINT kFrameChangeFlags = SWP_NOMOVE | SWP_NOZORDER |
    SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;

void RefreshFrame(HWND hwnd) {
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, kFrameChangeFlags | SWP_NOSIZE);
}

struct FrameSize {
    RECT window{};
    LONG clientHeight = 0;
    UINT dpi = 0;
};

static FrameSize FloatingFrameSize(HWND hwnd) {
    using IsWindowArrangedFn = BOOL (WINAPI*)(HWND);
    static const auto isWindowArranged = reinterpret_cast<IsWindowArrangedFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "IsWindowArranged"));
    FrameSize size;
    RECT client{};
    if (!IsIconic(hwnd) && !IsZoomed(hwnd) &&
        !(isWindowArranged && isWindowArranged(hwnd)) &&
        !IsThreadInMoveSizeLoop(GetCurrentThreadId()) &&
        GetWindowRect(hwnd, &size.window) && GetClientRect(hwnd, &client) &&
        !IsRectEmpty(&size.window) && !IsRectEmpty(&client)) {
        size.clientHeight = client.bottom;
        size.dpi = WindowDpi(hwnd);
    }
    return size;
}

static void SetFrameHeight(HWND hwnd, const RECT& window, LONG heightChange) {
    const LONG height = window.bottom - window.top + heightChange;
    if (heightChange && height > 0) {
        SetWindowPos(hwnd, nullptr, 0, 0, window.right - window.left, height, kFrameChangeFlags);
    } else {
        RefreshFrame(hwnd);
    }
}

static void RefreshManagedFrame(HWND hwnd, ULONGLONG id, const FrameSize& before) {
    RefreshFrame(hwnd);
    if (!before.dpi || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }
    const FrameSize after = FloatingFrameSize(hwnd);
    if (after.dpi != before.dpi || !EqualRect(&before.window, &after.window) ||
        before.clientHeight == after.clientHeight) {
        return;
    }

    // Measure the app's actual client layout. A classic menu can wrap and
    // custom frames need not use the system caption metrics.
    SetFrameHeight(hwnd, after.window, before.clientHeight - after.clientHeight);
    const FrameSize resized = FloatingFrameSize(hwnd);
    if (resized.dpi != after.dpi || resized.window.top != after.window.top ||
        resized.window.left != after.window.left || resized.window.right != after.window.right) {
        return;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (it != g_windows.end() && it->second.id == id) {
        auto& state = it->second;
        state.heightCompensation = MulDiv(state.heightCompensation, resized.dpi,
                                          state.compensationDpi) +
                                   resized.window.bottom - after.window.bottom;
        state.compensationDpi = resized.dpi;
    }
}

// A classic menu bar stays where the system lays it out, below where the
// caption was, which is now the client area. The system draws it whenever it
// sees fit - the frame painted on a resize or a focus change, Alt showing its
// underlines - over whatever the window has there. So it is drawn only while
// the keyboard is in it (Alt let go of, F10, Alt and a letter), and the window
// paints over it again once it is done. Of the frame, nothing else is lost:
// DWM draws what is left of it.

// Undocumented: what a themed window is sent to draw its menu bar - before
// the frame is painted, with the device context it is painted into; the bar
// itself; each item on it. Answering TRUE to the latter two says it was drawn.
constexpr UINT WM_UAHDRAWMENU = 0x0091;
constexpr UINT WM_UAHDRAWMENUITEM = 0x0092;
constexpr UINT WM_UAHINITMENU = 0x0093;
struct UAHMENU {
    HMENU menu;
    HDC dc;
    DWORD flags;
};

static bool IsMenuBarShown(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    auto it = g_windows.find(hwnd);
    return it != g_windows.end() && it->second.menuBarShown;
}

// Where the bar is drawn, in screen pixels; with a little room around it for
// the lines drawn along its edges, for keeping drawing off it.
static bool MenuBarRect(HWND hwnd, RECT* rect, bool withEdges) {
    MENUBARINFO info{sizeof(info)};
    if (!GetMenuBarInfo(hwnd, OBJID_MENU, 0, &info) ||
        IsRectEmpty(&info.rcBar)) {
        return false;
    }
    *rect = info.rcBar;
    if (withEdges) {
        InflateRect(rect, 0,
                    MulDiv(3, GetDpiForWindow(hwnd), USER_DEFAULT_SCREEN_DPI));
    }
    return true;
}

// The bar is cut out of the device context the frame is about to be painted
// into. That is how the background of a bar the app draws itself is kept out
// as well: the system fills that in, unasked.
void KeepFramePaintingOffMenuBar(HWND hwnd, HDC dc) {
    RECT strip, window;
    if (!dc || WindowFromDC(dc) != hwnd || !MenuBarRect(hwnd, &strip, true) ||
        !GetWindowRect(hwnd, &window)) {
        return;  // one that is only measured with, say
    }
    OffsetRect(&strip, -window.left, -window.top);
    ExcludeClipRect(dc, strip.left, strip.top, strip.right, strip.bottom);
}

void ShowHiddenMenuBar(HWND hwnd, bool show) {
    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.menuBarShown == show) {
            return;
        }
        it->second.menuBarShown = show;
    }
    RECT bar;
    if (!MenuBarRect(hwnd, &bar, !show)) {
        return;
    }
    if (show) {
        // Painting the frame would not reach it: what is painted of the frame
        // is what is outside the client area. So the frame is printed into
        // the window instead, onto just the bar.
        RECT window;
        GetWindowRect(hwnd, &window);
        OffsetRect(&bar, -window.left, -window.top);
        if (HDC dc = GetWindowDC(hwnd)) {
            IntersectClipRect(dc, bar.left, bar.top, bar.right, bar.bottom);
            DefWindowProcW(hwnd, WM_PRINT, reinterpret_cast<WPARAM>(dc),
                           PRF_NONCLIENT);
            ReleaseDC(hwnd, dc);
        }
        return;
    }
    MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&bar), 2);
    RedrawWindow(hwnd, &bar, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static bool SystemCommandFitsWindow(HWND hwnd, UINT command) {
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const bool maximized = (style & WS_MAXIMIZE) != 0;
    const bool minimized = (style & WS_MINIMIZE) != 0;
    switch (command) {
        case SC_RESTORE: return maximized || minimized;
        case SC_MOVE: return !maximized;
        case SC_SIZE: return !maximized && !minimized && (style & WS_THICKFRAME);
        case SC_MINIMIZE: return !minimized && (style & WS_MINIMIZEBOX);
        case SC_MAXIMIZE: return !maximized && (style & WS_MAXIMIZEBOX);
    }
    return true;
}

struct TopEdgeSystemMenu {
    HWND hwnd;
    HMENU original;
    HMENU display;
    bool skipNativeMenuInit = false;
    bool skipNativePopupInit = false;
};

static thread_local TopEdgeSystemMenu* g_topEdgeMenu;

// The frameless subclass pins the mod for the lifetime of this callback.
static LRESULT CALLBACK TopEdgeMenuSubclassProc(HWND hwnd, UINT message,
                                               WPARAM wp, LPARAM lp,
                                               UINT_PTR id, DWORD_PTR) {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, TopEdgeMenuSubclassProc, id);
    } else if (auto* popup = g_topEdgeMenu; popup && popup->hwnd == hwnd &&
               wp == reinterpret_cast<WPARAM>(popup->original)) {
        // The app already initialized this menu. Leave all other native
        // notifications in place, including initialization of its submenus.
        if ((message == WM_INITMENU && std::exchange(popup->skipNativeMenuInit, false)) ||
            (message == WM_INITMENUPOPUP && std::exchange(popup->skipNativePopupInit, false))) {
            return 0;
        }
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static bool IsStandardSystemMenuItem(const MENUITEMINFOW& item) {
    if (item.fType == MFT_SEPARATOR) {
        return true;
    }
    if (item.fType != MFT_STRING || item.hSubMenu || item.dwItemData ||
        item.hbmpChecked || item.hbmpUnchecked) {
        return false;
    }
    // The standard system glyphs are reserved HBITMAP values. An app that
    // supplies its own bitmaps or drawing keeps its original menu.
    const auto bitmap = reinterpret_cast<INT_PTR>(item.hbmpItem);
    if (bitmap < 0 || bitmap > reinterpret_cast<INT_PTR>(HBMMENU_POPUP_MINIMIZE)) {
        return false;
    }
    switch (item.wID) {
        case SC_RESTORE: case SC_MOVE: case SC_SIZE:
        case SC_MINIMIZE: case SC_MAXIMIZE: case SC_CLOSE:
            return true;
    }
    return false;
}

static bool CanCopySystemMenu(HMENU menu) {
    MENUINFO menuInfo{sizeof(menuInfo), MIM_BACKGROUND | MIM_MENUDATA | MIM_STYLE};
    const int count = GetMenuItemCount(menu);
    if (count < 1 || !GetMenuInfo(menu, &menuInfo) || menuInfo.hbrBack ||
        menuInfo.dwMenuData || (menuInfo.dwStyle & (MNS_NOTIFYBYPOS | MNS_MODELESS | MNS_DRAGDROP))) {
        return false;
    }
    for (int position = 0; position < count; ++position) {
        MENUITEMINFOW item{sizeof(item), MIIM_FTYPE | MIIM_ID | MIIM_SUBMENU |
            MIIM_BITMAP | MIIM_DATA | MIIM_CHECKMARKS};
        if (!GetMenuItemInfoW(menu, position, TRUE, &item) || !IsStandardSystemMenuItem(item)) {
            return false;
        }
    }
    return true;
}

static HMENU CopySystemMenuForTopEdge(HWND hwnd, HMENU original) {
    HMENU copy = CreatePopupMenu();
    if (!copy) {
        return nullptr;
    }
    MENUINFO menuInfo{sizeof(menuInfo), MIM_HELPID | MIM_MAXHEIGHT | MIM_STYLE};
    if (!GetMenuInfo(original, &menuInfo) || !SetMenuInfo(copy, &menuInfo)) {
        DestroyMenu(copy);
        return nullptr;
    }
    const int count = GetMenuItemCount(original);
    for (int position = 0; position < count; ++position) {
        MENUITEMINFOW item{sizeof(item), MIIM_FTYPE | MIIM_STATE | MIIM_ID |
            MIIM_STRING | MIIM_BITMAP};
        if (!GetMenuItemInfoW(original, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
        std::wstring text(item.cch + 1, L'\0');
        item.dwTypeData = text.data();
        item.cch = static_cast<UINT>(text.size());
        if (!GetMenuItemInfoW(original, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
        if (!SystemCommandFitsWindow(hwnd, item.wID)) {
            item.fState |= MFS_GRAYED;
        }
        if (!InsertMenuItemW(copy, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
    }
    return copy;
}

static void ShowTopEdgeSystemMenu(HWND hwnd, LPARAM click, ULONGLONG id) {
    const HMENU original = GetSystemMenu(hwnd, FALSE);
    if (!original || g_topEdgeMenu || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }

    TopEdgeSystemMenu popup{hwnd, original, original};
    g_topEdgeMenu = &popup;
    HMENU copy = nullptr;
    const auto stillOwnsMenu = [&] {
        return !g_uninitializing && FramelessWindowId(hwnd) == id &&
               GetSystemMenu(hwnd, FALSE) == original;
    };
    const bool manualInit = CanCopySystemMenu(original) &&
        TryInstallWindowSubclass(hwnd, TopEdgeMenuSubclassProc, kSubclassId, 0);
    if (manualInit) {
        // Let the application update its original menu before the snapshot.
        // Styling the detached popup leaves every native command untouched.
        SendMessageW(hwnd, WM_INITMENU, reinterpret_cast<WPARAM>(original), 0);
        if (stillOwnsMenu()) {
            SendMessageW(hwnd, WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(original),
                         MAKELPARAM(0, TRUE));
        }
        if (stillOwnsMenu() && CanCopySystemMenu(original)) {
            copy = CopySystemMenuForTopEdge(hwnd, original);
        }
    }

    bool notifyByPosition = false;
    UINT command = 0;
    if (stillOwnsMenu()) {
        if (copy) {
            popup.display = copy;
        } else if (manualInit) {
            popup.skipNativeMenuInit = true;
            popup.skipNativePopupInit = true;
        }

        // Complex menus depend on their original handles, notifications and
        // owner-drawn data. Show those in place and validate the returned command.
        MENUINFO menuInfo{sizeof(menuInfo), MIM_STYLE};
        notifyByPosition = !copy && GetMenuInfo(original, &menuInfo) &&
                           (menuInfo.dwStyle & MNS_NOTIFYBYPOS);
        const UINT alignment = GetSystemMetrics(SM_MENUDROPALIGNMENT)
                                   ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        command = TrackPopupMenuEx(
            popup.display, (notifyByPosition ? 0 : TPM_RETURNCMD) |
                (copy ? TPM_NONOTIFY : 0) | TPM_RIGHTBUTTON | alignment,
            GET_X_LPARAM(click), GET_Y_LPARAM(click), hwnd, nullptr);
    }
    if (manualInit) {
        RemoveWindowSubclass(hwnd, TopEdgeMenuSubclassProc, kSubclassId);
    }
    if (copy) {
        DestroyMenu(copy);
        if (stillOwnsMenu()) {
            SendMessageW(hwnd, WM_UNINITMENUPOPUP, reinterpret_cast<WPARAM>(original),
                         MAKELPARAM(0, MF_SYSMENU));
        }
    }
    g_topEdgeMenu = nullptr;
    // The application can remove its temporary items as the popup closes.
    // Win32 reserves IDs from 0xF000 for system commands.
    const bool applicationCommand = command < 0xF000;
    if (command && !notifyByPosition && stillOwnsMenu() &&
        (applicationCommand || (SystemCommandFitsWindow(hwnd, command) &&
                                IsSystemCommandEnabled(hwnd, command)))) {
        PostMessageW(hwnd, WM_SYSCOMMAND, command, click);
    }
}

static LRESULT CALLBACK FramelessSubclassProc(HWND hwnd,
                                       UINT uMsg,
                                       WPARAM wParam,
                                       LPARAM lParam,
                                       UINT_PTR uIdSubclass,
                                       DWORD_PTR) {
    ModRef ref;  // the image must not go away under this procedure

    if (uMsg == g_msgEdgeInput) {
        // An embedded surface on another GUI thread cannot yield with
        // HTTRANSPARENT. Handle its input here, after the child returns to
        // its message loop, and let Windows enter the usual move/size loop.
        const auto hit = FramelessEdgeHit(hwnd, lParam);
        if (wParam == 0) {
            return hit;
        }
        switch (wParam) {
            case WM_NCLBUTTONDOWN:
                if (hit != HTNOWHERE && (GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
                    // The child took the real press from its queue. The
                    // owner's queue needs the button down for a mouse loop.
                    ForceLeftButtonDown();
                    if (GetKeyState(VK_LBUTTON) < 0) {
                        SendMessageW(hwnd, WM_NCLBUTTONDOWN, hit, lParam);
                    }
                    ReleaseForcedLeftButton();
                }
                break;
            case WM_NCLBUTTONDBLCLK:
                if (hit != HTNOWHERE) {
                    SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, hit, lParam);
                }
                break;
            case WM_NCRBUTTONDOWN:
            case WM_NCRBUTTONUP:
                if (hit == HTCAPTION) {
                    SendMessageW(hwnd, static_cast<UINT>(wParam), hit, lParam);
                }
                break;
        }
        return 0;
    }

    if (uMsg == g_msgFrameless && lParam != 0) {
        if (wParam == kActionShow && g_topEdgeMenu && g_topEdgeMenu->hwnd == hwnd &&
            MatchesModTeardownToken(lParam)) {
            EndMenu();
        }
        if (wParam == kActionShow && IsModTeardownRequest(lParam)) {
            RestoreFrame(hwnd);
            return 0;
        }
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }
    if (g_uninitializing && uMsg != WM_NCDESTROY) {
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }

    auto currentFrame = [hwnd] {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        return it != g_windows.end() ? it->second : FramelessState{};
    };
    const auto frame = currentFrame();
    const bool keepMenu = frame.keepMenu;

    switch (uMsg) {
        case WM_NCCALCSIZE:
            if (keepMenu) {
                break;  // WS_CAPTION was removed instead; default layout
            }
            return OnNcCalcSize(hwnd, wParam, lParam);

        case WM_UAHINITMENU:
            if (!keepMenu && !IsMenuBarShown(hwnd) && lParam) {
                KeepFramePaintingOffMenuBar(
                    hwnd, reinterpret_cast<UAHMENU*>(lParam)->dc);
            }
            break;

        case WM_NCPAINT:
        case WM_NCACTIVATE:
            // Past the app: what an app paints of its frame itself is what it
            // adds to its bar (a dark one's edges, for one), and nothing else
            // of the frame is left to paint. DefWindowProc still has to: DWM
            // only draws the frame of a window it sees painted the usual way.
            if (!keepMenu && GetMenu(hwnd) && !IsMenuBarShown(hwnd)) {
                return DefWindowProcW(hwnd, uMsg, wParam, lParam);
            }
            break;

        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED) {
                DismissCaptionPanel(hwnd);
            }
            break;

        case WM_UAHDRAWMENU:
        case WM_UAHDRAWMENUITEM:
            if (!keepMenu && !IsMenuBarShown(hwnd)) {
                return TRUE;
            }
            break;

        case WM_DRAWITEM:
            // Items of an owner-drawn bar, which the app draws itself.
            if (!keepMenu && !IsMenuBarShown(hwnd) && lParam) {
                auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
                if (item->CtlType == ODT_MENU &&
                    reinterpret_cast<HMENU>(item->hwndItem) == GetMenu(hwnd)) {
                    return TRUE;
                }
            }
            break;

        case WM_MENUSELECT:
            // One of the bar's own items, not the window menu Alt+Space opens
            // (which leaves the keyboard on the bar's window menu icon on its
            // way out) or a context menu.
            if (!keepMenu && lParam &&
                reinterpret_cast<HMENU>(lParam) == GetMenu(hwnd) &&
                HIWORD(wParam) != 0xFFFF && !(HIWORD(wParam) & MF_SYSMENU)) {
                ShowHiddenMenuBar(hwnd, true);
            }
            break;

        case WM_EXITMENULOOP:
            if (!keepMenu) {
                ShowHiddenMenuBar(hwnd, false);
            }
            break;

        case WM_NCHITTEST: {
            const LRESULT hit = DefSubclassProc(hwnd, uMsg, wParam, lParam);
            if (IsProbingAppCaption()) {
                return hit;
            }
            const LRESULT adjusted = ClassifyFramelessHit(hwnd, frame.id, hit, lParam, keepMenu);
            const auto source = adjusted != HTCAPTION ? CaptionSource::None :
                (hit == HTCAPTION ? CaptionSource::Window : CaptionSource::Mod);
            g_lastCaptionHit = {hwnd, lParam, source};
            g_lastCaptionHitId = frame.id;
            g_lastCaptionHitTime = GetTickCount();
            if (g_captionQuery && g_captionQuery->hwnd == hwnd && g_captionQuery->point == lParam) {
                g_captionQuery->source = source;
            }
            return adjusted;
        }

        case WM_WINDOWPOSCHANGED:
        case WM_STYLECHANGED:
        case WM_DPICHANGED:
        case WM_PARENTNOTIFY:
            InvalidateCaptionHit(hwnd);
            break;

        case WM_NCLBUTTONDBLCLK:
            if (wParam == HTCAPTION && !g_settings.topEdgeDragDoubleClick &&
                IsModTopEdgeDragPoint(hwnd, lParam)) {
                return 0;
            }
            break;

        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONUP: {
            if (wParam != HTCAPTION || !g_settings.topEdgeDrag) {
                break;
            }
            const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
            if ((style & WS_SYSMENU) && IsModTopEdgeDragPoint(hwnd, lParam)) {
                // DefWindowProc checks the original caption bounds.
                if (uMsg == WM_NCRBUTTONUP && g_settings.topEdgeDragSystemMenu) {
                    ShowTopEdgeSystemMenu(hwnd, lParam, frame.id);
                }
                return 0;
            }
            break;
        }

        case WM_SETCURSOR: {
            if (g_settings.topEdgeDrag && g_settings.topEdgeDragCursor &&
                reinterpret_cast<HWND>(wParam) == hwnd &&
                LOWORD(lParam) == HTCAPTION && HIWORD(lParam) != 0) {
                POINT pt{};
                if (GetCursorPos(&pt) &&
                    IsModTopEdgeDragPoint(hwnd, MAKELPARAM(pt.x, pt.y))) {
                    SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
                    return TRUE;
                }
            }
            break;
        }

        case WM_NCMOUSEMOVE:
            if (wParam == HTCAPTION && g_settings.topEdgeDrag &&
                g_settings.topEdgeDragCursor && IsModTopEdgeDragPoint(hwnd, lParam)) {
                // Some custom title bars choose a cursor again on mouse move.
                const auto result = DefSubclassProc(hwnd, uMsg, wParam, lParam);
                const auto move = LoadCursorW(nullptr, IDC_SIZEALL);
                if (move && FramelessWindowId(hwnd) == frame.id && !g_uninitializing &&
                    GetCursor() != move) {
                    SetCursor(move);
                }
                return result;
            }
            break;

        case WM_NCDESTROY: {
            RemoveWindowSubclass(hwnd, FramelessSubclassProc, uIdSubclass);
            {
                std::lock_guard lock(g_windowsMutex);
                g_windows.erase(hwnd);
            }
            if (GetPropW(hwnd, kManagedFrameProperty) == ManagedFrameMarker()) {
                RemovePropW(hwnd, kManagedFrameProperty);
            }
            DismissCaptionPanel(hwnd);
            RemoveEdgeChildren(hwnd);
            break;
        }

        default:
            if (uMsg == g_msgFrameless) {
                // Sent (not posted) requests, e.g. the restore on unload.
                HandleFramelessRequest(hwnd, wParam);
                return 0;
            }
            break;
    }

    return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

static void SetManagedFrameStyle(HWND hwnd, ULONGLONG id, LONG_PTR style) {
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.id != id) {
            return;
        }
        it->second.changingMenuStyle = true;
    }
    // WM_STYLECHANGING can run application code before the style is stored.
    // Complete a reentrant restore afterwards so this write cannot undo it.
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    bool restore;
    bool reconcile;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.id != id) {
            return;
        }
        it->second.changingMenuStyle = false;
        restore = std::exchange(it->second.restoreAfterStyleChange, false);
        reconcile = std::exchange(it->second.reconcileAfterStyleChange, false);
    }
    if (restore) {
        RestoreFrame(hwnd);
    } else if (reconcile) {
        ReconcileFramelessLayout(hwnd);
    }
}

bool MakeFrameless(HWND hwnd, bool autoHidden) {
    if (!IsFrameWindow(hwnd) || !CanInstallWindowSubclass(hwnd) ||
        GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        ModLog(L"Window %p is not eligible", hwnd);
        return false;
    }

    // A classic menu bar lives in the non-client area right below the
    // caption, laid out by the system from the title bar metrics. It can't
    // be kept there once the caption is gone, so either hide it along with
    // the title bar or fall back to plain WS_CAPTION removal.
    DWORD removedStyle = 0;
    bool keepMenu = false;
    const FrameSize before = FloatingFrameSize(hwnd);
    if (GetMenu(hwnd)) {
        switch (g_settings.menuBarMode) {
            case MenuBarMode::Skip:
                ModLog(L"Window %p has a menu bar, skipping", hwnd);
                return false;
            case MenuBarMode::KeepMenu:
                // WS_CAPTION is WS_BORDER | WS_DLGFRAME; dropping only
                // WS_DLGFRAME removes the title bar but keeps the frame
                // metrics (and thus the client edges) unchanged.
                removedStyle =
                    (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_DLGFRAME;
                keepMenu = true;
                break;
            case MenuBarMode::Hide:
                break;
        }
    }

    ULONGLONG id;
    {
        std::lock_guard admission(g_registrationMutex);
        if (g_uninitializing) {
            return false;
        }
        std::lock_guard lock(g_windowsMutex);
        if (g_windows.contains(hwnd) || GetPropW(hwnd, kManagedFrameProperty) ||
            !SetPropW(hwnd, kManagedFrameProperty, ManagedFrameMarker())) {
            return false;
        }
        if (!TryInstallWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId, 0)) {
            RemovePropW(hwnd, kManagedFrameProperty);
            return false;
        }
        FramelessState state;
        state.id = id = ++g_nextFramelessWindowId;
        state.autoHidden = autoHidden;
        state.keepMenu = keepMenu;
        state.removedStyle = removedStyle;
        g_windows[hwnd] = state;
    }

    EnumChildWindows(hwnd, TrackFramelessEdgeChildProc, 0);

    if (removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetManagedFrameStyle(hwnd, id, style & ~(LONG_PTR)removedStyle);
    }

    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    RefreshBorderColor(hwnd);
    ApplyCorners(hwnd);
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    RefreshManagedFrame(hwnd, id, before);
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    ModLog(L"Title bar hidden for %p", hwnd);
    return true;
}

void RestoreFrame(HWND hwnd) {
    FramelessState state;
    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        auto it = g_windows.find(hwnd);
        if (it == g_windows.end()) {
            return;
        }
        if (it->second.changingMenuStyle) {
            it->second.restoreAfterStyleChange = true;
            return;
        }
        state = it->second;
        g_windows.erase(it);
    }

    // A fade still running would write a color over the default restored below.
    CancelBorderFade(hwnd);
    RemoveEdgeChildren(hwnd);
    RemoveWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId);
    DismissCaptionPanel(hwnd);
    if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
        return;
    }
    if (state.removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style | state.removedStyle);
        if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
            return;
        }
    }
    DWM_WINDOW_CORNER_PREFERENCE currentCorners{};
    if (state.corners.applied != DWMWCP_DEFAULT &&
        ReadWindowCorners(hwnd, &currentCorners) && currentCorners == state.corners.applied) {
        WriteWindowCorners(hwnd, state.corners.original);
    }
    RefreshBorderColor(hwnd);
    if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
        return;
    }
    const FrameSize size = FloatingFrameSize(hwnd);
    if (size.dpi) {
        SetFrameHeight(hwnd, size.window,
                       -MulDiv(state.heightCompensation, size.dpi, state.compensationDpi));
    } else {
        RefreshFrame(hwnd);
    }
    if (GetPropW(hwnd, kManagedFrameProperty) == ManagedFrameMarker()) {
        RemovePropW(hwnd, kManagedFrameProperty);
    }
    if (!g_uninitializing) {
        ModLog(L"Title bar restored for %p", hwnd);
    }
}

void ReconcileFramelessLayout(HWND hwnd) {
    if (g_uninitializing || GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        return;
    }
    const bool hasMenu = GetMenu(hwnd) != nullptr;
    const MenuBarMode mode = g_settings.menuBarMode;
    if (hasMenu && mode == MenuBarMode::Skip) {
        RestoreFrame(hwnd);
        return;
    }
    const bool keepMenu = hasMenu && mode == MenuBarMode::KeepMenu;
    const auto style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const FrameSize before = FloatingFrameSize(hwnd);
    DWORD restoreStyle;
    DWORD removeStyle;
    ULONGLONG id;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end()) {
            return;
        }
        auto& state = it->second;
        if (state.changingMenuStyle) {
            state.reconcileAfterStyleChange = true;
            return;
        }
        id = state.id;
        restoreStyle = state.removedStyle;
        if (state.keepMenu != keepMenu) {
            state.keepMenu = keepMenu;
            state.removedStyle = keepMenu ? (DWORD)style & WS_DLGFRAME : 0;
            state.menuBarShown = false;
        }
        removeStyle = state.removedStyle;
    }
    InvalidateCaptionHit(hwnd);
    const LONG_PTR nextStyle = (style | static_cast<LONG_PTR>(restoreStyle)) &
                               ~static_cast<LONG_PTR>(removeStyle);
    if (nextStyle != style) {
        SetManagedFrameStyle(hwnd, id, nextStyle);
    }
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }
    RefreshManagedFrame(hwnd, id, before);
    if (FramelessWindowId(hwnd) == id && !g_uninitializing) {
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
}

void HandleFramelessRequest(HWND hwnd, WPARAM action) {
    if (action == kActionRefreshLayout) {
        ReconcileFramelessLayout(hwnd);
        return;
    }
    if (action == kActionRestoreAutoHidden) {
        bool autoHidden;
        {
            std::lock_guard lock(g_windowsMutex);
            const auto it = g_windows.find(hwnd);
            autoHidden = it != g_windows.end() && it->second.autoHidden;
        }
        if (autoHidden && !g_settings.hideByDefault && !g_uninitializing) {
            RestoreFrame(hwnd);
        }
        return;
    }

    bool autoHide = action == kActionAutoHide;
    if (autoHide) {
        // Re-check now that the window is done being created. A window that
        // never becomes visible is left alone: toolkits create throwaway
        // top-level windows during start-up (to probe for a pixel format, for
        // instance) and touching those can break the app's initialization.
        if (!IsWindowVisible(hwnd) || !CanAutomaticallyHide(hwnd)) {
            return;
        }
        action = kActionHide;
    }

    bool frameless = IsFrameless(hwnd);
    if (action == kActionToggle) {
        action = frameless ? kActionShow : kActionHide;
    }
    if (action == kActionHide && !frameless) {
        if (g_uninitializing) {
            return;  // the title bars are being put back, not taken away
        }
        MakeFrameless(hwnd, autoHide);
    } else if (action == kActionShow && frameless) {
        if (g_settings.hideByDefault && !g_uninitializing) {
            std::lock_guard lock(g_windowsMutex);
            g_manuallyShownWindows.insert(hwnd);
        }
        RestoreFrame(hwnd);
    }
}

// Asks the window (on its own thread, possibly in another process that also
// runs this mod) to hide/restore its title bar.
void RequestFrameless(HWND hwnd, WPARAM action) {
    if (!hwnd) {
        return;
    }
    if (!PostMessageW(hwnd, g_msgFrameless, action, 0)) {
        ModLog(L"PostMessage to %p failed (%u)", hwnd, GetLastError());
    }
}

BOOL CALLBACK AutoHideEnumProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == (DWORD)lParam && IsWindowVisible(hwnd) && CanAutomaticallyHide(hwnd)) {
        RequestFrameless(hwnd, kActionAutoHide);
    }
    return TRUE;
}

void AutoHideExistingWindows() {
    EnumWindows(AutoHideEnumProc, (LPARAM)GetCurrentProcessId());
}

// Reconcile windows that may have stopped matching the automatic policy.
void RestoreAutoHiddenWindows() {
    for (HWND hwnd : SnapshotFramelessWindows(/*autoHiddenOnly=*/true)) {
        RequestFrameless(hwnd, kActionRestoreAutoHidden);
    }
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/hotkey.cpp
////////////////////////////////////////////////////////////////////////////////
// The keyboard bindings act on the focused window.

thread_local std::bitset<256> g_takenWindowKeys;

static WindowShortcut FindKeyboardWindowShortcut(UINT vk, bool now) {
    if (IsMouseButtonVk(vk)) {
        return {};
    }
    Hotkey titleBar = g_settings.hotkey;
    if (MatchesShortcut(titleBar, vk, now)) {
        return {titleBar, WindowAction::ToggleTitleBar};
    }
    return FindWindowShortcut(vk, now);
}

bool HandleHotkey(const MSG* msg) {
    UINT vk = (UINT)msg->wParam;
    if (vk >= g_takenWindowKeys.size()) {
        return false;
    }
    if (msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP) {
        bool taken = g_takenWindowKeys.test(vk);
        g_takenWindowKeys.reset(vk);
        return taken;
    }
    if (msg->lParam & (1 << 30)) {
        return g_takenWindowKeys.test(vk);  // auto-repeat
    }
    g_takenWindowKeys.reset(vk);
    if (g_uninitializing) {
        return false;
    }
    const WindowShortcut shortcut = FindKeyboardWindowShortcut(vk, false);
    HWND target = GetAncestor(msg->hwnd ? msg->hwnd : GetForegroundWindow(), GA_ROOT);
    if (!CanTakeAction(target, shortcut.action)) {
        return false;
    }

    ModLog(L"Shortcut key on %p", target);
    ArmWinMask(shortcut.hotkey.win, shortcut.hotkey.alt);
    g_takenWindowKeys.set(vk);
    RequestWindowAction(target, shortcut.action);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The same bindings, before Windows sees them
//
// Windows takes the keys of its own shortcuts - Win+W, Win+E... - before any
// window gets them, so a binding on one of those never reaches HandleHotkey.
// The keyboard thread's hook (keyboard.cpp) sees every key first and hands
// it here. A key it takes never reaches a window, so nothing is done
// twice, and HandleHotkey keeps working where there is no such hook.

// Tracks repeats and releases of consumed presses on the server thread.
std::bitset<256> g_takenKeys;

// Returns true if the key is to be swallowed.
bool HandleBindingKey(UINT vk, bool down) {
    if (vk >= g_takenKeys.size()) {
        return false;
    }
    if (!down) {
        bool taken = g_takenKeys.test(vk);
        g_takenKeys.reset(vk);
        return taken;
    }
    if (g_takenKeys.test(vk)) {
        return true;  // auto-repeat of a key that was taken
    }

    const WindowShortcut shortcut = FindKeyboardWindowShortcut(vk, true);
    if (g_uninitializing || shortcut.action == WindowAction::None) {
        return false;
    }
    // Taken even with nothing to act on - the desktop, the taskbar: a binding
    // is the user's, and Windows' own shortcut on the same keys doesn't come
    // back just because no window is in front.
    HWND target = GetAncestor(GetForegroundWindow(), GA_ROOT);
    g_takenKeys.set(vk);
    // Win or Alt would otherwise count as tapped on their own when they come
    // up, the key between them having been taken: Start would open, or the
    // window's menu.
    if (shortcut.hotkey.win || shortcut.hotkey.alt) {
        MaskModifierTap();
    }
    if (CanTakeAction(target, shortcut.action)) {
        ModLog(L"Shortcut key on %p (keyboard hook)", target);
        RequestWindowAction(target, shortcut.action);
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/keyboard.cpp
////////////////////////////////////////////////////////////////////////////////
// The mod's keyboard thread: a thread of its own with a low-level keyboard
// hook, for two things - keeping the Start menu shut after a Win + mouse
// gesture (the mask, below), and seeing the key bindings before Windows'
// own shortcuts do (hotkey.cpp).
//
// Windows opens the Start menu when the Win key is released and the last key
// pressed while it was held was the Win key itself (a lone Win tap). A mouse
// click doesn't count as a key, so after a Win + drag the release would open
// Start. Pressing another key marks the chord as "used", but only if it is the
// LAST key-down before the release - and because the user physically holds
// Win, it auto-repeats, so any mask sent at button-down is undone by the next
// Win auto-repeat. The reliable fix is to catch the physical Win key-up with a
// low-level keyboard hook, swallow it, and re-inject a masking key immediately
// followed by a fresh Win key-up (test/startmenu_probe.cpp tries the
// alternatives).
//
// Where that hook lives matters as much as what it does. Windows calls a
// low-level hook on the thread that installed it, and when that thread does
// not answer in time it goes on without it (test/mask_busy_probe.cpp):
//
//   * On a thread that is busy when Win comes up - an application taking a
//     window down, the taskbar rearranging its buttons after one has gone -
//     the release goes through and Start opens. The mask is still armed
//     afterwards, so it swallows the next Win press instead: the one that was
//     meant for Start.
//   * On the thread of a window that is being closed, the hook is simply gone
//     by then, together with the whole process when that was its last window.
//
// So the hook lives on a thread of the mod's own that does nothing else and is
// never busy, in the shell's process, which is never the one going away. A
// gesture anywhere asks that thread to arm through a message-only window. If
// no such window can be found - the shell is running an older copy of the mod,
// or there is no shell - the process starts a thread of its own for it. And
// the thread watches the Win key itself: a mask whose press is over comes
// down, whether or not the release ever reached the hook.
//
// Wherever its keyboard hook stays, the thread runs a low-level mouse hook as
// well, for the presses no message hook gets to see (mouse.cpp).
//
// The same hook also sees the key bindings before Windows does, so that one
// can take over a shortcut of Windows' own, such as Win+W (hotkey.cpp). For
// that it stays in place for good in the shell. Keys typed into an elevated
// window don't reach it there - Windows keeps them from the hooks of the
// processes below - so an elevated process with windows runs a server of its
// own as well, whose hook is in place while one of its windows is in front:
// never more than one of those at a time.

std::atomic<bool> g_winMaskArmed{false};

constexpr WCHAR kKeyboardServerClass[] = L"HyprlandWindowsKeyboard_" WH_MOD_ID;
constexpr UINT kMaskArm = WM_APP + 1;  // posted to the server: arm for this press
// Posted to the server: a mask in an elevated process has had the release.
constexpr UINT kMaskStandDown = WM_APP + 2;
constexpr UINT kMaskPollMs = 30;
constexpr UINT_PTR kMaskTimerId = 1;
constexpr DWORD kServerStartWaitMs = 2000;

// This process's own server, if it runs one. Guarded by g_serverMutex.
std::mutex g_serverMutex;
HWND g_keyboardServer;
DWORD g_serverThreadId;

// Only ever touched on the server thread.
HHOOK g_keyboardHook;
HHOOK g_mouseHook;
// The hook stays even with no mask armed: in the shell, and in an elevated
// process while one of its windows is in front.
bool g_keepKeyboardHook;
HWINEVENTHOOK g_foregroundHook;

bool WinKeyDown() {
    return ((GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000) !=
           0;
}

// Which keys the armed mask is for. Alt has a lone tap of its own to keep
// from happening, when it is the modifier: the window's menu, or the access
// keys of a XAML app. Only ever touched on the server thread.
bool g_maskWin, g_maskAlt;
constexpr WPARAM kMaskForWin = 1, kMaskForAlt = 2;

HWND FindKeyboardServer();

// A key pressed while an elevated window is in front is never seen down by
// the processes below it, not even once that window is gone: an elevated
// process arming the shell's mask says the keys are down (kMaskOnWord), and
// the mask takes its word for it - until a release has been masked, here or
// there, or for no longer than a press is ever held.
constexpr WPARAM kMaskOnWord = 4;
constexpr DWORD kMaskOnWordMaxMs = 10000;
bool g_maskOnWord;
DWORD g_maskOnWordSince;

bool AltKeyDown() {
    return (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
}

// A modifier held through a drag repeats, and every repeat in the window's
// queue keeps the mouse moves on either side of it from merging into one: a
// window slow to resize then takes a step for every move the mouse made, and
// catches up long after it has stopped. Nothing does anything with a repeated
// modifier, so the repeats of the ones a drag is done with go while a move or
// size loop runs in the window in front. A repeat is a press of a key that is
// down already - this hook is called before Windows has taken the press in.
bool IsDragKey(DWORD vk) {
    UINT keepAspect = g_settings.keepAspectVk;
    UINT snap = g_settings.snapModifierVk;
    switch (vk) {
        case VK_LWIN:
        case VK_RWIN:
            return g_settings.dragModifier == DragModifier::Win ||
                   g_settings.leftResize;
        case VK_LMENU:
        case VK_RMENU:
            return g_settings.dragModifier == DragModifier::Alt ||
                   g_settings.leftResize || keepAspect == VK_MENU ||
                   snap == VK_MENU;
        case VK_LCONTROL:
        case VK_RCONTROL:
            return keepAspect == VK_CONTROL || snap == VK_CONTROL;
        case VK_LSHIFT:
        case VK_RSHIFT:
            return keepAspect == VK_SHIFT || snap == VK_SHIFT;
    }
    return false;
}

// The window of the move or size loop running in the window in front, if one
// is.
HWND ForegroundMoveSizeWindow() {
    GUITHREADINFO gui{sizeof(gui)};
    HWND front = GetForegroundWindow();
    if (!front ||
        !GetGUIThreadInfo(GetWindowThreadProcessId(front, nullptr), &gui) ||
        !(gui.flags & GUI_INMOVESIZE)) {
        return nullptr;
    }
    return gui.hwndMoveSize;
}

bool IsModifierRepeatDuringDrag(DWORD vk) {
    return IsDragKey(vk) && (GetAsyncKeyState(vk) & 0x8000) &&
           ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) &
            0x8000) &&
           ForegroundMoveSizeWindow();
}

// Esc with Alt held is Alt+Esc to Windows - the window sent to the back and
// the next one brought forward - well before a drag gets to see it as the Esc
// that cancels it. A drag with Alt as the modifier holds Alt, and so does a
// resize with Win + Alt. So while a move or size loop runs in the window in
// front with Alt held, the Esc goes to the loop itself, as a plain one, and
// its release goes nowhere. Only ever touched on the server thread.
bool g_escForLoop;

bool HandleEscInAltDrag(bool keyUp) {
    if (keyUp) {
        return std::exchange(g_escForLoop, false);
    }
    if (!AltKeyDown()) {
        return false;
    }
    HWND loop = ForegroundMoveSizeWindow();
    if (!loop || !PostMessageW(loop, WM_KEYDOWN, VK_ESCAPE, 1)) {
        return false;
    }
    g_escForLoop = true;
    return true;
}

LRESULT CALLBACK LowLevelKeyboardProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    if (code != HC_ACTION || g_uninitializing) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    auto* info = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
    bool keyUp = wParam == WM_KEYUP || wParam == WM_SYSKEYUP;
    bool ours = info->dwExtraInfo == kInjectedMarker;
    if (!ours && !keyUp && IsModifierRepeatDuringDrag(info->vkCode)) {
        return 1;
    }
    if (!ours && info->vkCode == VK_ESCAPE && HandleEscInAltDrag(keyUp)) {
        return 1;
    }
    if (!ours && !keyUp) {
        BringDesktopForwardForKey(info->vkCode);
    }
    if (!ours && HandleBindingKey(info->vkCode, !keyUp)) {
        return 1;
    }
    bool isWin = info->vkCode == VK_LWIN || info->vkCode == VK_RWIN;
    bool isModifier = g_settings.dragModifier == DragModifier::Win
                          ? isWin
                          : info->vkCode == VK_LMENU || info->vkCode == VK_RMENU;
    if (keyUp && isModifier) {
        EndWheelTurn();  // the next turn is for the window it starts over
    }
    bool isAlt = info->vkCode == VK_LMENU || info->vkCode == VK_RMENU ||
                 info->vkCode == VK_MENU;
    if (g_winMaskArmed && keyUp &&
        ((isWin && g_maskWin) || (isAlt && g_maskAlt))) {
        // An injected release is another mask's - armed in some other
        // process for the same press - that got to it first. Standing down
        // with it, rather than staying armed, keeps this one from eating the
        // next tap.
        (isWin ? g_maskWin : g_maskAlt) = false;
        g_winMaskArmed = g_maskWin || g_maskAlt;
        if (!ours) {
            INPUT input[3]{};
            input[0].type = INPUT_KEYBOARD;
            input[0].ki.wVk = kMaskVk;
            input[0].ki.dwExtraInfo = kInjectedMarker;
            input[1] = input[0];
            input[1].ki.dwFlags = KEYEVENTF_KEYUP;
            input[2].type = INPUT_KEYBOARD;
            input[2].ki.wVk = (WORD)info->vkCode;
            input[2].ki.dwFlags = KEYEVENTF_KEYUP;
            input[2].ki.dwExtraInfo = kInjectedMarker;
            const UINT inserted = SendInput(ARRAYSIZE(input), input, sizeof(INPUT));
            if (inserted == ARRAYSIZE(input)) {
                // The shell's mask never sees the physical release on this path.
                if (IsElevatedProcess()) {
                    HWND shell = FindKeyboardServer();
                    if (shell && shell != g_keyboardServer) {
                        PostMessageW(shell, kMaskStandDown,
                                     isWin ? kMaskForWin : kMaskForAlt, 0);
                    }
                }
                return 1;
            }
            if (inserted == 1) {
                SendInput(1, &input[1], sizeof(INPUT));  // release the masking key
            }
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

////////////////////////////////////////////////////////////////////////////////
// The server thread

// In place while there is a mask armed or a reason to keep it, and not a
// moment longer.
void UpdateKeyboardHook() {
    // Composition detection can inspect windows. Keep it outside the short
    // admission section shared with teardown.
    const bool mouseWanted =
        !g_uninitializing &&
        (g_keepKeyboardHook ||
         (IsElevatedProcess() && HasCompositionContentWindow()));
    std::lock_guard admission(g_registrationMutex);
    bool wanted = !g_uninitializing && (g_keepKeyboardHook || g_winMaskArmed);
    if (wanted && !g_keyboardHook) {
        // A low-level hook procedure is called in the thread that installed
        // it, so no module handle is needed.
        g_keyboardHook =
            SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, nullptr, 0);
        if (!g_keyboardHook) {
            ModLog(L"WH_KEYBOARD_LL hook failed (%u)", GetLastError());
        }
    } else if (!wanted && g_keyboardHook) {
        UnhookWindowsHookEx(g_keyboardHook);
        g_keyboardHook = nullptr;
    }

    // And the mouse hook (mouse.cpp) where the keyboard one stays for good:
    // the shell, and an elevated process while a window of its own is in
    // front - the presses on its windows are kept from the shell's hook. One
    // with content the message hook cannot see keeps it in the background
    // too, so that a press there finds it. Not every elevated process at all
    // times: each low-level hook is a stop every move of the mouse makes.
    const bool keepMouse = !g_uninitializing && mouseWanted;
    if (keepMouse && !g_mouseHook) {
        g_mouseHook =
            SetWindowsHookExW(WH_MOUSE_LL, LowLevelMouseProc, nullptr, 0);
        if (!g_mouseHook) {
            ModLog(L"WH_MOUSE_LL hook failed (%u)", GetLastError());
        }
    } else if (!keepMouse && g_mouseHook && !g_uninitializing) {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = nullptr;
    }
}

void DisarmMask(HWND hwnd) {
    g_winMaskArmed = false;
    g_maskWin = g_maskAlt = false;
    g_maskOnWord = false;
    KillTimer(hwnd, kMaskTimerId);
    UpdateKeyboardHook();
}

void ArmMask(HWND hwnd, WPARAM keys) {
    // A press that is already over gets none: a mask armed for it now would
    // be left for the next one.
    bool onWord = (keys & kMaskOnWord) != 0;
    g_maskWin |= (keys & kMaskForWin) && (onWord || WinKeyDown());
    g_maskAlt |= (keys & kMaskForAlt) && (onWord || AltKeyDown());
    if (g_uninitializing || !(g_maskWin || g_maskAlt)) {
        g_maskWin = g_maskAlt = false;
        return;
    }
    if (onWord) {
        g_maskOnWord = true;
        g_maskOnWordSince = GetTickCount();
    }
    g_winMaskArmed = true;
    UpdateKeyboardHook();
    if (!g_keyboardHook) {
        g_winMaskArmed = false;
        return;
    }
    SetTimer(hwnd, kMaskTimerId, kMaskPollMs, nullptr);
}

// What the mask sends ahead of a release, sent by itself: for a key binding
// the hook took, whose Win or Alt is then no lone tap.
void MaskModifierTap() {
    INPUT input[2]{};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = kMaskVk;
    input[0].ki.dwExtraInfo = kInjectedMarker;
    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(ARRAYSIZE(input), input, sizeof(INPUT));
}

// An elevated process keeps the hook while a window of its own is in front,
// which is when the shell's hook is blind.
void FollowForeground(HWND foreground) {
    DWORD pid = 0;
    GetWindowThreadProcessId(foreground, &pid);
    g_keepKeyboardHook = pid == GetCurrentProcessId();
    UpdateKeyboardHook();
}

void CALLBACK OnForegroundChanged(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG,
                                  DWORD, DWORD) {
    FollowForeground(hwnd);
}

LRESULT CALLBACK KeyboardServerProc(HWND hwnd, UINT msg, WPARAM wParam,
                                LPARAM lParam) {
    switch (msg) {
        case kMaskArm:
            ArmMask(hwnd, wParam);
            return 0;
        case WM_TIMER:
            // The hook takes the mask down when it masks a release. A release
            // can also go by without reaching it at all, and a mask that
            // outlived its press would swallow the next one - so the key being
            // up is what ends it - or, armed on an elevated process's word, a
            // release masked there, or the longest a press is ever held.
            if (g_maskOnWord &&
                GetTickCount() - g_maskOnWordSince > kMaskOnWordMaxMs) {
                g_maskOnWord = false;
            }
            g_maskWin = g_maskWin && (g_maskOnWord || WinKeyDown());
            g_maskAlt = g_maskAlt && (g_maskOnWord || AltKeyDown());
            if (!g_winMaskArmed || !(g_maskWin || g_maskAlt)) {
                DisarmMask(hwnd);
            }
            return 0;
        case kMaskStandDown:
            if (g_maskOnWord) {
                g_maskWin = g_maskWin && !(wParam & kMaskForWin);
                g_maskAlt = g_maskAlt && !(wParam & kMaskForAlt);
                if (!(g_maskWin || g_maskAlt)) {
                    DisarmMask(hwnd);
                }
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HINSTANCE ThisModule() {
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&KeyboardServerProc), &module);
    return module;
}

DWORD WINAPI KeyboardServerThread(LPVOID param) {
    // The queue first. The shutdown posts WM_QUIT here, and a post to a thread
    // that has no queue yet is lost: the loop below would wait for good.
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);

    HANDLE ready = param;
    // Registered against this image rather than the process: two copies of
    // the mod can be loaded side by side while one replaces the other, and a
    // window of this one must never end up running the other's procedure,
    // which goes away when that copy does. The class name is the same for
    // both, which is what lets a gesture find whichever server is up.
    HINSTANCE instance = ThisModule();
    WNDCLASSW wc{};
    wc.lpfnWndProc = KeyboardServerProc;
    wc.hInstance = instance;
    wc.lpszClassName = kKeyboardServerClass;
    ATOM windowClass = 0;
    {
        std::lock_guard admission(g_registrationMutex);
        if (!g_uninitializing) {
            windowClass = RegisterClassW(&wc);
        }
    }
    HWND hwnd = windowClass ? CreateWindowExW(0, MAKEINTATOM(windowClass),
        nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance, nullptr) : nullptr;
    if (hwnd) {
        // Gestures in processes of any integrity level ask for a mask here.
        ChangeWindowMessageFilterEx(hwnd, kMaskArm, MSGFLT_ALLOW, nullptr);
        ChangeWindowMessageFilterEx(hwnd, kMaskStandDown, MSGFLT_ALLOW,
                                    nullptr);
    }
    {
        std::lock_guard<std::mutex> lock(g_serverMutex);
        g_keyboardServer = hwnd;
    }
    SetEvent(ready);
    CloseHandle(ready);

    if (hwnd) {
        if (IsShellProcess()) {
            g_keepKeyboardHook = true;
            UpdateKeyboardHook();
        } else if (IsElevatedProcess()) {
            // Only the foreground changing, delivered to this thread's queue:
            // Windows does not wait for it, and nothing else comes of it.
            {
                std::lock_guard admission(g_registrationMutex);
                if (!g_uninitializing) {
                    g_foregroundHook = SetWinEventHook(
                        EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                        OnForegroundChanged, 0, 0, WINEVENT_OUTOFCONTEXT);
                }
            }
            FollowForeground(GetForegroundWindow());
        }
        // A shutdown from before the queue was there is seen here instead: it
        // sets the flag before it posts.
        while (!g_uninitializing && GetMessageW(&msg, nullptr, 0, 0) > 0) {
            DispatchMessageW(&msg);
        }
        if (g_foregroundHook) {
            UnhookWinEvent(g_foregroundHook);
            g_foregroundHook = nullptr;
        }
        // Process already-sent mouse notifications before draining releases.
        // The hook continues to observe forwarded buttons while shutting down.
        if (g_mouseHook) {
            PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE);
        }
        FlushLateMouseReleases();
        g_keepKeyboardHook = false;
        DisarmMask(hwnd);
        if (g_mouseHook) {
            UnhookWindowsHookEx(g_mouseHook);
            g_mouseHook = nullptr;
        }
        DestroyWindow(hwnd);
    }
    // The class's procedure is in this image, so it has to go with it.
    if (windowClass) {
        UnregisterClassW(MAKEINTATOM(windowClass), instance);
    }
    {
        std::lock_guard<std::mutex> lock(g_serverMutex);
        g_keyboardServer = nullptr;
        g_serverThreadId = 0;
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// This process's server, started if it is not running yet. Waits for its
// window, since the caller is about to post to it.
HWND StartServer() {
    std::unique_lock<std::mutex> lock(g_serverMutex);
    if (g_keyboardServer || g_serverThreadId || g_uninitializing) {
        return g_keyboardServer;  // up, or on its way up
    }
    HANDLE workerReady = nullptr;
    HANDLE ready = CreateModReadyEvent(&workerReady);
    if (!ready) {
        return nullptr;
    }
    if (!StartModThread(KeyboardServerThread, workerReady, &g_serverThreadId)) {
        CloseHandle(workerReady);
        CloseHandle(ready);
        return nullptr;
    }
    // The thread takes the lock to publish its window, so it is let go of
    // while waiting.
    lock.unlock();
    const DWORD wait = WaitForSingleObject(ready, kServerStartWaitMs);
    const DWORD error = wait == WAIT_FAILED ? GetLastError() : ERROR_SUCCESS;
    CloseHandle(ready);
    if (wait == WAIT_TIMEOUT) {
        ModLog(L"Keyboard server startup timed out");
        return nullptr;
    }
    if (wait != WAIT_OBJECT_0) {
        ModLog(L"Keyboard server readiness wait failed (%u)", error);
        return nullptr;
    }
    lock.lock();
    return g_keyboardServer;
}

// The server that should take this press: the one in the shell's own process
// when there is one. Explorer can run a second process for folder windows,
// and that one goes away with them.
HWND FindKeyboardServer() {
    DWORD shellPid = 0;
    if (HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr)) {
        GetWindowThreadProcessId(tray, &shellPid);
    }
    HWND any = nullptr;
    HWND found = nullptr;
    while ((found = FindWindowExW(HWND_MESSAGE, found, kKeyboardServerClass,
                                  nullptr))) {
        DWORD pid = 0;
        GetWindowThreadProcessId(found, &pid);
        if (shellPid && pid == shellPid) {
            return found;
        }
        if (!any) {
            any = found;
        }
    }
    return any;
}

// The shell's own Explorer. With folder windows in a separate process, other
// copies of explorer.exe run them, and those must not take the shell's part: a
// second permanent keyboard hook, and hotkeys only the shell gets. The shell's
// copy is the one that owns the shell window, or the one starting up before
// there is any, as after an Explorer restart. Decided once, because that
// window comes and goes with the shell.
bool IsShellProcess() {
    static const bool shell = [] {
        if (_wcsicmp(ThisProgramName().c_str(), L"explorer.exe") != 0) {
            return false;
        }
        HWND shellWindow = GetShellWindow();
        DWORD owner = 0;
        return !shellWindow ||
               (GetWindowThreadProcessId(shellWindow, &owner) &&
                owner == GetCurrentProcessId());
    }();
    return shell;
}

BOOL CALLBACK FindOwnWindowProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId()) {
        *reinterpret_cast<bool*>(lParam) = true;
        return FALSE;
    }
    return TRUE;
}

// Called from Wh_ModAfterInit: the shell has its server up from the start, so
// that it is there to be found before anybody needs it, and its hook sees the
// key bindings. So does an elevated process that has windows already.
void StartKeyboardServer() {
    bool hasWindows = false;
    if (!IsShellProcess() && IsElevatedProcess()) {
        EnumWindows(FindOwnWindowProc, (LPARAM)&hasWindows);
    }
    if (IsShellProcess() || hasWindows) {
        StartServer();
    }
}

// Called for every top-level window a process creates: the one that gives an
// elevated process a window to follow. Processes without one - services and
// the like - never run a server at all.
void StartKeyboardServerForWindow() {
    if (IsElevatedProcess()) {
        StartServer();
    }
}

bool IsElevatedProcess() {
    static const bool elevated = [] {
        HANDLE token;
        if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
            return false;
        }
        TOKEN_ELEVATION elevation{};
        DWORD len = 0;
        bool result = GetTokenInformation(token, TokenElevation, &elevation,
                                          sizeof(elevation), &len) &&
                      elevation.TokenIsElevated;
        CloseHandle(token);
        return result;
    }();
    return elevated;
}

// Called by whatever just consumed a Win + mouse gesture; `usingWin` and
// `usingAlt` are that gesture's own answer to which of the keys are part of
// it, because the modifier is not the same setting for every one of them.
void ArmWinMask(bool usingWin, bool usingAlt) {
    WPARAM keys = (usingWin && WinKeyDown() ? kMaskForWin : 0) |
                  (usingAlt && AltKeyDown() ? kMaskForAlt : 0);
    if (!keys || g_uninitializing) {
        return;
    }
    HWND server = FindKeyboardServer();
    if (!server) {
        server = StartServer();
    }
    // Windows keeps the keys typed into an elevated window - Task Manager,
    // anything run as administrator - from the low-level hooks of the
    // processes below it, the shell's included. Such a process arms a mask
    // of its own as well, which sees them. The shell's is armed too, on this
    // process's word that the keys are down, since it cannot tell: if the
    // gesture closed the process's last window, the release goes to whatever
    // window comes forward next.
    HWND own = IsElevatedProcess() ? StartServer() : nullptr;
    WPARAM word = own && own != server ? kMaskOnWord : 0;
    if (!server || !PostMessageW(server, kMaskArm, keys | word, 0)) {
        ModLog(L"No Start menu mask to arm (%u)", GetLastError());
    }
    if (own && own != server) {
        PostMessageW(own, kMaskArm, keys, 0);
    }
}

// Tear the suppression down: this process's server, if it has one, and with
// it the hook it may still hold. The thread keeps a reference on the image
// until it is out, which Wh_ModUninit waits for.
void ShutdownKeyboardServer() {
    g_winMaskArmed = false;
    std::lock_guard<std::mutex> lock(g_serverMutex);
    if (g_serverThreadId) {
        PostThreadMessageW(g_serverThreadId, WM_QUIT, 0, 0);
    }
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/desktops.cpp
////////////////////////////////////////////////////////////////////////////////
// Win+Tab through the virtual desktops, the way Alt+Tab goes through windows:
// Win+Tab goes to the next desktop that has windows on it, Win+Shift+Tab to
// the previous one, round and round - at once, on every press. Task View, which
// Win+Tab opens otherwise, is on Win+Ctrl+Tab instead.
//
// It all happens in the shell, on a thread of the mod's own. Win+Tab is a
// hotkey the shell holds for Task View; the shell's thread it is posted to
// hands it over to this one instead (hooks.cpp), and this thread holds the
// other two. A hotkey reaches the shell whichever window is in front, one run
// as administrator included, and Windows keeps the Start menu shut after one.
//
// Switching at once takes the shell's own desktop manager, which Windows does
// not publish: its interface IDs and layout are known for the builds below
// (from VirtualDesktopAccessor) and change with new ones. Which one a build
// has is asked of the shell rather than worked out from the version. On a
// build none of them fits, Win+Tab is left to Windows.
//
// What the shell does after a switch is where the care goes. It brings forward
// the window last used on the desktop it went to, and whenever a window comes
// forward, it makes the desktop that window is on the current one. Both come a
// while later - a few hundred milliseconds, when the shell is busy, as it is
// right after a switch - and by then the next press may have gone on to
// another desktop: the shell then takes it back, and the desktops flicker back
// and forth. So while the presses come, the front is held by a window of the
// mod's own that belongs to no desktop: nothing is brought forward, and there
// is nothing to follow. The window on top of the desktop the presses ended on
// comes forward with the first key that is not for switching, or a while after
// the last one, and a press right after that waits for the shell to have taken
// it in.
//
// Task View and the Alt+Tab switcher are left alone while they are up: a
// Win+Tab then goes to Windows, which closes Task View for it. With no other
// desktop that has windows, Win+Tab goes to an empty one - made first, when
// there is only the one - the way Hyprland makes a workspace by going to it;
// or, as the settings may have it, opens Task View, as in Windows.

// Set by the desktop thread once the shell has said it has no desktop manager
// the mod knows.
std::atomic<bool> g_desktopSwitchUnsupported;

////////////////////////////////////////////////////////////////////////////////
// The desktops

const CLSID CLSID_ImmersiveShell = {
    0xC2F03A33, 0x21F5, 0x47FA, {0xB4, 0xBB, 0x15, 0x63, 0x62, 0xA2, 0xF2, 0x39}};
const CLSID CLSID_VirtualDesktopManagerInternal = {
    0xC5E0CDCA, 0x7B6E, 0x41B2, {0x9F, 0xC4, 0xD9, 0x39, 0x75, 0xCC, 0x46, 0x7B}};

// The builds whose desktop manager has GetCurrentDesktop, GetDesktops and
// SwitchDesktop in slots 6, 7 and 9, and a desktop with GetId in slot 4.
// CreateDesktop comes after SwitchDesktop, one further on where 24H2 has put
// SwitchDesktopAndMoveForegroundView in between. The Windows 11 21H2 and
// Server 2022 ones take a monitor as well, and are left to Windows.
struct DesktopManagerLayout {
    IID manager;
    IID desktop;
    int createSlot;
};
const DesktopManagerLayout kLayouts[] = {
    // Windows 11 24H2 and later
    {{0x53F5CA0B, 0x158F, 0x4124, {0x90, 0x0C, 0x05, 0x71, 0x58, 0x06, 0x0B, 0x27}},
     {0x3F07F4BE, 0xB107, 0x441A, {0xAF, 0x0F, 0x39, 0xD8, 0x25, 0x29, 0x07, 0x2C}},
     11},
    // Windows 11 22H2 and 23H2
    {{0xA3175F2D, 0x239C, 0x4BD2, {0x8A, 0xA0, 0xEE, 0xBA, 0x8B, 0x0B, 0x13, 0x8E}},
     {0x3F07F4BE, 0xB107, 0x441A, {0xAF, 0x0F, 0x39, 0xD8, 0x25, 0x29, 0x07, 0x2C}},
     10},
    // Windows 10
    {{0xF31574D6, 0xB682, 0x4CDC, {0xBD, 0x56, 0x18, 0x27, 0x86, 0x0A, 0xBE, 0xC6}},
     {0xFF72FFDD, 0xBE7E, 0x43FC, {0x9C, 0x03, 0xAD, 0x81, 0x68, 0x1E, 0x88, 0xE4}},
     10},
};
constexpr int kGetIdSlot = 4;
constexpr int kGetCurrentDesktopSlot = 6;
constexpr int kGetDesktopsSlot = 7;
constexpr int kSwitchDesktopSlot = 9;

template <typename Method>
Method Slot(void* object, int index) {
    return reinterpret_cast<Method>((*reinterpret_cast<void***>(object))[index]);
}

// Only touched on the desktop thread.
IVirtualDesktopManager* g_desktopManager;  // the public one
IUnknown* g_internalManager;
const DesktopManagerLayout* g_layout;

void ReleaseDesktopManagers() {
    if (g_internalManager) {
        g_internalManager->Release();
        g_internalManager = nullptr;
    }
    if (g_desktopManager) {
        g_desktopManager->Release();
        g_desktopManager = nullptr;
    }
    g_layout = nullptr;
}

bool ConnectDesktopManagers() {
    if (g_internalManager && g_desktopManager) {
        return true;
    }
    ReleaseDesktopManagers();
    CoCreateInstance(CLSID_VirtualDesktopManager, nullptr, CLSCTX_ALL,
                     IID_PPV_ARGS(&g_desktopManager));
    IServiceProvider* shell = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ImmersiveShell, nullptr, CLSCTX_ALL,
                                  IID_PPV_ARGS(&shell));
    if (FAILED(hr) || !g_desktopManager) {
        // The shell may still be starting up: tried again on the next press.
        ModLog(L"No immersive shell yet (0x%08X)", hr);
        ReleaseDesktopManagers();
        return false;
    }
    for (const DesktopManagerLayout& layout : kLayouts) {
        if (SUCCEEDED(shell->QueryService(CLSID_VirtualDesktopManagerInternal,
                                          layout.manager,
                                          (void**)&g_internalManager))) {
            g_layout = &layout;
            break;
        }
    }
    shell->Release();
    if (!g_layout) {
        ModLog(L"Unknown desktop manager: Win+Tab is left to Windows");
        g_desktopSwitchUnsupported = true;
        ReleaseDesktopManagers();
        return false;
    }
    return true;
}

GUID DesktopIdOf(IUnknown* desktop) {
    GUID id{};
    using GetId = HRESULT(STDMETHODCALLTYPE*)(void*, GUID*);
    Slot<GetId>(desktop, kGetIdSlot)(desktop, &id);
    return id;
}

struct Desktops {
    std::vector<GUID> ids;
    std::vector<IUnknown*> objects;
    GUID current{};
    ~Desktops() {
        for (IUnknown* object : objects) {
            object->Release();
        }
    }
};

bool ReadDesktops(Desktops* desktops) {
    using GetDesktops = HRESULT(STDMETHODCALLTYPE*)(void*, IObjectArray**);
    using GetCurrent = HRESULT(STDMETHODCALLTYPE*)(void*, IUnknown**);
    IObjectArray* array = nullptr;
    if (FAILED(Slot<GetDesktops>(g_internalManager, kGetDesktopsSlot)(
            g_internalManager, &array))) {
        return false;
    }
    UINT count = 0;
    array->GetCount(&count);
    for (UINT i = 0; i < count; i++) {
        IUnknown* desktop = nullptr;
        if (SUCCEEDED(array->GetAt(i, g_layout->desktop, (void**)&desktop))) {
            desktops->ids.push_back(DesktopIdOf(desktop));
            desktops->objects.push_back(desktop);
        }
    }
    array->Release();
    IUnknown* current = nullptr;
    if (FAILED(Slot<GetCurrent>(g_internalManager, kGetCurrentDesktopSlot)(
            g_internalManager, &current)) ||
        !current) {
        return false;
    }
    desktops->current = DesktopIdOf(current);
    current->Release();
    return !desktops->ids.empty();
}

// The desktops with a window of their own on them.
BOOL CALLBACK CollectDesktopProc(HWND hwnd, LPARAM lParam) {
    auto* withWindows = reinterpret_cast<std::vector<GUID>*>(lParam);
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) ||
        (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) ||
        !IsFrameWindow(hwnd)) {
        return TRUE;
    }
    // A window pinned to every desktop answers with an ID that is none of
    // theirs, and so counts for none of them.
    GUID desktop{};
    if (SUCCEEDED(g_desktopManager->GetWindowDesktopId(hwnd, &desktop)) &&
        desktop != GUID_NULL &&
        std::find(withWindows->begin(), withWindows->end(), desktop) ==
            withWindows->end()) {
        withWindows->push_back(desktop);
    }
    return TRUE;
}

// One of the shell's XAML views you work in - Task View, the Alt+Tab
// switcher - is up, or coming up. The shell makes the window when it opens one
// and destroys it once it has closed, so this holds for the closing animation
// as well; while it opens, the window is in front a moment before it is shown.
// The little one that shows a desktop's name after every switch is a view
// too, but one that never takes the focus, and it is not what this is about.
// They are looked for by class. EnumWindows passes over them altogether, and
// FindWindowEx over Task View once it is up, in front - so the window in front
// is asked first. Windows 10's are of a class of their own.
constexpr PCWSTR kShellViewClasses[] = {L"XamlExplorerHostIslandWindow",
                                        L"MultitaskingViewFrame"};

bool IsShellViewClass(HWND hwnd) {
    WCHAR cls[64];
    if (!hwnd || !GetClassNameW(hwnd, cls, ARRAYSIZE(cls))) {
        return false;
    }
    for (PCWSTR viewClass : kShellViewClasses) {
        if (_wcsicmp(cls, viewClass) == 0) {
            return true;
        }
    }
    return false;
}

bool ShellViewUp() {
    if (IsShellViewClass(GetForegroundWindow())) {
        return true;
    }
    for (PCWSTR viewClass : kShellViewClasses) {
        HWND view = nullptr;
        while ((view = FindWindowExW(nullptr, view, viewClass, nullptr))) {
            if (IsWindowVisible(view) &&
                !(GetWindowLongPtrW(view, GWL_EXSTYLE) & WS_EX_NOACTIVATE)) {
                return true;
            }
        }
    }
    return false;
}

////////////////////////////////////////////////////////////////////////////////
// The desktop thread, in the shell

// The window that holds the front while the presses come: a tool window,
// which no desktop has for its own, out of sight.
//
// The window on top of the desktop the presses ended on comes forward with the
// first key that is not for switching - before that key gets anywhere, so it
// goes to that window - or by itself once Win is up and this long has gone by
// since the last switch. Not sooner: a window that comes forward between two
// presses is one the shell may take the desktops back to.
constexpr DWORD kBringForwardAfterMs = 1000;
constexpr UINT kBringForwardPollMs = 15;
constexpr UINT_PTR kBringForwardTimer = 1;
// And a switch waits for the front to have stayed put this long: the shell
// takes in every window that comes forward a while later, and a switch made
// before it has is undone by it. While the mod holds the front, it stays put.
constexpr DWORD kQuietFrontMs = 200;
// A window that has just lost the front to the holder can take it back - File
// Explorer's do, at once, and not only theirs - so the holder is watched this
// long before a switch.
constexpr DWORD kHoldWatchMs = 50;
constexpr int kHoldAttempts = 3;

constexpr UINT kDesktopStepMessage = WM_APP + 2;      // wParam: +1 or -1
constexpr UINT kDesktopSettingsMessage = WM_APP + 3;  // the settings changed
constexpr int kPreviousHotkey = 1;                    // Win+Shift+Tab
constexpr int kTaskViewHotkey = 2;                    // Win+Ctrl+Tab

std::mutex g_desktopThreadMutex;
bool g_desktopWorkerRunning;  // guarded by g_desktopThreadMutex
std::atomic<DWORD> g_desktopThreadId;
constexpr DWORD kDesktopThreadStartWaitMs = 2000;
constexpr UINT kDesktopHotkeyRetryMs = 1000;

// Made and destroyed on the desktop thread, and looked at by the keyboard
// thread as well.
std::atomic<HWND> g_frontHolder;

// Only touched on the desktop thread.
unsigned g_desktopHotkeys;
UINT_PTR g_desktopHotkeyRetryTimer;
bool g_holdingFront;  // the holder has the front on purpose
bool g_bringForwardPending;
DWORD g_switchedAt;
HWINEVENTHOOK g_frontChangeHook;
DWORD g_frontChangedAt;  // last time a window other than the holder came forward

// The window the shell would bring forward on the current desktop: the
// topmost one there that takes the focus.
BOOL CALLBACK FindTopWindowProc(HWND hwnd, LPARAM lParam) {
    DWORD cloaked = 0;
    DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    if (hwnd == g_frontHolder || cloaked || !IsWindowVisible(hwnd) ||
        IsIconic(hwnd) || !IsWindowEnabled(hwnd) ||
        (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) &
         (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) ||
        !IsFrameWindow(hwnd)) {
        return TRUE;
    }
    *reinterpret_cast<HWND*>(lParam) = hwnd;
    return FALSE;
}

// Once a window has the front again, the holder goes to the bottom: when the
// window in front closes, Windows hands the front to the one under it, and
// that is not to be the holder.
void StopBringingForward() {
    g_holdingFront = false;
    g_bringForwardPending = false;
    if (HWND holder = g_frontHolder) {
        KillTimer(holder, kBringForwardTimer);
        if (GetForegroundWindow() != holder) {
            SetWindowPos(holder, HWND_BOTTOM, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
}

void BringTopWindowForward() {
    HWND top = nullptr;
    EnumWindows(FindTopWindowProc, (LPARAM)&top);
    // A desktop with no window of that kind has its wallpaper in front.
    SetForegroundWindow(top ? top : GetShellWindow());
}

void BringForward() {
    BringTopWindowForward();
    StopBringingForward();
}

// On the timer, while a window is to come forward.
void OnBringForwardTimer() {
    if (!g_bringForwardPending || GetForegroundWindow() != g_frontHolder) {
        // Someone has brought something forward meanwhile: the user, with a
        // click. That is the window for this desktop, then.
        StopBringingForward();
        return;
    }
    if (WinKeyDown() || GetTickCount() - g_switchedAt < kBringForwardAfterMs) {
        return;
    }
    BringForward();
}

void CALLBACK OnFrontChanged(HWINEVENTHOOK, DWORD, HWND hwnd, LONG, LONG, DWORD,
                             DWORD) {
    if (hwnd != g_frontHolder) {
        g_frontChangedAt = GetTickCount();
    } else if (!g_holdingFront) {
        // The holder came forward by itself - handed the front of a window
        // that closed: it goes on to the window that should have it.
        BringForward();
    }
}

// Waits, hearing of the front's changes meanwhile - the event is delivered by
// looking at the queue - until `done` says so or `ms` have gone by.
template <typename Done>
void WaitHearingFront(DWORD ms, Done done) {
    DWORD start = GetTickCount();
    for (;;) {
        MSG msg;
        PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
        DWORD spent = GetTickCount() - start;
        if (done() || spent >= ms) {
            return;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, ms - spent, QS_ALLINPUT);
    }
}

bool FrontQuiet() {
    return !g_frontChangedAt || GetTickCount() - g_frontChangedAt >= kQuietFrontMs;
}

// The front held by the holder, and quiet: what a switch needs.
bool HoldFront() {
    if (!g_frontHolder || !IsWindow(g_frontHolder)) {
        g_frontHolder = CreateWindowExW(
            WS_EX_TOOLWINDOW, L"STATIC", nullptr, WS_POPUP | WS_VISIBLE, -32000,
            -32000, 1, 1, nullptr, nullptr, nullptr, nullptr);
    }
    g_holdingFront = true;
    for (int attempt = 0; attempt < kHoldAttempts; attempt++) {
        WaitHearingFront(kQuietFrontMs, FrontQuiet);
        if (GetForegroundWindow() == g_frontHolder) {
            return true;
        }
        if (!g_frontHolder || !SetForegroundWindow(g_frontHolder)) {
            return false;
        }
        WaitHearingFront(kHoldWatchMs, [] {
            return GetForegroundWindow() != g_frontHolder;
        });
        if (GetForegroundWindow() == g_frontHolder) {
            return true;
        }
    }
    return false;
}

enum class Target { kNone, kNowhere, kFound };

// The desktop `steps` stops round from the current one, among those that have
// windows on them (and the current one, which is where the counting starts).
Target FindTarget(int steps, Desktops* desktops, int* target) {
    if (!ReadDesktops(desktops)) {
        // The shell may have been restarted under us: connect again.
        ReleaseDesktopManagers();
        if (!ConnectDesktopManagers() || !ReadDesktops(desktops)) {
            return Target::kNone;
        }
    }
    std::vector<GUID> withWindows;
    EnumWindows(CollectDesktopProc, (LPARAM)&withWindows);

    std::vector<int> stops;
    int here = -1;
    for (int i = 0; i < (int)desktops->ids.size(); i++) {
        bool current = desktops->ids[i] == desktops->current;
        if (current || std::find(withWindows.begin(), withWindows.end(),
                                 desktops->ids[i]) != withWindows.end()) {
            if (current) {
                here = (int)stops.size();
            }
            stops.push_back(i);
        }
    }
    if (here < 0) {
        return Target::kNone;
    }
    if (stops.size() < 2) {
        return Target::kNowhere;
    }
    int count = (int)stops.size();
    *target = stops[((here + steps) % count + count) % count];
    return *target != stops[here] ? Target::kFound : Target::kNone;
}

// With nowhere to go: the desktop next to this one, `steps` stops round,
// windows or not - or, with only the one there is, a new one, at the end.
bool FindEmptyTarget(int steps, Desktops* desktops, int* target) {
    int count = (int)desktops->ids.size();
    if (count > 1) {
        int here = (int)(std::find(desktops->ids.begin(), desktops->ids.end(),
                                   desktops->current) -
                         desktops->ids.begin());
        *target = ((here + steps) % count + count) % count;
        return true;
    }
    using Create = HRESULT(STDMETHODCALLTYPE*)(void*, IUnknown**);
    IUnknown* made = nullptr;
    HRESULT hr = Slot<Create>(g_internalManager, g_layout->createSlot)(
        g_internalManager, &made);
    if (FAILED(hr) || !made) {
        ModLog(L"CreateDesktop failed (0x%08X)", hr);
        return false;
    }
    desktops->ids.push_back(DesktopIdOf(made));
    desktops->objects.push_back(made);
    *target = count;
    return true;
}

// Task View, opened - or closed, when it is up - the way its shortcut does it.
void ToggleTaskView() {
    ShellExecuteW(nullptr, L"open",
                  L"shell:::{3080F90E-D7AD-11D9-BD98-0000947B0257}", nullptr,
                  nullptr, SW_SHOWNORMAL);
}

void StepDesktop(int steps) {
    if (ShellViewUp() || !ConnectDesktopManagers()) {
        return;
    }
    Desktops desktops;
    int target = -1;
    Target found = FindTarget(steps, &desktops, &target);
    if (found == Target::kNowhere) {
        // No other desktop has windows: an empty one, or Win+Tab is what it
        // is in Windows.
        if (!g_settings.desktopToEmpty) {
            ToggleTaskView();
            return;
        }
        if (!FindEmptyTarget(steps, &desktops, &target)) {
            return;
        }
    } else if (found != Target::kFound) {
        return;
    }
    if (!HoldFront()) {
        ModLog(L"Could not hold the front (%u)", GetLastError());
    }
    using Switch = HRESULT(STDMETHODCALLTYPE*)(void*, IUnknown*);
    HRESULT hr = Slot<Switch>(g_internalManager, kSwitchDesktopSlot)(
        g_internalManager, desktops.objects[target]);
    if (FAILED(hr)) {
        ModLog(L"SwitchDesktop failed (0x%08X)", hr);
        ReleaseDesktopManagers();
        BringForward();
        return;
    }
    g_switchedAt = GetTickCount();
    g_bringForwardPending = true;
    SetTimer(g_frontHolder, kBringForwardTimer, kBringForwardPollMs, nullptr);
}

// The two hotkeys of the mod's own, held while Win+Tab is the mod's.
void UpdateHotkeys(bool enabled, bool reportFailures = true) {
    constexpr struct {
        int id;
        UINT modifiers;
        unsigned bit;
    } hotkeys[] = {{kPreviousHotkey, MOD_SHIFT, 1u},
                   {kTaskViewHotkey, MOD_CONTROL, 2u}};
    std::lock_guard admission(g_registrationMutex);
    const bool wanted = enabled && !g_desktopSwitchUnsupported && !g_uninitializing;
    bool retry = false;
    for (const auto& hotkey : hotkeys) {
        if (wanted && !(g_desktopHotkeys & hotkey.bit)) {
            if (RegisterHotKey(nullptr, hotkey.id,
                               MOD_WIN | MOD_NOREPEAT | hotkey.modifiers, VK_TAB)) {
                g_desktopHotkeys |= hotkey.bit;
            } else {
                retry = true;
                if (reportFailures) {
                    ModLog(L"RegisterHotKey %d failed (%u)", hotkey.id, GetLastError());
                }
            }
        } else if (!wanted && (g_desktopHotkeys & hotkey.bit)) {
            UnregisterHotKey(nullptr, hotkey.id);
            g_desktopHotkeys &= ~hotkey.bit;
        }
    }
    if (retry && !g_desktopHotkeyRetryTimer) {
        g_desktopHotkeyRetryTimer = SetTimer(nullptr, 0, kDesktopHotkeyRetryMs, nullptr);
        if (!g_desktopHotkeyRetryTimer && reportFailures) {
            ModLog(L"Desktop hotkey retry timer failed (%u)", GetLastError());
        }
    } else if (!retry && g_desktopHotkeyRetryTimer) {
        KillTimer(nullptr, g_desktopHotkeyRetryTimer);
        g_desktopHotkeyRetryTimer = 0;
    }
}

DWORD WINAPI DesktopThread(LPVOID ready) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);  // the queue, before anyone posts
    {
        std::lock_guard lock(g_desktopThreadMutex);
        if (!g_uninitializing) {
            g_desktopThreadId = GetCurrentThreadId();
        }
    }
    UpdateHotkeys(g_settings.desktopWinTab);
    {
        std::lock_guard admission(g_registrationMutex);
        if (!g_uninitializing) {
            // Only the front changing, delivered to this thread's queue.
            g_frontChangeHook = SetWinEventHook(
                EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                OnFrontChanged, 0, 0, WINEVENT_OUTOFCONTEXT);
        }
    }
    SetEvent(static_cast<HANDLE>(ready));
    CloseHandle(static_cast<HANDLE>(ready));
    while (!g_uninitializing && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (g_uninitializing) {
            continue;
        }
        if (msg.message == kDesktopStepMessage) {
            StepDesktop((int)msg.wParam);
        } else if (msg.message == WM_HOTKEY && !msg.hwnd &&
                   g_settings.desktopWinTab && !g_desktopSwitchUnsupported) {
            if (msg.wParam == kPreviousHotkey) {
                StepDesktop(-1);
            } else if (msg.wParam == kTaskViewHotkey) {
                ToggleTaskView();
            }
        } else if (msg.message == kDesktopSettingsMessage) {
            UpdateHotkeys(g_settings.desktopWinTab);
        } else if (msg.message == WM_TIMER && !msg.hwnd &&
                   msg.wParam == g_desktopHotkeyRetryTimer) {
            UpdateHotkeys(g_settings.desktopWinTab, false);
        } else if (msg.message == WM_TIMER && msg.hwnd == g_frontHolder &&
                   msg.wParam == kBringForwardTimer) {
            OnBringForwardTimer();
        } else {
            DispatchMessageW(&msg);
        }
        if (g_desktopSwitchUnsupported) {
            UpdateHotkeys(false);
        }
    }
    UpdateHotkeys(false);
    if (g_frontChangeHook) {
        UnhookWinEvent(g_frontChangeHook);
        g_frontChangeHook = nullptr;
    }
    if (g_frontHolder) {
        if (GetForegroundWindow() == g_frontHolder) {
            BringForward();
        }
        DestroyWindow(g_frontHolder);
        g_frontHolder = nullptr;
    }
    ReleaseDesktopManagers();
    CoUninitialize();
    {
        std::lock_guard lock(g_desktopThreadMutex);
        g_desktopThreadId = 0;
        g_desktopWorkerRunning = false;
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// Called from Wh_ModAfterInit in the shell.
void StartDesktopThread() {
    std::unique_lock lock(g_desktopThreadMutex);
    if (g_desktopWorkerRunning || g_uninitializing) {
        return;
    }
    HANDLE workerReady = nullptr;
    HANDLE ready = CreateModReadyEvent(&workerReady);
    if (!ready) {
        return;
    }
    g_desktopWorkerRunning = true;
    if (!StartModThread(DesktopThread, workerReady)) {
        g_desktopWorkerRunning = false;
        CloseHandle(workerReady);
        CloseHandle(ready);
        return;
    }
    lock.unlock();
    const DWORD wait = WaitForSingleObject(ready, kDesktopThreadStartWaitMs);
    const DWORD error = wait == WAIT_FAILED ? GetLastError() : ERROR_SUCCESS;
    CloseHandle(ready);
    if (wait == WAIT_TIMEOUT) {
        ModLog(L"Desktop thread startup timed out");
    } else if (wait != WAIT_OBJECT_0) {
        ModLog(L"Desktop thread readiness wait failed (%u)", error);
    }
}

void DesktopSettingsChanged() {
    if (DWORD threadId = g_desktopThreadId) {
        PostThreadMessageW(threadId, kDesktopSettingsMessage, 0, 0);
    }
}

void ShutdownDesktopThread() {
    if (DWORD threadId = g_desktopThreadId) {
        PostThreadMessageW(threadId, WM_QUIT, 0, 0);
    }
}

// Whether there is more than the one desktop. Asked of the registry, where
// the shell keeps their IDs, rather than of the shell, which the thread asking
// - one of the shell's own - must not wait on.
bool SeveralDesktops() {
    DWORD size = 0;
    return RegGetValueW(HKEY_CURRENT_USER,
                        L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer"
                        L"\\VirtualDesktops",
                        L"VirtualDesktopIDs", RRF_RT_REG_BINARY, nullptr, nullptr,
                        &size) == ERROR_SUCCESS &&
           size > sizeof(GUID);
}

// Called for every WM_HOTKEY a thread of this process retrieves: the shell's
// Win+Tab, posted to one of its own, goes to the desktop thread instead - but
// with only the one desktop, and none to be made, it is left to the shell, as
// Task View.
// Returns true if it was taken.
bool HandleDesktopHotkey(const MSG* msg) {
    DWORD threadId = g_desktopThreadId;
    if (!threadId || LOWORD(msg->lParam) != MOD_WIN ||
        HIWORD(msg->lParam) != VK_TAB || !g_settings.desktopWinTab ||
        g_desktopSwitchUnsupported || ShellViewUp() ||
        !(g_settings.desktopToEmpty || SeveralDesktops())) {
        return false;
    }
    return PostThreadMessageW(threadId, kDesktopStepMessage, 1, 0) != FALSE;
}

// Called by the shell's keyboard thread for every key that goes down. While
// the front is held, a key that is not part of a switch brings the window on
// top of the desktop forward at once - before the key gets anywhere, so that it
// goes to that window rather than to the holder.
void BringDesktopForwardForKey(UINT vk) {
    HWND holder = g_frontHolder;
    if (!holder || GetForegroundWindow() != holder) {
        return;
    }
    switch (vk) {
        case VK_LWIN:
        case VK_RWIN:
        case VK_SHIFT:
        case VK_LSHIFT:
        case VK_RSHIFT:
        case VK_CONTROL:
        case VK_LCONTROL:
        case VK_RCONTROL:
        case VK_MENU:
        case VK_LMENU:
        case VK_RMENU:
            return;  // held for a chord - the next switch, perhaps
        case VK_TAB:
            if (WinKeyDown()) {
                return;  // the next switch itself
            }
            break;
    }
    BringTopWindowForward();
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/drag.cpp
////////////////////////////////////////////////////////////////////////////////
// Win + mouse: moving and resizing windows through the system's own
// move/resize loops.
//
// The posted request stays private through retrieval and dispatch. Its
// owner-thread handler sends the system command to the target window while
// the initiating button is still held. The mod can end this native loop
// during unload; an application-held copy of the request cannot start one.
//
// Neither drag touches the global mouse state. The only thing the loops want
// that a Win + mouse drag cannot give them is the left mouse button: they
// track the mouse while it is held and end when it is released. Both of those
// are per-thread rather than global - the button state a loop reads is its own
// thread's synchronized copy, and the release is just a message - so the mod
// fakes the first and posts the second, and no other window ever sees a click
// that wasn't there.

UINT g_msgDrag;  // RegisterWindowMessage, set in Wh_ModInit

// Swallow a button-up if this thread swallowed the corresponding button-down.
static thread_local bool g_swallowButtonUp[2];  // [0] = left, [1] = right

bool IsDragModifierDown() {
    return g_settings.dragModifier == DragModifier::Alt ? AltKeyDown()
                                                        : WinKeyDown();
}

// The other one of Win and Alt, held along with the modifier: the left button
// then resizes, for a touchpad, whose right button can be clicked but not held
// down through a drag. Not while Alt is a key of the drag's own already, for
// the shape or the magnet.
bool IsLeftResizeDown() {
    if (!g_settings.leftResize || !IsDragModifierDown()) {
        return false;
    }
    if (g_settings.dragModifier == DragModifier::Alt) {
        return WinKeyDown();
    }
    return g_settings.keepAspectVk != VK_MENU &&
           g_settings.snapModifierVk != VK_MENU && AltKeyDown();
}

// Whether a system move/resize loop is running on a thread.
bool IsThreadInMoveSizeLoop(DWORD threadId) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(threadId, &info) && (info.flags & GUI_INMOVESIZE);
}

// The same for this thread. The loop pumps messages, so the mod sees them
// while it runs.
bool IsInMoveSizeLoop() {
    return IsThreadInMoveSizeLoop(GetCurrentThreadId());
}

int PhysicalButtonVk(bool right) {
    bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
    return (right != swapped) ? VK_RBUTTON : VK_LBUTTON;
}

// A move or size loop only follows the mouse if this thread's synchronized
// button state says the left button is down. For a resize it never is - the
// user is holding the right one - and for a move it isn't either when another
// thread retrieved the press. Without this the loop starts in its keyboard
// mode instead, where it waits for the arrow keys and ignores the mouse.
//
// Nothing lets the button go again in that state afterwards: the release that
// ends a resize is posted, and a posted message does not update it. So the
// thread remembers, and the first message it retrieves after the loop puts
// the button back the way the mouse has it - or GetKeyState would go on
// saying it is down until the next real click.
thread_local bool g_leftButtonForced;

void ForceLeftButtonDown() {
    if (GetKeyState(VK_LBUTTON) < 0) {
        return;
    }
    BYTE keyState[256];
    if (GetKeyboardState(keyState)) {
        keyState[VK_LBUTTON] |= 0x80;
        if (SetKeyboardState(keyState)) {
            g_leftButtonForced = true;
        }
    }
}

static bool RestoreForcedLeftButtonState() {
    if (!g_leftButtonForced) {
        return true;
    }
    if (!(GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
        BYTE keyState[256];
        if (!GetKeyboardState(keyState)) {
            return false;
        }
        keyState[VK_LBUTTON] &= ~0x80;
        if (!SetKeyboardState(keyState)) {
            return false;
        }
    }
    g_leftButtonForced = false;
    return true;
}

void ReleaseForcedLeftButton() {
    if (g_leftButtonForced && !IsInMoveSizeLoop() &&
        !(GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
        RestoreForcedLeftButtonState();
    }
}

// A move with Alt held is Aero Snap's cue for the other layouts, the ones
// without maximizing at the top edge. With Alt as the modifier it is held
// through every move, so the loop is kept from seeing it: it goes from this
// thread's key state as the move starts, and again after each repeat of the
// key, and comes back as the keyboard has it once the loop is over. Let go of
// and pressed again during the move, it is meant for Aero Snap and stays.
thread_local bool g_altHidden;
// The first messages of a loop come before the thread is marked as in one.
// Wait for it to enter or for its preparation to be canceled before restoring.
thread_local bool g_restoreAltAfterMove;

static bool SetAltState(bool left, bool right) {
    BYTE keyState[256];
    if (!GetKeyboardState(keyState)) {
        return false;
    }
    auto set = [&](int vk, bool down) {
        keyState[vk] = (keyState[vk] & ~0x80) | (down ? 0x80 : 0);
    };
    set(VK_LMENU, left);
    set(VK_RMENU, right);
    set(VK_MENU, left || right);
    return SetKeyboardState(keyState) != FALSE;
}

void HideAlt() {
    if (SetAltState(false, false)) {
        g_altHidden = true;
        g_restoreAltAfterMove = false;
    }
}

void TrackAltInMove(const MSG* msg) {
    if (!g_altHidden || msg->wParam != VK_MENU) {
        return;
    }
    if (msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP) {
        g_altHidden = false;
    } else if (IsInMoveSizeLoop()) {
        SetAltState(false, false);
    }
}

static bool RestoreHiddenAltState() {
    if (!g_altHidden) {
        return true;
    }
    if (!SetAltState(GetAsyncKeyState(VK_LMENU) & 0x8000,
                     GetAsyncKeyState(VK_RMENU) & 0x8000)) {
        return false;
    }
    g_altHidden = g_restoreAltAfterMove = false;
    return true;
}

void RestoreHiddenAlt() {
    if (!g_altHidden) {
        return;
    }
    if (IsInMoveSizeLoop()) {
        g_restoreAltAfterMove = true;
        return;
    }
    if (g_restoreAltAfterMove) {
        RestoreHiddenAltState();
    }
}

bool RestoreDragInput() {
    if (!g_leftButtonForced && !g_altHidden) {
        return true;
    }
    if (g_altHidden) {
        g_restoreAltAfterMove = true;
    }
    if (IsInMoveSizeLoop()) {
        return false;
    }
    return RestoreModifierDragPreparation();
}

bool RestoreModifierDragPreparation() {
    const bool restoredLeft = RestoreForcedLeftButtonState();
    return RestoreHiddenAltState() && restoredLeft;
}

// Nearest corner to the cursor, as the WMSZ_* code SC_SIZE expects (Hyprland
// resizes from the nearest corner).
UINT ResizeEdgeForPoint(const RECT& rc, POINT pt) {
    bool left = pt.x < (rc.left + rc.right) / 2;
    bool top = pt.y < (rc.top + rc.bottom) / 2;
    if (top) {
        return left ? WMSZ_TOPLEFT : WMSZ_TOPRIGHT;
    }
    return left ? WMSZ_BOTTOMLEFT : WMSZ_BOTTOMRIGHT;
}

bool RequestDrag(HWND root, WPARAM kind, POINT pt) {
    // Posted, not sent: the loop has to run on the window's own thread. It
    // also means the request is retrieved before any input still queued, so a
    // button release already on its way is seen by the loop rather than by the
    // application.
    if (!PostMessageW(root, g_msgDrag, kind, MAKELPARAM(pt.x, pt.y))) {
        ModLog(L"Drag request for %p failed (%u)", root, GetLastError());
        return false;
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// Move

// Resize
//
// Started from where the cursor is rather than from the corner, so the grab
// offset is kept and the resize is relative, like Hyprland's. Because this is
// the system's own resize loop, GPU-composited windows (Chrome, Electron)
// reflow live and native menu bars don't flicker - moving the window from the
// outside leaves stale content behind instead (test/chrome_resize_probe.cpp).
//
// The loop ends when the left button is released, which is never going to
// happen here - the user releases the right one - so a thread waits for the
// loop to be running, then for the right button, and then posts the release
// the loop is waiting for.

// Set while a resize of ours is running: the release below is the mod's, and
// if the loop has already ended without it - cancelled with Esc - it is the
// mod's to swallow as well.
thread_local bool g_pendingRelease;

constexpr int kResizePollMs = 8;
constexpr int kResizeLoopPollEvery = 12;  // about a tenth of a second
// A second release 60 ms later is not something anyone can see; a resize that
// stays glued to the cursor is.
constexpr int kReleaseAttempts = 10;
constexpr int kReleaseRetryMs = 60;

struct ResizeRelease {
    HWND root;
    DWORD threadId;  // the one whose loop this release is for
    int rightVk;
};

bool PostResizeRelease(const ResizeRelease& release) {
    POINT pt{};
    GetCursorPos(&pt);
    return PostMessageW(release.root, WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

static bool ResizeLoopRunning(const ResizeRelease& release) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(release.threadId, &info) &&
           (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize == release.root;
}

DWORD WINAPI ResizeReleaseThread(LPVOID param) {
    {
        std::unique_ptr<ResizeRelease> release(
            static_cast<ResizeRelease*>(param));

        // Wait for the button or the end of the loop: one cancelled
        // with Esc has already put the window back and wants no release. The
        // mod being on its way out counts as the button being let go of - a
        // loop nobody is left to post to would never end. The loop is asked
        // after less often than the button: asking takes a lock the loop
        // itself needs at every step, and a heavy window feels it.
        for (int poll = 1; (GetAsyncKeyState(release->rightVk) & 0x8000) &&
                           !g_uninitializing;
             poll++) {
            if (poll % kResizeLoopPollEvery == 0 &&
                !ResizeLoopRunning(*release)) {
                break;
            }
            Sleep(kResizePollMs);
        }

        // The release is then offered until the loop takes it. Once is
        // normally enough, and more is what keeps a loop that did not get it
        // from following the cursor with no button held: the application can
        // have retrieved it first, which the mod answers for by swallowing
        // it. The loop is checked again before every attempt, so at most one
        // release can outlive it, which is the one g_pendingRelease is for.
        for (int attempt = 0; attempt < kReleaseAttempts; attempt++) {
            if (!ResizeLoopRunning(*release)) {
                break;
            }
            PostResizeRelease(*release);
            Sleep(kReleaseRetryMs);
        }
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// The thread owns its state and nothing waits for it, so a resize leaves no
// frame of the mod's on the stack of the window's thread. The reference it
// holds is what keeps the image around for as long as it runs.
static void StartResizeRelease(HWND root) {
    auto release = std::make_unique<ResizeRelease>(
        ResizeRelease{root, GetCurrentThreadId(), PhysicalButtonVk(true)});
    if (StartModThread(ResizeReleaseThread, release.get())) {
        release.release();
        g_pendingRelease = true;
    } else {
        // The loop has entered already. End it immediately if nobody can
        // watch for the physical right button.
        g_pendingRelease = PostResizeRelease(*release);
    }
}

// With the left button held for it instead, the loop has the button it wants
// and ends on its release, the way a move does: nothing to wait for or post.
bool MakeModifierDragCommand(HWND root, WPARAM kind, POINT pt, WPARAM* command) {
    if (!IsFrameWindow(root) || !IsWindowEnabled(root) || IsIconic(root) ||
        !(GetAsyncKeyState(PhysicalButtonVk(kind == kDragResize)) & 0x8000)) {
        return false;
    }
    if (kind == kDragMove) {
        *command = SC_MOVE | HTCAPTION;
        return true;
    }
    if ((kind != kDragResize && kind != kDragResizeLeft) || IsZoomed(root) ||
        !(GetWindowLongPtrW(root, GWL_STYLE) & WS_THICKFRAME)) {
        return false;
    }
    RECT rc;
    if (!GetWindowRect(root, &rc)) {
        return false;
    }
    *command = SC_SIZE | ResizeEdgeForPoint(rc, pt);
    return true;
}

bool PrepareModifierDragInput(WPARAM kind) {
    ForceLeftButtonDown();
    if (GetKeyState(VK_LBUTTON) >= 0) {
        return false;
    }
    if (kind == kDragMove && g_settings.dragModifier == DragModifier::Alt) {
        HideAlt();
    }
    return true;
}

void BeginModifierDrag(HWND root, WPARAM kind, POINT pt) {
    if (kind == kDragResize) {
        StartResizeRelease(root);
    }
    if (g_uninitializing) {
        return;
    }
    if (kind == kDragMove && g_altHidden) {
        g_restoreAltAfterMove = true;
    }
    BeginDragSnap(root, kind == kDragMove ? kDragMove : kDragResize, pt);
    BeginDragFade(root, kind);
}

////////////////////////////////////////////////////////////////////////////////
// A click that may yet go to the application
//
// Alt + click means something in plenty of applications, so with Alt the
// press is held on to instead of starting a drag at once: the drag starts once
// the mouse moves, and a release before that hands the application the click
// after all. Win + click means nothing anywhere, so with Win the window is
// grabbed at once - unless the settings say otherwise.

bool ClickGoesToApp() {
    switch (g_settings.modifierClick) {
        case ModifierClick::App:
            return true;
        case ModifierClick::Window:
            return false;
        default:
            return g_settings.dragModifier == DragModifier::Alt;
    }
}

struct HeldPress {
    bool active;
    bool replayed;  // pressed again by the window for the shell's mouse hook
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    std::shared_ptr<std::atomic_bool> dragRequested;
};
thread_local HeldPress g_heldPress[2];  // [0] = left, [1] = right

struct PressWatch {
    HWND root;
    POINT pt;
    WPARAM kind;
    int buttonVk;
    std::shared_ptr<std::atomic_bool> dragRequested;
};

// Waits for the mouse to move past the drag threshold, and asks for the drag
// then. A release first leaves the press to ReplayHeldPress.
DWORD WINAPI PressWatchThread(LPVOID param) {
    {
        std::unique_ptr<PressWatch> watch(static_cast<PressWatch*>(param));
        int cx = GetSystemMetrics(SM_CXDRAG);
        int cy = GetSystemMetrics(SM_CYDRAG);
        while (!g_uninitializing &&
               (GetAsyncKeyState(watch->buttonVk) & 0x8000)) {
            POINT pt;
            GetCursorPos(&pt);
            if (abs(pt.x - watch->pt.x) > cx || abs(pt.y - watch->pt.y) > cy) {
                *watch->dragRequested = RequestDrag(watch->root, watch->kind, watch->pt);
                break;
            }
            Sleep(kResizePollMs);
        }
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

bool HoldPress(HWND root, const MSG* msg, bool right, WPARAM kind) {
    auto requested = std::make_shared<std::atomic_bool>();
    auto* watch = new PressWatch{root, msg->pt, kind, PhysicalButtonVk(right), requested};
    if (!StartModThread(PressWatchThread, watch)) {
        delete watch;
        return false;
    }
    g_heldPress[right] = {true,
                          GetMessageExtraInfo() == (LPARAM)kReplayMarker,
                          msg->hwnd, msg->message, msg->wParam, msg->lParam,
                          std::move(requested)};
    return true;
}

// The release comes before any drag did: the press goes to the application
// in its place, and the release is posted to follow it.
bool ReplayHeldPress(MSG* msg, bool right) {
    HeldPress press = g_heldPress[right];
    if (!press.active) {
        return false;
    }
    g_heldPress[right].active = false;
    if (press.dragRequested && *press.dragRequested) {
        msg->message = WM_NULL;
        return true;
    }

    if (press.replayed) {
        // It went through a hole in content that takes its input past the
        // queue (mouse.cpp), so posting it would miss the content. As input,
        // with the hole closed, it goes where the click was meant to.
        INPUT input[2]{};
        input[0].type = INPUT_MOUSE;
        input[0].mi.dwFlags =
            right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN;
        input[0].mi.dwExtraInfo = kInjectedMarker;
        input[1] = input[0];
        input[1].mi.dwFlags = right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
        SendInput(ARRAYSIZE(input), input, sizeof(INPUT));
        msg->message = WM_NULL;
        return true;
    }

    bool nonClient = press.message == WM_NCLBUTTONDOWN ||
                     press.message == WM_NCLBUTTONDBLCLK ||
                     press.message == WM_NCRBUTTONDOWN ||
                     press.message == WM_NCRBUTTONDBLCLK;
    UINT up = nonClient ? (right ? WM_NCRBUTTONUP : WM_NCLBUTTONUP)
                        : (right ? WM_RBUTTONUP : WM_LBUTTONUP);
    WPARAM upParam = nonClient ? press.wParam
                               : press.wParam & ~(MK_LBUTTON | MK_RBUTTON);
    PostMessageW(press.hwnd, up, upParam, press.lParam);

    msg->hwnd = press.hwnd;
    msg->message = press.message;
    msg->wParam = press.wParam;
    msg->lParam = press.lParam;
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The requests, and the presses that make them

// Set while the requests to scale that are still waiting are taken out of
// the queue: the message hook sees them go, and leaves them be.
thread_local bool g_takingScaleSteps;

// A window draws itself somewhere else than on the thread that takes these -
// a browser in its own processes, a XAML app on its own thread - so taking
// one step after another keeps up while the drawing does not: a touchpad's
// stream of small turns would have the window lay itself out anew for every
// one, and its picture fall further and further behind the fingers. So the
// steps come no closer together than this, with what came in between added
// to the next one; the first of a turn goes at once.
constexpr DWORD kScaleStepMs = 40;
struct PendingScale {
    HWND root;
    int delta;
    UINT_PTR timer;  // a timer of the thread's, for the next step
};
thread_local PendingScale g_pendingScale;
thread_local DWORD g_lastScaleStep;

void CancelPendingScale() {
    if (g_pendingScale.timer) {
        KillTimer(nullptr, g_pendingScale.timer);
    }
    g_pendingScale = {};
}

void TakeScaleStep() {
    PendingScale step = g_pendingScale;
    CancelPendingScale();
    g_lastScaleStep = GetTickCount();
    if (step.root && step.delta && !g_uninitializing) {
        ScaleWindow(step.root, step.delta);
    }
}

// The timer has nothing of the mod's to call: its message is taken here,
// before the application gets it.
bool HandleScaleTimer(const MSG* msg) {
    if (msg->hwnd || !g_pendingScale.timer ||
        msg->wParam != g_pendingScale.timer) {
        return false;
    }
    TakeScaleStep();
    return true;
}

bool HandleDragRequest(MSG* msg) {
    HWND root = msg->hwnd;

    if (msg->wParam == kDragUnfade) {
        EndDragFade(root);
        return false;  // ours, and there is nothing to dispatch
    }

    if (msg->wParam == kDragCover) {
        RestoreUncovered();
        return false;
    }
    if (msg->wParam == kDragUncover) {
        UncoverAndPress(root, msg);
        return false;
    }

    if (msg->wParam == kDragScale) {
        if (g_takingScaleSteps) {
            return true;  // left as it is, for the loop below to add up
        }
        // The wheel turns notch by notch, and a window slow to resize would
        // take them one at a time, long after the wheel has stopped: the
        // notches already waiting go into the same step.
        int delta = (int)msg->lParam;
        MSG next;
        g_takingScaleSteps = true;
        while (PeekMessageW(&next, root, g_msgDrag, g_msgDrag,
                            PM_NOREMOVE | PM_NOYIELD) &&
               next.wParam == kDragScale &&
               PeekMessageW(&next, root, g_msgDrag, g_msgDrag,
                            PM_REMOVE | PM_NOYIELD)) {
            delta += (int)next.lParam;
        }
        g_takingScaleSteps = false;
        if (g_pendingScale.root && g_pendingScale.root != root) {
            TakeScaleStep();  // another window's, which is not to wait
        }
        g_pendingScale.root = root;
        g_pendingScale.delta += delta;
        if (g_pendingScale.timer || g_uninitializing) {
            return false;
        }
        DWORD since = GetTickCount() - g_lastScaleStep;
        if (since < kScaleStepMs) {
            g_pendingScale.timer =
                SetTimer(nullptr, 0, kScaleStepMs - since, nullptr);
        }
        if (!g_pendingScale.timer) {
            TakeScaleStep();
        }
        return false;
    }

    if (msg->wParam == kDragAction) {
        auto action = (WindowAction)msg->lParam;
        return !g_uninitializing && TakeWindowAction(msg, action);
    }

    if (msg->wParam != kDragMove && msg->wParam != kDragResize && msg->wParam != kDragResizeLeft) {
        return false;
    }
    const bool right = msg->wParam == kDragResize;
    if (!QueueModifierDragDispatch(msg)) {
        return false;
    }
    g_heldPress[right].active = false;
    if (right) {
        g_swallowButtonUp[1] = true;
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// Spotting a double click, including on windows without CS_DBLCLKS

thread_local DWORD g_lastPressTick;
thread_local POINT g_lastPressPt;
thread_local HWND g_lastPressRoot;
static thread_local bool g_lastPressReleased;
static thread_local DWORD g_lastReleaseTick;
static thread_local WindowAction g_lastPressAction;
static thread_local DragModifier g_lastPressModifier;

void ResetModifierDoubleClick() {
    g_lastPressRoot = nullptr;
    g_lastPressReleased = false;
}

static bool IsInDoubleClickRectangle(POINT point) {
    return abs(point.x - g_lastPressPt.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
           abs(point.y - g_lastPressPt.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
}

static HWND ButtonWindowRoot(HWND hwnd) {
    HWND root = GetAncestor(hwnd, GA_ROOT);
    return root ? root : hwnd;
}

bool IsDoubleClickAt(HWND root, POINT pt, DWORD tick) {
    if (g_lastPressRoot && g_lastPressRoot == root &&
        tick - g_lastPressTick <= static_cast<DWORD>(DoubleClickTimeMs()) &&
        IsInDoubleClickRectangle(pt)) {
        ResetModifierDoubleClick();  // A third click starts over.
        return true;
    }
    g_lastPressPt = pt;
    g_lastPressRoot = root;
    g_lastPressTick = tick;
    return false;
}

void TrackModifierDoubleClickInput(const MSG* msg) {
    if (!g_lastPressRoot || GetMessageExtraInfo() == (LPARAM)kInjectedMarker) {
        return;
    }
    switch (msg->message) {
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            if (!g_lastPressReleased) {
                g_lastPressReleased = ButtonWindowRoot(msg->hwnd) == g_lastPressRoot &&
                                     msg->time - g_lastPressTick <=
                                         static_cast<DWORD>(DoubleClickTimeMs()) &&
                                     IsInDoubleClickRectangle(msg->pt);
                if (g_lastPressReleased) {
                    g_lastReleaseTick = msg->time;
                } else {
                    ResetModifierDoubleClick();
                }
            }
            return;
        case WM_MOUSEMOVE:
        case WM_NCMOUSEMOVE:
            if (!g_lastPressReleased && !IsInDoubleClickRectangle(msg->pt)) {
                ResetModifierDoubleClick();
            }
            return;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            if (g_lastPressModifier == DragModifier::Alt
                    ? (msg->wParam == VK_MENU || msg->wParam == VK_LMENU ||
                       msg->wParam == VK_RMENU)
                    : (msg->wParam == VK_LWIN || msg->wParam == VK_RWIN)) {
                ResetModifierDoubleClick();
            }
            return;
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
            ResetModifierDoubleClick();
            return;
    }
    const UINT button = ButtonVkForMessage(msg->message, msg->wParam);
    if (button && button != VK_LBUTTON) {
        ResetModifierDoubleClick();
    }
}

bool HandleModifierButtonDown(const MSG* msg, bool right) {
    if (GetMessageExtraInfo() == (LPARAM)kInjectedMarker) {
        return false;  // a held click, handed back to the application
    }
    // A fresh press means a release we were still waiting to swallow is not
    // coming: a drag cancelled with Esc can leave the cursor outside the
    // window it started on, and the release then goes somewhere else. Same
    // for a resize whose loop never started, which leaves nothing to post
    // the release the flag below is waiting for.
    g_swallowButtonUp[right] = false;
    g_pendingRelease = false;
    g_heldPress[right].active = false;

    // A drag is already running on this thread: its loop pumps messages, so
    // presses during one arrive here too.
    if (g_uninitializing || IsInMoveSizeLoop() || !IsDragModifierDown()) {
        ResetModifierDoubleClick();
        return false;
    }

    const HWND root = ButtonWindowRoot(msg->hwnd);
    if (!IsFrameWindow(root) || !CanRequestModifierDrag(root)) {
        ResetModifierDoubleClick();
        return false;  // desktop, taskbar, menus... - normal click
    }

    bool byLeft = !right && IsLeftResizeDown();
    // Both keys are part of a resize with the left button, and either let go
    // of alone would be a tap of its own.
    bool usingWin = byLeft || g_settings.dragModifier == DragModifier::Win;
    bool usingAlt = byLeft || g_settings.dragModifier == DragModifier::Alt;

    // The first press may have started a native drag loop. It is a click
    // only once the matching release arrives without a drag or other input.
    const auto action = g_settings.doubleClickAction.load();
    const auto modifier = g_settings.dragModifier.load();
    if (!right && !byLeft && CanTakeActionUnderCursor(root, action)) {
        if (!g_lastPressReleased || g_lastPressAction != action ||
            g_lastPressModifier != modifier ||
            g_lastReleaseTick - g_lastPressTick > msg->time - g_lastPressTick) {
            ResetModifierDoubleClick();
        }
        if (IsDoubleClickAt(root, msg->pt, msg->time)) {
            ModLog(L"Double click on %p", root);
            ArmWinMask(usingWin, usingAlt);
            g_swallowButtonUp[0] = true;  // we took the press, so its release too
            RequestWindowAction(root, action);
            return true;
        }
        g_lastPressReleased = false;
        g_lastPressAction = action;
        g_lastPressModifier = modifier;
    } else {
        ResetModifierDoubleClick();
    }

    WPARAM kind = right ? kDragResize : byLeft ? kDragResizeLeft : kDragMove;
    WPARAM command = 0;
    if (!MakeModifierDragCommand(root, kind, msg->pt, &command)) {
        ResetModifierDoubleClick();
        return false;
    }
    ModLog(L"%s %p", kind == kDragMove ? L"Move" : L"Resize", root);

    if (ClickGoesToApp()) {
        // Swallowed for now, and handed back if the mouse doesn't move.
        if (HoldPress(root, msg, right, kind)) {
            ArmWinMask(usingWin, usingAlt);
            return true;
        }
        ResetModifierDoubleClick();
        return false;
    }
    if (!RequestDrag(root, kind, msg->pt)) {
        ResetModifierDoubleClick();
        return false;
    }
    ArmWinMask(usingWin, usingAlt);
    if (right) {
        // We consumed the right button-down, so swallow its matching up too:
        // the resize loop ends on the release the mod posts, not on the
        // physical right-up, which would otherwise reach the app.
        g_swallowButtonUp[1] = true;
    }
    // The loop consumes the physical left-up itself, so a drag with the left
    // button leaves nothing to swallow.
    return true;
}

bool HandleButtonUp(bool right) {
    if (!g_swallowButtonUp[right]) {
        return false;
    }
    g_swallowButtonUp[right] = false;
    return true;
}

bool HandleLeftButtonUp() {
    if (IsInMoveSizeLoop()) {
        // The loop is what this release is for, and what consumes it.
        g_pendingRelease = false;
        return false;
    }
    if (g_pendingRelease) {
        // The loop ended without it, so the application never saw the press
        // this would have released either.
        g_pendingRelease = false;
        return true;
    }
    return HandleButtonUp(false);
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/drag_fade.cpp
////////////////////////////////////////////////////////////////////////////////
// Fading a window to translucent while it is being dragged, the way a
// Hyprland window dims while you move it around.
//
// The fade is animated from a worker thread, because it has to keep going
// while the window's own thread is inside the system's move/size loop.
// SetLayeredWindowAttributes is safe to call from there - it sends the window
// nothing. Adding and removing WS_EX_LAYERED is not: SetWindowLongPtr sends
// WM_STYLECHANGED, and a cross-thread send waits for however long the
// application takes to answer, which a thread the unload waits for must not
// risk. So the style goes on in the drag request, which already runs on the
// window's own thread, and comes back off on that same thread, through the
// kDragUnfade request the worker sends to the fade subclass once it is done.

// What a window looked like before the drag, so it can be put back exactly.
struct DragFade {
    bool addedLayered = false;  // the mod made it layered, and undoes that
    BYTE baseAlpha = 255;
    COLORREF baseKey = 0;
    DWORD baseFlags = 0;
    UINT_PTR generation = 0;
};

std::mutex g_fadeMutex;
std::unordered_map<HWND, DragFade> g_fades;  // windows being dragged right now
UINT_PTR g_dragFadeGeneration;              // guarded by g_fadeMutex
constexpr UINT_PTR kDragFadeSubclassId = 0x48596664;  // 'Hyfd'
constexpr WCHAR kDragFadeProperty[] = L"HyprlandWindowsDragFade_" WH_MOD_ID;

LRESULT CALLBACK DragFadeSubclassProc(HWND hwnd, UINT message, WPARAM wParam,
                                      LPARAM lParam, UINT_PTR id, DWORD_PTR data) {
    ModRef ref;
    if (message == g_msgDrag && wParam == kDragUnfade &&
        (static_cast<UINT_PTR>(lParam) == data || IsModTeardownRequest(lParam))) {
        EndDragFade(hwnd);
        return 0;
    }
    if (message == WM_NCDESTROY) {
        std::lock_guard lock(g_fadeMutex);
        RemoveWindowSubclass(hwnd, DragFadeSubclassProc, id);
        g_fades.erase(hwnd);
        RemovePropW(hwnd, kDragFadeProperty);
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

// Everything a fade needs. The worker owns its copy, so nothing it reads can
// change or go away underneath it.
struct DragFadeWork {
    HWND root;
    DWORD threadId;  // whose move/size loop the fade follows
    int buttonVk;    // the physical button that holds this drag
    DragFade fade;
    BYTE target;
    int fadeIn;
    int fadeOut;
    bool loopSeen = false;  // the loop has been seen running at least once
};

constexpr DWORD kFadeStepMs = 8;       // ~120 Hz, about as fine as Sleep gets
constexpr DWORD kFadeHoldStepMs = 16;  // while waiting for the drag to end

// The alpha a window is dragged at. Relative to what it had, so a window that
// was already translucent keeps that much of a head start.
BYTE DragAlphaFor(BYTE baseAlpha, int opacityPercent) {
    return (BYTE)(baseAlpha * opacityPercent / 100);
}

BYTE FadeAlphaAt(BYTE from, BYTE to, int durationMs, int elapsedMs) {
    return (BYTE)(from + (to - from) *
                             AnimationProgress(elapsedMs, durationMs) +
                  0.5);
}

void SetFadeAlpha(const DragFadeWork& work, BYTE alpha) {
    std::lock_guard lock(g_fadeMutex);
    const auto it = g_fades.find(work.root);
    if (it == g_fades.end() || it->second.generation != work.fade.generation) {
        return;
    }
    SetLayeredWindowAttributes(work.root, work.fade.baseKey, alpha,
                               work.fade.baseFlags | LWA_ALPHA);
}

// Whether the drag is still going. The loop is not what says so on its own: a
// move loop does not count as one until the cursor has moved far enough to be
// a drag, so before that there is nothing to see but the button - and a loop
// that has been running and is gone means the drag is over (cancelled with
// Esc, say) even though the button is still held.
bool DragStillHeld(DragFadeWork& work) {
    if (g_uninitializing || !IsWindow(work.root)) {
        return false;
    }
    if (IsThreadInMoveSizeLoop(work.threadId)) {
        work.loopSeen = true;
        return true;
    }
    if (work.loopSeen) {
        return false;
    }
    return (GetAsyncKeyState(work.buttonVk) & 0x8000) != 0;
}

// Walks the alpha from one value to the other and returns where it got to:
// `to`, unless `whileDragging` and the drag ended on the way - the fade back
// then starts from wherever the window was instead of jumping.
BYTE FadeOver(DragFadeWork& work,
              BYTE from,
              BYTE to,
              int durationMs,
              bool whileDragging) {
    BYTE alpha = from;
    DWORD start = GetTickCount();
    int elapsed = 0;
    while (elapsed < durationMs && !g_uninitializing &&
           (!whileDragging || DragStillHeld(work))) {
        alpha = FadeAlphaAt(from, to, durationMs, elapsed);
        SetFadeAlpha(work, alpha);
        Sleep(kFadeStepMs);
        elapsed = (int)(GetTickCount() - start);
    }
    if (!whileDragging || elapsed >= durationMs) {
        alpha = to;  // it ran to its end, or it has to land no matter what
        SetFadeAlpha(work, alpha);
    }
    return alpha;
}

void RunDragFade(DragFadeWork& work) {
    // Straight into the fade, with nothing waited for first: the window dims
    // when the button goes down, which for a move is well before the loop
    // that moves it has anything to show.
    BYTE alpha =
        FadeOver(work, work.fade.baseAlpha, work.target, work.fadeIn, true);
    while (DragStillHeld(work)) {
        Sleep(kFadeHoldStepMs);
    }
    // Snapped back rather than faded when the mod is on its way out: the
    // unload is waiting for this thread to be done.
    FadeOver(work, alpha, work.fade.baseAlpha,
             g_uninitializing ? 0 : work.fadeOut, false);

    // The owner takes its style back even if no message hook was installed.
    // The generation keeps a late request from touching a reused HWND.
    DWORD pid = 0;
    if (!g_uninitializing && GetWindowThreadProcessId(work.root, &pid) == work.threadId &&
        pid == GetCurrentProcessId()) {
        SendNotifyMessageW(work.root, g_msgDrag, kDragUnfade,
                           static_cast<LPARAM>(work.fade.generation));
    }
}

std::vector<HWND> SnapshotFadedWindows() {
    std::lock_guard lock(g_fadeMutex);
    std::vector<HWND> windows;
    windows.reserve(g_fades.size());
    for (const auto& [hwnd, fade] : g_fades) {
        windows.push_back(hwnd);
    }
    return windows;
}

DWORD WINAPI DragFadeThread(LPVOID param) {
    {
        std::unique_ptr<DragFadeWork> work(static_cast<DragFadeWork*>(param));
        RunDragFade(*work);
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// Called from the drag request, on the window's own thread, once a move or
// size loop is about to start.
void BeginDragFade(HWND root, WPARAM kind) {
    DragTranslucency mode = g_settings.dragTranslucency;
    int opacity = g_settings.dragOpacity;
    if (g_uninitializing || mode == DragTranslucency::Off || opacity >= 100) {
        return;
    }
    // A resize is the one drag you may want to watch reflow as it happens,
    // rather than through the window.
    if (mode == DragTranslucency::MoveOnly && kind != kDragMove) {
        return;
    }

    DragFade fade;
    LONG_PTR exStyle = GetWindowLongPtrW(root, GWL_EXSTYLE);
    if (exStyle & WS_EX_LAYERED) {
        // Two states to stay out of (test/layered_probe.cpp shows all of
        // them), and the same reason for both: a window
        // that has nothing to read either composites itself with
        // UpdateLayeredWindow already (which reports no attributes at all) or
        // is layered without having said how yet (which reports none set),
        // and once a flat alpha has been put on a window, its own
        // UpdateLayeredWindow fails from then on.
        if (!GetLayeredWindowAttributes(root, &fade.baseKey, &fade.baseAlpha,
                                        &fade.baseFlags) ||
            !fade.baseFlags) {
            return;
        }
        if (!(fade.baseFlags & LWA_ALPHA)) {
            fade.baseAlpha = 255;  // color-keyed only; no alpha to keep
        }
    } else {
        fade.addedLayered = true;
    }

    BYTE target = DragAlphaFor(fade.baseAlpha, opacity);
    if (target >= fade.baseAlpha) {
        return;  // nothing anyone could see
    }

    {
        std::lock_guard admission(g_registrationMutex);
        std::lock_guard lock(g_fadeMutex);
        // An earlier drag of this window is still fading back. It owns the
        // window's state until it is done, so this drag goes without.
        if (g_uninitializing || g_fades.contains(root) ||
            GetPropW(root, kDragFadeProperty)) {
            return;
        }
        // The high bits identify this image's address range. Another mod
        // version may have its own fade by the time a queued request arrives.
        constexpr UINT_PTR generationMask = 0xffff;
        fade.generation = (reinterpret_cast<UINT_PTR>(&g_fades) & ~generationMask) |
                          (++g_dragFadeGeneration & generationMask);
        if (!SetPropW(root, kDragFadeProperty, reinterpret_cast<HANDLE>(fade.generation))) {
            return;
        }
        if (!TryInstallWindowSubclass(root, DragFadeSubclassProc, kDragFadeSubclassId,
                                      fade.generation)) {
            RemovePropW(root, kDragFadeProperty);
            return;
        }
        g_fades.emplace(root, fade);
    }

    auto* work = new DragFadeWork{root,
                                  GetWindowThreadProcessId(root, nullptr),
                                  PhysicalButtonVk(kind == kDragResize),
                                  fade,
                                  target,
                                  g_settings.dragFadeIn,
                                  g_settings.dragFadeOut};
    if (fade.addedLayered) {
        // Layered but unchanged, so nothing flashes before the fade starts.
        SetWindowLongPtrW(root, GWL_EXSTYLE, exStyle | WS_EX_LAYERED);
        SetLayeredWindowAttributes(root, 0, fade.baseAlpha, LWA_ALPHA);
    }

    if (!StartModThread(DragFadeThread, work)) {
        delete work;
        EndDragFade(root);  // on the window's own thread, so undo it here
    }
}

// The window's thread is asked to take the mod's WS_EX_LAYERED back off, the
// one part of the fade that only it may do. This is the window being put back
// the way it was, so it runs during the teardown as well.
void EndDragFade(HWND hwnd) {
    DragFade fade;
    {
        std::lock_guard<std::mutex> lock(g_fadeMutex);
        auto it = g_fades.find(hwnd);
        if (it == g_fades.end()) {
            return;
        }
        fade = it->second;
        RemoveWindowSubclass(hwnd, DragFadeSubclassProc, kDragFadeSubclassId);
        g_fades.erase(it);
    }

    if (fade.addedLayered) {
        LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE,
                          exStyle & ~(LONG_PTR)WS_EX_LAYERED);
    } else {
        SetLayeredWindowAttributes(hwnd, fade.baseKey, fade.baseAlpha,
                                   fade.baseFlags);
    }
    if (GetPropW(hwnd, kDragFadeProperty) == reinterpret_cast<HANDLE>(fade.generation)) {
        RemovePropW(hwnd, kDragFadeProperty);
    }
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/actions.cpp
////////////////////////////////////////////////////////////////////////////////
// What a mouse gesture with the modifier held does to the window under the
// cursor, and the gesture recognition that decides one happened.
//
// The action itself runs on the window's own thread, like everything else in
// the mod that touches a window: the request is posted with the drag message
// and carried out where the window lives. That way an application that
// handles the system command itself still gets its say, and the UIPI filter
// does not drop the request on its way to a window that belongs to another
// process - a UWP frame, for one.

WindowAction ParseWindowAction(PCWSTR raw, WindowAction whenEmpty) {
    std::wstring s = NormalizeSettingString(raw);
    if (s == L"OFF" || s == L"NONE") {
        return WindowAction::None;
    }
    if (s == L"MAXIMIZE") {
        return WindowAction::ToggleMaximize;
    }
    if (s == L"TITLEBAR") {
        return WindowAction::ToggleTitleBar;
    }
    if (s == L"CLOSE") {
        return WindowAction::Close;
    }
    if (s == L"MINIMIZE") {
        return WindowAction::Minimize;
    }
    // Anything unrecognized, an empty setting included, is what this binding
    // says it does by default.
    return whenEmpty;
}

// Zero follows the double-click speed from the mouse settings, which is what
// the rest of Windows goes by and what most people want.
int DoubleClickTimeMs() {
    int configured = g_settings.doubleClickTime;
    return configured > 0 ? configured : (int)GetDoubleClickTime();
}

static UINT MaximizeOrRestoreCommand(HWND hwnd) {
    return IsZoomed(hwnd) || IsIconic(hwnd) ? SC_RESTORE : SC_MAXIMIZE;
}

static bool IsMenuCommandEnabled(HMENU menu, UINT command) {
    const UINT state = GetMenuState(menu, command, MF_BYCOMMAND);
    return state != static_cast<UINT>(-1) && !(state & (MF_DISABLED | MF_GRAYED));
}

bool IsSystemCommandEnabled(HWND hwnd, UINT command) {
    HMENU menu = GetSystemMenu(hwnd, FALSE);
    return menu && IsMenuCommandEnabled(menu, command);
}

// Runs on the window's own thread, in the message hook, with the request the
// window has just retrieved. Window actions replace it with a message
// for the application's own DispatchMessage to run, the way a drag does.
// Sent from the hook, a close that asks about unsaved work would hold
// its prompt with the hook still on the stack, and the mod could not unload
// until it was answered. Returns whether msg is now that command.
bool TakeWindowAction(MSG* msg, WindowAction action) {
    if (!CanTakeAction(msg->hwnd, action)) {
        return false;
    }
    switch (action) {
        case WindowAction::ToggleMaximize:
            // Through the window's system menu rather than ShowWindow, so an
            // application that does its own thing with SC_MAXIMIZE keeps
            // doing it.
            msg->message = WM_SYSCOMMAND;
            msg->wParam = MaximizeOrRestoreCommand(msg->hwnd);
            break;
        case WindowAction::Close:
            // A tray app can treat SC_CLOSE as an explicit Exit request.
            msg->message = WM_CLOSE;
            msg->wParam = 0;
            break;
        case WindowAction::Minimize:
            msg->message = WM_SYSCOMMAND;
            msg->wParam = SC_MINIMIZE;
            break;
        case WindowAction::ToggleTitleBar:
            HandleFramelessRequest(msg->hwnd, kActionToggle);
            return false;
        case WindowAction::None:
        default:
            return false;
    }
    msg->lParam = 0;
    return true;
}

bool CanTakeAction(HWND root, WindowAction action) {
    if (action == WindowAction::None || !IsWindow(root) ||
        !IsWindowEnabled(root) || IsExcludedClass(root)) {
        return false;
    }
    const LONG_PTR style = GetWindowLongPtrW(root, GWL_STYLE);
    const LONG_PTR exStyle = GetWindowLongPtrW(root, GWL_EXSTYLE);
    if ((style & WS_CHILD) || (exStyle & WS_EX_NOACTIVATE)) {
        return false;
    }

    switch (action) {
        case WindowAction::Close: {
            if (GetClassLongPtrW(root, GCL_STYLE) & CS_NOCLOSE) {
                return false;
            }
            HMENU menu = GetSystemMenu(root, FALSE);
            if (menu) {
                return IsMenuCommandEnabled(menu, SC_CLOSE);
            }
            // Captionless apps without a system menu can still handle WM_CLOSE.
            return !(style & WS_SYSMENU) && !IsFrameWindow(root);
        }
        case WindowAction::Minimize:
            return (style & WS_MINIMIZEBOX) && !IsIconic(root) &&
                   IsFrameWindow(root) && IsSystemCommandEnabled(root, SC_MINIMIZE);
        case WindowAction::ToggleMaximize: {
            if (!IsFrameWindow(root)) {
                return false;
            }
            const UINT command = MaximizeOrRestoreCommand(root);
            if (command == SC_RESTORE) {
                // Windows can leave Restore grayed in the menu even after
                // the window has been maximized, until the menu is opened.
                const HMENU menu = GetSystemMenu(root, FALSE);
                return menu && GetMenuState(menu, SC_RESTORE, MF_BYCOMMAND) != static_cast<UINT>(-1);
            }
            return (style & WS_MAXIMIZEBOX) && IsSystemCommandEnabled(root, command);
        }
        case WindowAction::ToggleTitleBar:
            return IsFrameWindow(root);
        case WindowAction::None:
            return false;
    }
    return false;
}

// With the mouse, the window is the one under the cursor rather than the
// focused one - and that can be one that never takes the focus at all, a
// flyout or a thumbnail of the shell, which closed breaks that part of the
// shell until it restarts. So a window closed this way is a visible one that
// is not a tool window, too.
bool CanTakeActionUnderCursor(HWND root, WindowAction action) {
    return CanTakeAction(root, action) &&
           (action != WindowAction::Close ||
            (IsWindowVisible(root) &&
             !(GetWindowLongPtrW(root, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)));
}

void RequestWindowAction(HWND root, WindowAction action) {
    if (!PostMessageW(root, g_msgDrag, kDragAction, (LPARAM)action)) {
        ModLog(L"Action request for %p failed (%u)", root, GetLastError());
    }
}

////////////////////////////////////////////////////////////////////////////////
// The shortcut: modifiers and one key or mouse button

bool IsMouseButtonVk(UINT vk) {
    return vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON ||
           vk == VK_XBUTTON1 || vk == VK_XBUTTON2;
}

// Which button a message is about, as a virtual key; 0 for anything that is
// not a button press or release.
UINT ButtonVkForMessage(UINT message, WPARAM wParam) {
    switch (message) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONUP:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
        case WM_NCLBUTTONUP:
            return VK_LBUTTON;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
        case WM_RBUTTONUP:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONDBLCLK:
        case WM_NCRBUTTONUP:
            return VK_RBUTTON;
        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
        case WM_MBUTTONUP:
        case WM_NCMBUTTONDOWN:
        case WM_NCMBUTTONDBLCLK:
        case WM_NCMBUTTONUP:
            return VK_MBUTTON;
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK:
        case WM_XBUTTONUP:
        case WM_NCXBUTTONDOWN:
        case WM_NCXBUTTONDBLCLK:
        case WM_NCXBUTTONUP:
            // The button is in the high word for both the client and the
            // non-client messages; only the low word differs between them.
            return GET_XBUTTON_WPARAM(wParam) == XBUTTON2 ? VK_XBUTTON2
                                                          : VK_XBUTTON1;
        default:
            return 0;
    }
}

bool MatchesShortcut(const Hotkey& binding, UINT vk, bool now) {
    if (!binding.vk || binding.vk != vk) {
        return false;
    }
    // Ctrl, Alt and Shift as the thread saw them when it took the message,
    // which is what a keyboard shortcut is about - or, for the keyboard hook,
    // whose thread takes no keyboard input of its own, as they are now. The
    // Win key is asked for globally either way: it belongs to the shell, and
    // a thread's own copy of the keyboard state does not reliably hear about
    // it.
    auto held = [now](int vk) {
        return now ? (GetAsyncKeyState(vk) & 0x8000) != 0 : GetKeyState(vk) < 0;
    };
    bool ctrl = held(VK_CONTROL);
    bool alt = held(VK_MENU);
    bool shift = held(VK_SHIFT);
    bool win = WinKeyDown();
    return ctrl == binding.ctrl && alt == binding.alt &&
           shift == binding.shift && win == binding.win;
}

WindowShortcut FindWindowShortcut(UINT vk, bool now) {
    std::lock_guard lock(g_settings.windowShortcutsMutex);
    for (const auto& shortcut : g_settings.windowShortcuts) {
        if (shortcut.action != WindowAction::None &&
            MatchesShortcut(shortcut.hotkey, vk, now)) {
            return shortcut;
        }
    }
    return {};
}

// Track each consumed press until the matching button is released.
thread_local std::bitset<256> g_swallowedShortcutButtons;

bool HandleShortcutButton(const MSG* msg) {
    UINT vk = ButtonVkForMessage(msg->message, msg->wParam);
    if (!vk) {
        return false;
    }
    g_swallowedShortcutButtons.reset(vk);

    if (g_uninitializing) {
        return false;
    }
    auto [binding, action] = FindWindowShortcut(vk);
    if (action == WindowAction::None) {
        return false;
    }

    HWND root = GetAncestor(msg->hwnd, GA_ROOT);
    if (!root) {
        root = msg->hwnd;
    }
    if (!CanTakeActionUnderCursor(root, action)) {
        return false;  // desktop, taskbar, menus... - normal click
    }

    ModLog(L"Shortcut on %p", root);
    ArmWinMask(binding.win, binding.alt);
    g_swallowedShortcutButtons.set(vk);
    RequestWindowAction(root, action);
    return true;
}

bool HandleShortcutButtonUp(const MSG* msg) {
    UINT vk = ButtonVkForMessage(msg->message, msg->wParam);
    if (!vk || !g_swallowedShortcutButtons.test(vk)) {
        return false;
    }
    g_swallowedShortcutButtons.reset(vk);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The modifier and the wheel: the window grows or shrinks around its center

bool CanScale(HWND root) {
    return IsFrameWindow(root) && (GetWindowLongPtrW(root, GWL_STYLE) & WS_THICKFRAME) &&
           !IsZoomed(root) && !IsIconic(root);
}

// Where the steps so far have taken the window, unrounded. The window itself
// only ever has whole pixels, and a step started from them would let the
// rounding creep: off its place, and to a size a notch back does not undo.
// Good for as long as the window is where the last step put it.
struct ScaleState {
    HWND hwnd;
    RECT applied;  // the frame that step left
    double left, top, width, height;
};
thread_local ScaleState g_scale;

// On the window's own thread. By the step for every notch, either way the
// same, so that a notch up and one down come back to where they began - and
// as far as the window lets itself be sized, and no larger than its monitor's
// work area, which a window keeps its shape by stopping at. Around its center,
// or the cursor, as the settings have it.
void ScaleWindow(HWND root, int wheelDelta) {
    if (!wheelDelta || !CanScale(root)) {
        return;
    }
    // The visible frame is what gets scaled and fitted: the invisible borders
    // around it are the window's, whatever its size.
    RECT window;
    GetWindowRect(root, &window);
    RECT inset = FrameInsetOf(root);
    RECT frame = WindowToFrame(window, inset);
    int extraW = inset.left - inset.right, extraH = inset.top - inset.bottom;
    if (frame.right <= frame.left || frame.bottom <= frame.top) {
        return;
    }
    if (g_scale.hwnd != root || !EqualRect(&g_scale.applied, &frame)) {
        g_scale = {root,
                   frame,
                   (double)frame.left,
                   (double)frame.top,
                   (double)(frame.right - frame.left),
                   (double)(frame.bottom - frame.top)};
    }

    MINMAXINFO limits{};
    limits.ptMinTrackSize = {GetSystemMetrics(SM_CXMINTRACK),
                             GetSystemMetrics(SM_CYMINTRACK)};
    limits.ptMaxTrackSize = {GetSystemMetrics(SM_CXMAXTRACK),
                             GetSystemMetrics(SM_CYMAXTRACK)};
    SendMessageW(root, WM_GETMINMAXINFO, 0, (LPARAM)&limits);
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(root, MONITOR_DEFAULTTONEAREST), &monitor);
    const RECT& work = monitor.rcWork;

    double factor = pow(1 + g_settings.wheelStep / 100.0,
                        (double)wheelDelta / WHEEL_DELTA);
    double most = std::min(
        {(work.right - work.left) / g_scale.width,
         (work.bottom - work.top) / g_scale.height,
         (limits.ptMaxTrackSize.x - extraW) / g_scale.width,
         (limits.ptMaxTrackSize.y - extraH) / g_scale.height});
    double least = std::max((limits.ptMinTrackSize.x - extraW) / g_scale.width,
                            (limits.ptMinTrackSize.y - extraH) / g_scale.height);
    // Only ever towards a limit: a window already past one is not made to
    // jump to it, the other way.
    if (factor > 1) {
        factor = std::min(factor, std::max(most, 1.0));
    } else {
        factor = std::max(factor, std::min(least, 1.0));
    }
    if (factor == 1) {
        return;
    }
    if (IsInMoveSizeLoop()) {
        // Mid-move, the loop would put the window back to the size it
        // started with at the next move of the mouse: the size goes to the
        // drag's subclass, which keeps it up (snap.cpp). Mid-resize, the size
        // is the cursor's.
        ScaleDraggedWindow(root, factor);
        return;
    }

    // The point that stays where it is.
    double anchorX = g_scale.left + g_scale.width / 2;
    double anchorY = g_scale.top + g_scale.height / 2;
    POINT cursor;
    if (g_settings.wheelAnchor == WheelAnchor::Cursor && GetCursorPos(&cursor)) {
        anchorX = cursor.x;
        anchorY = cursor.y;
    }
    g_scale.left = anchorX - (anchorX - g_scale.left) * factor;
    g_scale.top = anchorY - (anchorY - g_scale.top) * factor;
    g_scale.width *= factor;
    g_scale.height *= factor;
    int left = (int)lround(g_scale.left), top = (int)lround(g_scale.top);
    RECT target = FrameToWindow(
        RECT{left, top, left + (int)lround(g_scale.width),
             top + (int)lround(g_scale.height)},
        inset);
    SetWindowPos(root, nullptr, target.left, target.top,
                 target.right - target.left, target.bottom - target.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                     SWP_NOCOPYBITS);
    GetWindowRect(root, &window);
    g_scale.applied = WindowToFrame(window, inset);
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/mouse.cpp
////////////////////////////////////////////////////////////////////////////////
// The presses no message hook gets to see.
//
// Everything in the mod meets a press in the message hook of the thread it is
// for. Content drawn by composition alone - WinUI and XAML: Paint, Windows
// Terminal, WhatsApp, the tabs of File Explorer - is not delivered that way:
// Windows hands the input over such a window to the app's own input stack,
// past every message queue, and goes by the window's region to decide.
//
// So the shell runs a low-level mouse hook as well, next to the keyboard one
// on the same never-busy thread (keyboard.cpp). A press the mod would want
// that lands on such content is taken there and handed to the window, whose
// own thread opens a hole of a few pixels in the content's region under the
// cursor and presses again: the press goes through the hole to the window
// underneath, as a message, and the region closes again the moment it has
// arrived. From there on it is an ordinary press - Windows keeps the button
// state for it and holds the mouse for the window it went to - and the
// message hook does the rest the way it always does, natively.
//
// The window shortcut is simpler: it wants nothing of the press but which
// window it was over, so that hook takes it as it comes, for any window.

constexpr int kHoleHalf = 1;      // around the cursor's pixel
constexpr DWORD kHoldCursorMaxMs = 200;  // see LowLevelMouseProc
constexpr DWORD kUncoverMaxWaitMs = 500;

// Composition draws all of it: a child window without a redirection bitmap.
bool IsCompositionContent(HWND hwnd) {
    return hwnd && (GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CHILD) &&
           (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP);
}

BOOL CALLBACK FindCompositionChildProc(HWND child, LPARAM lParam) {
    if (IsCompositionContent(child)) {
        *reinterpret_cast<bool*>(lParam) = true;
        return FALSE;
    }
    return TRUE;
}

BOOL CALLBACK FindCompositionWindowProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(hwnd) &&
        IsFrameWindow(hwnd)) {
        EnumChildWindows(hwnd, FindCompositionChildProc, lParam);
    }
    return !*reinterpret_cast<bool*>(lParam);
}

// A visible window of this process with such content in it.
bool HasCompositionContentWindow() {
    bool found = false;
    EnumWindows(FindCompositionWindowProc, (LPARAM)&found);
    return found;
}

// The content under the point: the window a hit test finds, or a child of
// it that the hit test went past - XAML Islands content is not found by one,
// and gets the input all the same.
HWND CompositionContentAt(HWND hwnd, POINT pt) {
    if (IsCompositionContent(hwnd)) {
        return hwnd;
    }
    POINT client = pt;
    ScreenToClient(hwnd, &client);
    HWND child = ChildWindowFromPointEx(hwnd, client, CWP_SKIPINVISIBLE);
    return child != hwnd && IsCompositionContent(child) ? child : nullptr;
}

////////////////////////////////////////////////////////////////////////////////
// On the window's thread: the hole, and the press through it

struct Uncovered {
    HWND hwnd;
    HRGN region;  // what it had, or null for none
    DWORD threadId;
};
// In one place for every thread, so that the teardown can close what is open.
std::mutex g_uncoveredMutex;
std::vector<Uncovered> g_uncovered;

// What shows through the hole is the window underneath, which draws nothing
// there: a speck, for a frame. So the pixels under the cursor are taken from
// the screen first, and shown over the hole until it has closed again - in a
// window of the system's own class, layered and passed through by the mouse,
// so that nothing of the mod's runs in it.
struct Patch {
    HWND hwnd;
    DWORD threadId;
};
std::vector<Patch> g_patches;  // guarded by g_uncoveredMutex
constexpr int kHoleSize = 2 * kHoleHalf + 1;

// With the screen magnified, a picture of it is the magnified one: the
// pixels under the cursor are found where the magnifier shows them, and
// shrunk back to size. Asked only while Windows' Magnifier is up.
struct Magnification {
    float level;
    POINT offset;
};

Magnification ScreenMagnification() {
    Magnification none{1, {0, 0}};
    if (!FindWindowW(L"MagUIClass", nullptr)) {
        return none;
    }
    // From System32 only: in a program run from a folder anyone can write
    // to, a DLL of that name next to it would be loaded instead.
    HMODULE lib = LoadLibraryExW(L"magnification.dll", nullptr,
                                 LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!lib) {
        return none;
    }
    using Init = BOOL(WINAPI*)();
    using Get = BOOL(WINAPI*)(float*, int*, int*);
    auto init = (Init)GetProcAddress(lib, "MagInitialize");
    auto uninit = (Init)GetProcAddress(lib, "MagUninitialize");
    auto get = (Get)GetProcAddress(lib, "MagGetFullscreenTransform");
    Magnification found = none;
    if (init && uninit && get && init()) {
        float level;
        int x, y;
        if (get(&level, &x, &y) && level > 1) {
            found = {level, {x, y}};
        }
        uninit();
    }
    FreeLibrary(lib);
    return found;
}

HWND ShowPatch(POINT pt) {
    POINT pos{pt.x - kHoleHalf, pt.y - kHoleHalf};
    HDC screen = GetDC(nullptr);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, kHoleSize, kHoleSize);
    HGDIOBJ old = SelectObject(memory, bitmap);
    Magnification mag = ScreenMagnification();
    if (mag.level > 1) {
        int side = (int)(kHoleSize * mag.level + 0.5f);
        StretchBlt(memory, 0, 0, kHoleSize, kHoleSize, screen,
                   (int)((pos.x - mag.offset.x) * mag.level + 0.5f),
                   (int)((pos.y - mag.offset.y) * mag.level + 0.5f), side, side,
                   SRCCOPY);
    } else {
        BitBlt(memory, 0, 0, kHoleSize, kHoleSize, screen, pos.x, pos.y,
               SRCCOPY);
    }
    HWND patch = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
            WS_EX_NOACTIVATE,
        L"Static", nullptr, WS_POPUP, pos.x, pos.y, kHoleSize, kHoleSize,
        nullptr, nullptr, nullptr, nullptr);
    if (patch) {
        POINT source{0, 0};
        SIZE size{kHoleSize, kHoleSize};
        BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, 0};
        UpdateLayeredWindow(patch, screen, &pos, &size, memory, &source, 0,
                            &blend, ULW_OPAQUE);
        ShowWindow(patch, SW_SHOWNOACTIVATE);
    }
    SelectObject(memory, old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    return patch;
}

void RestoreUncovered(bool allThreads) {
    DWORD threadId = GetCurrentThreadId();
    std::vector<Uncovered> closing;
    std::vector<HWND> patches;
    {
        std::lock_guard<std::mutex> lock(g_uncoveredMutex);
        for (auto it = g_uncovered.begin(); it != g_uncovered.end();) {
            if (allThreads || it->threadId == threadId) {
                closing.push_back(*it);
                it = g_uncovered.erase(it);
            } else {
                it++;
            }
        }
        for (auto it = g_patches.begin(); it != g_patches.end();) {
            if (it->threadId == threadId) {
                patches.push_back(it->hwnd);
                it = g_patches.erase(it);
            } else if (allThreads) {
                PostMessageW(it->hwnd, WM_CLOSE, 0, 0);
                it = g_patches.erase(it);
            } else {
                it++;
            }
        }
    }
    // Outside the lock: the teardown, closing a window of another thread,
    // waits for that thread, which may be about to take the lock itself. The
    // window keeps the region it is given, so the saved one is handed back
    // rather than freed here.
    for (const Uncovered& u : closing) {
        if (!SetWindowRgn(u.hwnd, u.region, FALSE) && u.region) {
            DeleteObject(u.region);
        }
    }
    // The patch goes once the closed hole is on the screen, and no later: a
    // drag about to start takes the window away from under it, and a patch
    // left behind would show where the window was.
    if (!patches.empty()) {
        DwmFlush();
        for (HWND patch : patches) {
            DestroyWindow(patch);
        }
    }
}

void RestoreAllUncovered() {
    RestoreUncovered(true);
}

bool HasUncoveredWindows() {
    std::lock_guard lock(g_uncoveredMutex);
    return !g_uncovered.empty() || !g_patches.empty();
}

// The press has come through, so the content can have its region back.
// Should it have gone somewhere else after all, the shell's hook, which saw
// it go, says so too (kDragCover).
void RestoreUncoveredAfterReplay() {
    if (GetMessageExtraInfo() == (LPARAM)kReplayMarker) {
        RestoreUncovered();
    }
}

struct LayerSearch {
    POINT pt;
    std::vector<HWND> layers;
};

BOOL CALLBACK FindLayerProc(HWND child, LPARAM lParam) {
    auto* search = reinterpret_cast<LayerSearch*>(lParam);
    RECT rc;
    if (IsWindowVisible(child) && IsCompositionContent(child) &&
        GetWindowRect(child, &rc) && PtInRect(&rc, search->pt)) {
        search->layers.push_back(child);
    }
    return TRUE;
}

// Not under g_uncoveredMutex: the content can be another thread's, and
// SetWindowRgn on its window waits for that thread. The hole is added to
// `holes`, for the caller to record.
bool OpenHole(HWND content, POINT pt, std::vector<Uncovered>* holes) {
    RECT rc;
    GetWindowRect(content, &rc);
    HRGN saved = CreateRectRgn(0, 0, 0, 0);
    if (GetWindowRgn(content, saved) == ERROR) {
        DeleteObject(saved);
        saved = nullptr;
    }
    HRGN region = CreateRectRgn(0, 0, rc.right - rc.left, rc.bottom - rc.top);
    if (saved) {
        CombineRgn(region, saved, nullptr, RGN_COPY);
    }
    int x = pt.x - rc.left, y = pt.y - rc.top;
    HRGN hole = CreateRectRgn(x - kHoleHalf, y - kHoleHalf, x + kHoleHalf + 1,
                              y + kHoleHalf + 1);
    CombineRgn(region, region, hole, RGN_DIFF);
    DeleteObject(hole);
    if (!SetWindowRgn(content, region, FALSE)) {
        DeleteObject(region);
        if (saved) {
            DeleteObject(saved);
        }
        return false;
    }
    holes->push_back({content, saved, GetCurrentThreadId()});
    return true;
}

// The holes under the cursor, in the content of `root` there. Returns whether
// one opened.
bool UncoverUnderCursor(HWND root) {
    // In pixels, whatever the application is aware of: the region, the
    // cursor and the window under it all have to agree.
    DPI_AWARENESS_CONTEXT previous = SetThreadDpiAwarenessContext(
        DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    POINT pt;
    GetCursorPos(&pt);
    bool opened = false;
    HWND content = CompositionContentAt(WindowFromPoint(pt), pt);
    if (content && GetAncestor(content, GA_ROOT) == root) {
        // Such content can lie on more of it - File Explorer's title bar on
        // its tabs: the hole goes through every layer at the point, or the
        // press would only find the next one down.
        LayerSearch search{pt, {}};
        EnumChildWindows(root, FindLayerProc, (LPARAM)&search);

        // The patch on the screen first, then the holes under it.
        HWND patch = ShowPatch(pt);
        if (patch) {
            DwmFlush();
        }
        std::vector<Uncovered> holes;
        for (HWND layer : search.layers) {
            if (!g_uninitializing) {
                OpenHole(layer, pt, &holes);
            }
        }
        // Recorded under the lock - unless the teardown has closed everything
        // there was meanwhile, and would miss these: they close again here.
        {
            std::lock_guard<std::mutex> lock(g_uncoveredMutex);
            opened = !g_uninitializing && !holes.empty();
            if (opened) {
                g_uncovered.insert(g_uncovered.end(), holes.begin(),
                                   holes.end());
                if (patch) {
                    g_patches.push_back({patch, GetCurrentThreadId()});
                }
            }
        }
        if (!opened) {
            for (const Uncovered& u : holes) {
                SetWindowRgn(u.hwnd, u.region, FALSE);
            }
            if (patch) {
                DestroyWindow(patch);
            }
        }
    }
    SetThreadDpiAwarenessContext(previous);
    return opened;
}

// What the shell's hook takes for a drag: the left or the right button going
// down, nothing else.
bool IsTakenPress(LPARAM lParam) {
    return HIWORD(lParam) == 0 && (LOWORD(lParam) == MOUSEEVENTF_LEFTDOWN ||
                                   LOWORD(lParam) == MOUSEEVENTF_RIGHTDOWN);
}

// The request is a message let through UIPI, so that the shell's hook can
// reach elevated windows - which lets any process send it. So the press goes
// in again only as the hook asks for it: a drag's button, with the modifier
// held this moment, through a hole that opened. Anything else presses
// nothing.
void UncoverAndPress(HWND root, const MSG* msg) {
    RestoreUncovered();
    // A window too busy to get to it in time doesn't press long after the
    // fact: the press is lost, the way it would be to a window that hangs.
    if (g_uninitializing || GetTickCount() - msg->time > kUncoverMaxWaitMs ||
        !IsTakenPress(msg->lParam) || !IsDragModifierDown() ||
        !UncoverUnderCursor(root)) {
        return;
    }

    // On the hole, where the cursor is: the shell's hook keeps it there for
    // as long as the press is waiting to go in again.
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = LOWORD(msg->lParam);
    input.mi.dwExtraInfo = kReplayMarker;
    if (!SendInput(1, &input, sizeof(input))) {
        RestoreUncovered();  // no press is coming to close it
    }
}

////////////////////////////////////////////////////////////////////////////////
// In the shell: the hook

constexpr UINT kButtonVk[5] = {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1,
                               VK_XBUTTON2};
constexpr DWORD kDownFlag[5] = {MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_RIGHTDOWN,
                                MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_XDOWN,
                                MOUSEEVENTF_XDOWN};
constexpr DWORD kUpFlag[5] = {MOUSEEVENTF_LEFTUP, MOUSEEVENTF_RIGHTUP,
                              MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_XUP,
                              MOUSEEVENTF_XUP};
constexpr DWORD kXButton[5] = {0, 0, 0, XBUTTON1, XBUTTON2};

int ButtonIndex(WPARAM wParam, DWORD mouseData) {
    switch (wParam) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
            return 0;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
            return 1;
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
            return 2;
        case WM_XBUTTONDOWN:
        case WM_XBUTTONUP:
            return HIWORD(mouseData) == XBUTTON2 ? 4 : 3;
    }
    return -1;
}

// Would the message hook take a press of this button for a drag, over a
// window it can drag? Asked first, before anything about where the press is:
// every click on the system comes by here.
bool WantsButton(int button) {
    return button < 2 && IsDragModifierDown();
}

// The shortcut presses taken by the server thread, one per button.
bool g_takenShortcutButtons[ARRAYSIZE(kButtonVk)];

// The window shortcut needs nothing of the press but where it was, so it is
// asked of the window under the cursor right from here, for whatever window
// that is. A press only reaches the message hook once the window takes it as
// a message, and not every one does: Task Manager's title bar takes its
// presses past every queue, and a window busy enough to open a hole late
// loses them to the Start menu, the Win key let go of by then.
bool TakeShortcutPress(int button, POINT pt) {
    auto [shortcut, action] = FindWindowShortcut(kButtonVk[button], true);
    if (action == WindowAction::None) {
        return false;
    }
    HWND root = GetAncestor(WindowFromPoint(pt), GA_ROOT);
    if (!CanTakeActionUnderCursor(root, action)) {
        return false;  // desktop, taskbar, menus... - a normal click
    }
    ArmWinMask(shortcut.win, shortcut.alt);
    RequestWindowAction(root, action);
    return true;
}

// Only ever touched on the server thread: a press taken and not pressed again
// yet, per button, and whether its button has come up meanwhile.
struct TakenPress {
    bool active;
    bool released;
    DWORD time;
    HWND root;
};
TakenPress g_taken[5];

// A replay whose physical release was swallowed needs its own release.
// Each accepted replay has a timer, owned by the server thread.
struct LateMouseRelease {
    UINT_PTR timer;
    int button;
};
static std::vector<LateMouseRelease> g_lateMouseReleases;

static int TakeLateMouseRelease(UINT_PTR timer) {
    auto it = std::find_if(g_lateMouseReleases.begin(), g_lateMouseReleases.end(),
                           [timer](const LateMouseRelease& release) {
                               return release.timer == timer;
                           });
    if (it == g_lateMouseReleases.end()) {
        return -1;
    }
    const int button = it->button;
    g_lateMouseReleases.erase(it);
    KillTimer(nullptr, timer);
    return button;
}

static void CancelLateMouseReleases(int button) {
    std::erase_if(g_lateMouseReleases, [button](const LateMouseRelease& release) {
        if (release.button != button) {
            return false;
        }
        KillTimer(nullptr, release.timer);
        return true;
    });
}

static LRESULT ForwardMouseButton(int code, WPARAM message, LPARAM data, int button) {
    const LRESULT next = CallNextHookEx(nullptr, code, message, data);
    if (!next) {
        // A forwarded up balances the replay. A new down owns the next up.
        CancelLateMouseReleases(button);
    }
    return next;
}

static INPUT LateMouseReleaseInput(int button) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = kUpFlag[button];
    input.mi.mouseData = kXButton[button];
    input.mi.dwExtraInfo = kReplayMarker;
    return input;
}

static void SendLateMouseReleases(INPUT* inputs, UINT count) {
    if (SendInput(count, inputs, sizeof(INPUT)) != count) {
        ModLog(L"Mouse replay release failed (%u)", GetLastError());
    }
}

static void CALLBACK LateReleaseTimer(HWND, UINT, UINT_PTR id, DWORD) {
    const int button = TakeLateMouseRelease(id);
    if (button >= 0) {
        INPUT input = LateMouseReleaseInput(button);
        SendLateMouseReleases(&input, 1);
    }
}

void FlushLateMouseReleases() {
    if (g_lateMouseReleases.empty()) {
        return;
    }
    std::vector<INPUT> inputs;
    inputs.reserve(g_lateMouseReleases.size());
    for (const LateMouseRelease& release : std::exchange(g_lateMouseReleases, {})) {
        KillTimer(nullptr, release.timer);
        inputs.push_back(LateMouseReleaseInput(release.button));
    }
    // SendInput inserts a batch without interleaving other mouse input.
    SendLateMouseReleases(inputs.data(), static_cast<UINT>(inputs.size()));
}

// Two fingers on a touchpad, over a program that scrolls with them itself -
// Chrome, Discord, Spotify: Windows asks the program first, with
// DM_POINTERHITTEST, whether it takes the contact. With the modifier held,
// over a window the wheel can scale, the program is not to hear the question.
// Windows makes the gesture into wheel input, which the shell's mouse hook
// takes in turn (TakeWheel).
//
// The question is sent, not posted, so the message hook never sees it. What
// does is the hook on sent messages, a moment before the window's procedure
// is called: it puts a subclass of ours on the window for just that one
// message, which answers it the way a window that does not take touchpads
// does, and takes itself off again. File Explorer asks nothing of the kind:
// it scrolls its touchpad gestures some other way, and goes on doing so.
static bool TouchpadGoesToWheel(HWND hwnd, WPARAM pointerHitTest) {
    POINTER_INPUT_TYPE type;
    return g_settings.wheelScale && IsDragModifierDown() &&
           GetPointerType(GET_POINTERID_WPARAM(pointerHitTest), &type) &&
           type == PT_TOUCHPAD && CanScale(GetAncestor(hwnd, GA_ROOT));
}

constexpr UINT_PTR kTouchpadSubclassId = 0x48597074;  // 'Hypt'
// The windows with that subclass on, for the teardown to take it off should
// the message it waits for not have come.
std::mutex g_touchpadMutex;
std::vector<HWND> g_touchpadAsked;

void EndKeepingTouchpad(HWND hwnd);

LRESULT CALLBACK TouchpadSubclassProc(HWND hwnd,
                                      UINT uMsg,
                                      WPARAM wParam,
                                      LPARAM lParam,
                                      UINT_PTR,
                                      DWORD_PTR) {
    ModRef ref;  // the image must not go away under this procedure

    if (uMsg == DM_POINTERHITTEST) {
        EndKeepingTouchpad(hwnd);
        if (!g_uninitializing && TouchpadGoesToWheel(hwnd, wParam)) {
            return DefWindowProcW(hwnd, uMsg, wParam, lParam);
        }
    } else if (uMsg == WM_NCDESTROY) {
        EndKeepingTouchpad(hwnd);
    } else if (uMsg == g_msgDrag && wParam == kDragUntouch &&
               (lParam == 0 || IsModTeardownRequest(lParam))) {
        EndKeepingTouchpad(hwnd);
        return 0;
    }
    return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

void EndKeepingTouchpad(HWND hwnd) {
    {
        std::lock_guard<std::mutex> lock(g_touchpadMutex);
        auto it = std::find(g_touchpadAsked.begin(), g_touchpadAsked.end(), hwnd);
        if (it == g_touchpadAsked.end()) {
            return;
        }
        g_touchpadAsked.erase(it);
    }
    RemoveWindowSubclass(hwnd, TouchpadSubclassProc, kTouchpadSubclassId);
}

// From the hook on sent messages, on the window's own thread.
void KeepTouchpadFromApp(HWND hwnd, WPARAM pointerHitTest) {
    if (g_uninitializing || !TouchpadGoesToWheel(hwnd, pointerHitTest)) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_touchpadMutex);
    if (std::find(g_touchpadAsked.begin(), g_touchpadAsked.end(), hwnd) !=
            g_touchpadAsked.end() ||
        g_uninitializing) {
        return;
    }
    if (TryInstallWindowSubclass(hwnd, TouchpadSubclassProc, kTouchpadSubclassId, 0)) {
        g_touchpadAsked.push_back(hwnd);
    }
}

std::vector<HWND> SnapshotTouchpadWindows() {
    std::lock_guard<std::mutex> lock(g_touchpadMutex);
    return g_touchpadAsked;
}

// Only touched on the server thread: the window the wheel last went to, and
// when. A turn of the wheel stays with its window for as long as it goes on:
// a window grown or shrunk out from under the cursor is still the one the
// next notch is for, not whatever the cursor is over now. It ends when the
// modifier comes up, or when the wheel has rested this long.
HWND g_wheelRoot;
DWORD g_wheelAt;
constexpr DWORD kWheelTurnMs = 500;

void EndWheelTurn() {
    g_wheelRoot = nullptr;
}

// The window the wheel is for: the one the turn is going to, or one being
// moved, wherever the cursor has got to by now - or else the one under the
// cursor.
HWND WheelTarget(POINT pt, DWORD time) {
    if (g_wheelRoot && time - g_wheelAt < kWheelTurnMs &&
        IsWindow(g_wheelRoot) && CanScale(g_wheelRoot)) {
        return g_wheelRoot;
    }
    HWND under = GetAncestor(WindowFromPoint(pt), GA_ROOT);
    for (HWND candidate : {under, g_wheelRoot}) {
        GUITHREADINFO info{sizeof(info)};
        if (candidate && IsWindow(candidate) &&
            GetGUIThreadInfo(GetWindowThreadProcessId(candidate, nullptr),
                             &info) &&
            (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize &&
            (candidate == under ||
             GetAncestor(info.hwndMoveSize, GA_ROOT) == candidate)) {
            return GetAncestor(info.hwndMoveSize, GA_ROOT);
        }
    }
    return under;
}

// The wheel turned with the modifier held, over a window: it is the window's
// to grow or shrink by (actions.cpp), rather than the app's to scroll. Taken
// here for every window alike, so it needs no hole: the window is asked, and
// not pressed again.
bool TakeWheel(const MSLLHOOKSTRUCT* info) {
    if (!g_settings.wheelScale || info->dwExtraInfo == kInjectedMarker ||
        !IsDragModifierDown()) {
        return false;
    }
    // Any window's, here as in the shell: with an elevated window in front,
    // the shell's hook is not called at all, and this one - in front of it in
    // the chain - is the only one to see the wheel.
    HWND root = WheelTarget(info->pt, info->time);
    if (!CanScale(root)) {
        return false;
    }
    g_wheelRoot = root;
    g_wheelAt = info->time;
    PostMessageW(root, g_msgDrag, kDragScale, (short)HIWORD(info->mouseData));
    ArmWinMask(g_settings.dragModifier == DragModifier::Win,
               g_settings.dragModifier == DragModifier::Alt);
    return true;
}

LRESULT CALLBACK LowLevelMouseProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    if (code != HC_ACTION || !lParam) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    const auto* info = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
    if (g_uninitializing) {
        // Let ordinary input through while the server is draining. A newer
        // button transition must still supersede this process's pending up.
        const int button = ButtonIndex(wParam, info->mouseData);
        if (button >= 0 && info->dwExtraInfo != kReplayMarker &&
            info->dwExtraInfo != kInjectedMarker) {
            return ForwardMouseButton(code, wParam, lParam, button);
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    // The cursor stays put between a press taken and the press again: moved
    // on, it would take the press past the hole and onto the content. A few
    // milliseconds, and never long, should the window not answer.
    if (wParam == WM_MOUSEMOVE && info->dwExtraInfo != kReplayMarker) {
        for (TakenPress& taken : g_taken) {
            if (taken.active && info->time - taken.time < kHoldCursorMaxMs) {
                return 1;
            }
        }
    }
    if (wParam == WM_MOUSEWHEEL && TakeWheel(info)) {
        return 1;
    }
    int button = ButtonIndex(wParam, info->mouseData);
    if (button < 0) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    bool down = wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN ||
                wParam == WM_MBUTTONDOWN || wParam == WM_XBUTTONDOWN;
    TakenPress& taken = g_taken[button];

    if (info->dwExtraInfo == kReplayMarker) {
        // The press again, through the hole: what it does is up to the
        // window now. One whose button is up already gets its release.
        if (!down || !taken.active) {
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
        taken.active = false;
        PostMessageW(taken.root, g_msgDrag, kDragCover, 0);
        if (taken.released) {
            const UINT_PTR timer = SetTimer(nullptr, 0, 0, LateReleaseTimer);
            if (!timer) {
                ModLog(L"Mouse replay release timer failed (%u)", GetLastError());
                return 1;  // dropping the replay avoids an unmatched press
            }
            const LRESULT next = CallNextHookEx(nullptr, code, wParam, lParam);
            if (next) {
                KillTimer(nullptr, timer);
            } else {
                g_lateMouseReleases.push_back({timer, button});
            }
            return next;
        }
    } else if (info->dwExtraInfo != kInjectedMarker) {
        if (down) {
            g_takenShortcutButtons[button] = TakeShortcutPress(button, info->pt);
            if (g_takenShortcutButtons[button]) {
                return 1;
            }
        } else if (std::exchange(g_takenShortcutButtons[button], false)) {
            return 1;
        }
        if (down && WantsButton(button)) {
            HWND hwnd = WindowFromPoint(info->pt);
            HWND root = GetAncestor(hwnd, GA_ROOT);
            // An elevated process takes the presses on its own windows, the
            // ones kept from the shell's hook, and leaves the rest to it.
            DWORD pid = 0;
            GetWindowThreadProcessId(root, &pid);
            if ((IsShellProcess() || pid == GetCurrentProcessId()) &&
                IsFrameWindow(root) && CompositionContentAt(hwnd, info->pt)) {
                taken = {true, false, info->time, root};
                PostMessageW(root, g_msgDrag, kDragUncover,
                             MAKELPARAM(kDownFlag[button], kXButton[button]));
                return 1;
            }
            taken.active = false;
        } else if (down) {
            taken.active = false;
        } else if (taken.active) {
            taken.released = true;
            return 1;  // let go of before it went in again: it comes after
        }
    }
    return ForwardMouseButton(code, wParam, lParam, button);
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/snap.cpp
////////////////////////////////////////////////////////////////////////////////
// Magnetic edges while a window is being dragged, the aspect ratio held
// while it is being resized, and the size the mouse wheel gives a window
// while it is being moved.
//
// All three live in the same place: a subclass put on the window for the length of
// the drag, which edits the rectangle the system's loop is about to apply.
// The loop hands it over as WM_MOVING / WM_SIZING - sent messages, which the
// message hook never sees, so a subclass is the only way to them. It goes on
// on the window's own thread when the drag starts and comes off at
// WM_EXITSIZEMOVE, which ends every drag including one cancelled with Esc.
//
// Two things about those loops are measured rather than assumed (see
// test/snap_probe.cpp):
//
//   * The size loop works out its rectangle from the cursor and the corner
//     that is staying put, so overriding it costs nothing: pull away from a
//     snapped edge and the window comes off it.
//   * The move loop instead takes the position it last applied and adds the
//     cursor's movement to it, so an override sticks forever - the window
//     would stay glued to the first line it touched. The position is
//     therefore worked out here from the cursor and the grab offset, which
//     takes that computation away from the loop entirely.
//
// Distances are in the coordinates of the *visible* frame rather than the
// window rectangle: a window carries an invisible resize border several
// pixels wide on three sides, so two windows whose window rectangles touch
// have a visible gap of twice that between them.

struct SnapState {
    WPARAM kind = kDragMove;
    DragSource source = DragSource::Modifier;
    POINT grabOffset{};  // cursor minus the window's top left, at the start
    SIZE grabSize{};     // the size that offset was taken at
    RECT startFrame{};   // the visible frame at the start, for the ratio
    RECT inset{};        // the visible frame minus the window rectangle
    std::vector<RECT> windows;   // the frames of the other windows
    std::vector<RECT> monitors;  // the work areas to snap to
    // The frame size the wheel has given the window mid-move, unrounded - or
    // none. The loop goes on with the size it started with otherwise.
    double scaledWidth = 0, scaledHeight = 0;
    // Where on that frame the cursor holds it, unrounded.
    double holdX = 0, holdY = 0;
};

std::mutex g_snapMutex;
std::unordered_map<HWND, SnapState> g_snaps;

constexpr UINT_PTR kSnapSubclassId = 0x48597073;  // 'Hyps'

////////////////////////////////////////////////////////////////////////////////
// Geometry

// Compare DWM's physical bounds with a physical GetWindowRect. Scale the
// resulting offsets using the caller's bounds for this window, so the frame
// stays in the same screen coordinates as the caller's cursor and hit tests.
RECT FrameInsetInWindowCoordinates(HWND hwnd, const RECT& window) {
    RECT physicalWindow = window;
    if (GetAwarenessFromDpiAwarenessContext(GetThreadDpiAwarenessContext()) !=
        DPI_AWARENESS_PER_MONITOR_AWARE) {
        const auto previous = SetThreadDpiAwarenessContext(
            DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE);
        if (!previous) {
            return RECT{};
        }
        const bool gotWindow = GetWindowRect(hwnd, &physicalWindow);
        SetThreadDpiAwarenessContext(previous);
        if (!gotWindow) {
            return RECT{};
        }
    }
    const LONG physicalWidth = physicalWindow.right - physicalWindow.left;
    const LONG physicalHeight = physicalWindow.bottom - physicalWindow.top;
    RECT frame{};
    if (physicalWidth <= 0 || physicalHeight <= 0 ||
        FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS,
                                     &frame, sizeof(frame))) ||
        frame.left >= frame.right || frame.top >= frame.bottom) {
        return RECT{};
    }
    const LONG width = window.right - window.left;
    const LONG height = window.bottom - window.top;
    return RECT{MulDiv(frame.left - physicalWindow.left, width, physicalWidth),
                MulDiv(frame.top - physicalWindow.top, height, physicalHeight),
                MulDiv(frame.right - physicalWindow.right, width, physicalWidth),
                MulDiv(frame.bottom - physicalWindow.bottom, height, physicalHeight)};
}

RECT FrameInsetOf(HWND hwnd) {
    RECT window{};
    return GetWindowRect(hwnd, &window)
               ? FrameInsetInWindowCoordinates(hwnd, window)
               : RECT{};
}

RECT WindowToFrame(const RECT& rc, const RECT& inset) {
    return RECT{rc.left + inset.left, rc.top + inset.top,
                rc.right + inset.right, rc.bottom + inset.bottom};
}

RECT FrameToWindow(const RECT& rc, const RECT& inset) {
    return RECT{rc.left - inset.left, rc.top - inset.top,
                rc.right - inset.right, rc.bottom - inset.bottom};
}

// Where a window's visible frame is, in the coordinates this process sees.
RECT VisibleFrameOf(HWND hwnd) {
    RECT window{};
    if (!GetWindowRect(hwnd, &window)) {
        return RECT{};
    }
    return WindowToFrame(window, FrameInsetInWindowCoordinates(hwnd, window));
}

bool RangesOverlap(int aLow, int aHigh, int bLow, int bHigh) {
    return aLow < bHigh && bLow < aHigh;
}

// The closest of the lines to this edge, or the edge itself when none of them
// is near enough.
int SnappedEdge(int edge, const std::vector<int>& lines, int limit) {
    int best = edge;
    int bestDistance = limit + 1;
    for (int line : lines) {
        int distance = abs(line - edge);
        if (distance <= limit && distance < bestDistance) {
            best = line;
            bestDistance = distance;
        }
    }
    return best;
}

// Where an edge of ours may land: against a neighbour with the gap between
// them, flush with the same edge of one, or at the edge of a work area. Only
// neighbours that overlap us on the other axis count, or sit right beside us
// on it - a window far above is not something this one is lining up with,
// but the one it has just been put next to is, top to top.
void CollectLines(const SnapState& state,
                  const RECT& frame,
                  bool horizontal,
                  int limit,
                  std::vector<int>* forLow,
                  std::vector<int>* forHigh) {
    int windowGap = g_settings.snapWindowGap;
    int monitorGap = g_settings.snapMonitorGap;
    SnapMode mode = g_settings.snap;
    int reach = windowGap + limit;
    int acrossLow = horizontal ? frame.top : frame.left;
    int acrossHigh = horizontal ? frame.bottom : frame.right;

    if (mode == SnapMode::Both || mode == SnapMode::Windows) {
        for (const RECT& other : state.windows) {
            int theirLow = horizontal ? other.left : other.top;
            int theirHigh = horizontal ? other.right : other.bottom;
            int theirAcrossLow = horizontal ? other.top : other.left;
            int theirAcrossHigh = horizontal ? other.bottom : other.right;
            if (!RangesOverlap(acrossLow - reach, acrossHigh + reach, theirAcrossLow,
                               theirAcrossHigh)) {
                continue;
            }
            forLow->push_back(theirHigh + windowGap);  // against its far side
            forLow->push_back(theirLow);               // or flush with it
            forHigh->push_back(theirLow - windowGap);
            forHigh->push_back(theirHigh);
        }
    }

    if (mode == SnapMode::Both || mode == SnapMode::Monitor) {
        for (const RECT& work : state.monitors) {
            int workAcrossLow = horizontal ? work.top : work.left;
            int workAcrossHigh = horizontal ? work.bottom : work.right;
            if (!RangesOverlap(acrossLow, acrossHigh, workAcrossLow,
                               workAcrossHigh)) {
                continue;
            }
            int workLow = horizontal ? work.left : work.top;
            int workHigh = horizontal ? work.right : work.bottom;
            forLow->push_back(workLow + monitorGap);
            forHigh->push_back(workHigh - monitorGap);
        }
    }
}

// A move shifts the whole window, so each axis takes the one correction that
// suits it best: moving a single edge here would resize the window instead.
void SnapMovedFrame(const SnapState& state, int limit, RECT* frame) {
    for (int axis = 0; axis < 2; axis++) {
        bool horizontal = axis == 0;
        std::vector<int> forLow, forHigh;
        CollectLines(state, *frame, horizontal, limit, &forLow, &forHigh);

        int low = horizontal ? frame->left : frame->top;
        int high = horizontal ? frame->right : frame->bottom;
        int shiftLow = SnappedEdge(low, forLow, limit) - low;
        int shiftHigh = SnappedEdge(high, forHigh, limit) - high;
        int shift = shiftLow;
        if (shiftLow == 0) {
            shift = shiftHigh;
        } else if (shiftHigh != 0 && abs(shiftHigh) < abs(shiftLow)) {
            shift = shiftHigh;
        }

        if (horizontal) {
            frame->left += shift;
            frame->right += shift;
        } else {
            frame->top += shift;
            frame->bottom += shift;
        }
    }
}

bool EdgeMovesLeft(UINT edge) {
    return edge == WMSZ_LEFT || edge == WMSZ_TOPLEFT || edge == WMSZ_BOTTOMLEFT;
}
bool EdgeMovesRight(UINT edge) {
    return edge == WMSZ_RIGHT || edge == WMSZ_TOPRIGHT ||
           edge == WMSZ_BOTTOMRIGHT;
}
bool EdgeMovesTop(UINT edge) {
    return edge == WMSZ_TOP || edge == WMSZ_TOPLEFT || edge == WMSZ_TOPRIGHT;
}
bool EdgeMovesBottom(UINT edge) {
    return edge == WMSZ_BOTTOM || edge == WMSZ_BOTTOMLEFT ||
           edge == WMSZ_BOTTOMRIGHT;
}

// A resize moves the edges the user has hold of and leaves the rest where
// they are, so each of those edges snaps on its own.
void SnapSizedFrame(const SnapState& state, UINT edge, int limit, RECT* frame) {
    for (int axis = 0; axis < 2; axis++) {
        bool horizontal = axis == 0;
        std::vector<int> forLow, forHigh;
        CollectLines(state, *frame, horizontal, limit, &forLow, &forHigh);

        bool lowMoves = horizontal ? EdgeMovesLeft(edge) : EdgeMovesTop(edge);
        bool highMoves =
            horizontal ? EdgeMovesRight(edge) : EdgeMovesBottom(edge);
        LONG& low = horizontal ? frame->left : frame->top;
        LONG& high = horizontal ? frame->right : frame->bottom;
        if (lowMoves) {
            low = SnappedEdge(low, forLow, limit);
        }
        if (highMoves) {
            high = SnappedEdge(high, forHigh, limit);
        }
    }
}

// Keeps the shape the window started the resize with. The corner the user is
// not holding stays where it is, and on a corner drag the axis that moved
// further decides - so the window follows the cursor instead of fighting it.
void ApplyAspectRatio(UINT edge, const RECT& start, RECT* rc) {
    int startWidth = start.right - start.left;
    int startHeight = start.bottom - start.top;
    if (startWidth <= 0 || startHeight <= 0) {
        return;
    }
    double ratio = (double)startWidth / startHeight;
    int width = rc->right - rc->left;
    int height = rc->bottom - rc->top;

    bool horizontalOnly = edge == WMSZ_LEFT || edge == WMSZ_RIGHT;
    bool verticalOnly = edge == WMSZ_TOP || edge == WMSZ_BOTTOM;
    if (horizontalOnly) {
        height = (int)(width / ratio + 0.5);
    } else if (verticalOnly) {
        width = (int)(height * ratio + 0.5);
    } else {
        // A corner follows both axes at once, so the size to take is the one
        // on the shape's own line that is nearest to what the cursor asked
        // for - its projection onto that line. Picking whichever axis moved
        // further instead looks the same most of the time and jumps every
        // time the two swap places, which is wherever the cursor happens to
        // cross the diagonal.
        double t = ((double)width * startWidth + (double)height * startHeight) /
                   ((double)startWidth * startWidth +
                    (double)startHeight * startHeight);
        if (t < 0.0) {
            t = 0.0;
        }
        width = (int)(startWidth * t + 0.5);
        height = (int)(startHeight * t + 0.5);
    }

    if (EdgeMovesLeft(edge)) {
        rc->left = rc->right - width;
    } else {
        rc->right = rc->left + width;
    }
    if (EdgeMovesTop(edge)) {
        rc->top = rc->bottom - height;
    } else {
        rc->bottom = rc->top + height;
    }
}

////////////////////////////////////////////////////////////////////////////////
// What the loop hands over

int SnapDistancePx(HWND hwnd) {
    return MulDiv(g_settings.snapDistance, (int)WindowDpi(hwnd), 96);
}

// Asked about globally rather than through the thread's own copy of the
// keyboard state: these keys are pressed and let go of in the middle of a
// drag, and what matters is whether the key is down now, not whether the
// window's thread has got round to hearing about it.
bool ModifierHeld(UINT vk) {
    return vk != 0 && (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}

bool KeepAspectHeld() {
    return ModifierHeld(g_settings.keepAspectVk);
}

// Whether the magnet applies right now. The extra key can turn it on while it
// is held, or turn it off while it is held, or not exist at all.
bool SnapAllowedWith(bool modifierDown) {
    if (g_settings.snap == SnapMode::Off) {
        return false;
    }
    if (g_settings.snapModifierVk == 0) {
        return true;
    }
    return g_settings.snapModifierHold ? modifierDown : !modifierDown;
}

bool SnapAllowed() {
    return SnapAllowedWith(ModifierHeld(g_settings.snapModifierVk));
}

void AdjustMove(HWND hwnd, const SnapState& state, RECT* rc) {
    bool snapping = g_settings.snap != SnapMode::Off && SnapAllowed();
    bool scaled = state.scaledWidth > 0;
    if (!snapping && !scaled) {
        return;  // nothing to add to the loop's own rectangle
    }
    // The loop's own proposal is thrown away: it works the position out from
    // the rectangle it last applied, so anything changed here would be built
    // on from then on and the window would never come off the line again.
    POINT cursor;
    if (!GetCursorPos(&cursor)) {
        return;
    }
    int width = rc->right - rc->left;
    int height = rc->bottom - rc->top;
    if (scaled) {
        // The frame's size plus the invisible border's.
        width = (int)lround(state.scaledWidth) + state.inset.left -
                state.inset.right;
        height = (int)lround(state.scaledHeight) + state.inset.top -
                 state.inset.bottom;
    }

    POINT offset = state.grabOffset;
    if (state.grabSize.cx > 0 && state.grabSize.cy > 0 &&
        (width != state.grabSize.cx || height != state.grabSize.cy)) {
        // The loop resized the window mid-drag: a maximized one being
        // restored, or a move onto a monitor with a different scale. Keep the
        // cursor where it was on the window rather than where it was in
        // pixels.
        offset.x = MulDiv(offset.x, width, state.grabSize.cx);
        offset.y = MulDiv(offset.y, height, state.grabSize.cy);
    }

    RECT window{cursor.x - offset.x, cursor.y - offset.y, 0, 0};
    window.right = window.left + width;
    window.bottom = window.top + height;

    RECT frame = WindowToFrame(window, state.inset);
    if (snapping) {
        SnapMovedFrame(state, SnapDistancePx(hwnd), &frame);
    }
    *rc = FrameToWindow(frame, state.inset);
}

// The wheel turned while the window is being moved: the window takes the new
// size at once, and the loop with every step from now on. Around the point
// the cursor holds it by, which stays under the cursor - or, as the settings
// may have it, around its center.
//
// Where the cursor holds it is the drag's own grab offset, not where the
// window is on the screen: the window is always a step of the loop behind
// the cursor, and a hold worked out from it would take that lag in with
// every notch, until the window had crept out from under the cursor.
// Returns false if this is not a move of the mod's, which then has no size to
// keep up.
bool ScaleDraggedWindow(HWND hwnd, double factor) {
    POINT cursor;
    RECT window;
    if (!GetCursorPos(&cursor) || !GetWindowRect(hwnd, &window)) {
        return false;
    }
    RECT target;
    {
        std::lock_guard<std::mutex> lock(g_snapMutex);
        auto it = g_snaps.find(hwnd);
        if (it == g_snaps.end() || it->second.kind != kDragMove ||
            it->second.source != DragSource::Modifier) {
            return false;
        }
        SnapState& state = it->second;
        const RECT& inset = state.inset;
        if (state.scaledWidth <= 0) {
            // The size the loop has given the window, and the offset at it -
            // which the loop keeps in proportion when it changes the size, a
            // maximized window being restored.
            int width = window.right - window.left;
            int height = window.bottom - window.top;
            POINT offset = state.grabOffset;
            if (state.grabSize.cx > 0 && state.grabSize.cy > 0) {
                offset.x = MulDiv(offset.x, width, state.grabSize.cx);
                offset.y = MulDiv(offset.y, height, state.grabSize.cy);
            }
            state.scaledWidth = width - inset.left + inset.right;
            state.scaledHeight = height - inset.top + inset.bottom;
            state.holdX = offset.x - inset.left;
            state.holdY = offset.y - inset.top;
        }
        double width = state.scaledWidth * factor;
        double height = state.scaledHeight * factor;
        if (g_settings.wheelAnchor == WheelAnchor::Center) {
            state.holdX += (width - state.scaledWidth) / 2;
            state.holdY += (height - state.scaledHeight) / 2;
        } else {
            state.holdX *= factor;
            state.holdY *= factor;
        }
        state.scaledWidth = width;
        state.scaledHeight = height;

        int left = cursor.x - (int)lround(state.holdX);
        int top = cursor.y - (int)lround(state.holdY);
        RECT frame{left, top, left + (int)lround(width),
                   top + (int)lround(height)};
        target = FrameToWindow(frame, inset);
        state.grabOffset = POINT{cursor.x - target.left, cursor.y - target.top};
        state.grabSize = SIZE{target.right - target.left,
                              target.bottom - target.top};
    }
    SetWindowPos(hwnd, nullptr, target.left, target.top,
                 target.right - target.left, target.bottom - target.top,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
                     SWP_NOCOPYBITS);
    return true;
}

void AdjustSize(HWND hwnd, const SnapState& state, UINT edge, RECT* rc) {
    bool keepAspect = KeepAspectHeld();
    if (!keepAspect && !SnapAllowed()) {
        return;
    }
    // Both work on the visible frame: the shape the user sees is the one
    // between the borders, not the one the window rectangle describes.
    RECT frame = WindowToFrame(*rc, state.inset);
    if (keepAspect) {
        // The ratio and the magnet want different rectangles, and the one the
        // user is holding a key down for wins.
        ApplyAspectRatio(edge, state.startFrame, &frame);
    } else {
        SnapSizedFrame(state, edge, SnapDistancePx(hwnd), &frame);
    }
    *rc = FrameToWindow(frame, state.inset);
}

////////////////////////////////////////////////////////////////////////////////
// The neighbours to line up with

struct NeighbourSearch {
    HWND dragged;
    SnapState* state;
};

BOOL CALLBACK CollectWindowProc(HWND hwnd, LPARAM lParam) {
    auto* search = (NeighbourSearch*)lParam;
    if (hwnd == search->dragged || !IsWindowVisible(hwnd) || IsIconic(hwnd) ||
        !IsFrameWindow(hwnd)) {
        return TRUE;
    }
    BOOL cloaked = FALSE;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked,
                                        sizeof(cloaked))) &&
        cloaked) {
        return TRUE;  // another virtual desktop, or a suspended app
    }

    RECT frame = VisibleFrameOf(hwnd);
    if (frame.right > frame.left && frame.bottom > frame.top) {
        search->state->windows.push_back(frame);
    }
    return TRUE;
}

BOOL CALLBACK CollectMonitorProc(HMONITOR monitor, HDC, LPRECT, LPARAM lParam) {
    auto* state = (SnapState*)lParam;
    MONITORINFO info{sizeof(info)};
    if (GetMonitorInfoW(monitor, &info)) {
        state->monitors.push_back(info.rcWork);
    }
    return TRUE;
}

// Once per drag: windows do not move while one is going on, and asking for
// them again at every step would be forty times a second.
void CollectNeighbours(HWND dragged, SnapState* state) {
    NeighbourSearch search{dragged, state};
    EnumWindows(CollectWindowProc, (LPARAM)&search);
    EnumDisplayMonitors(nullptr, nullptr, CollectMonitorProc, (LPARAM)state);
}

////////////////////////////////////////////////////////////////////////////////
// The subclass

LRESULT CALLBACK SnapSubclassProc(HWND hwnd,
                                  UINT uMsg,
                                  WPARAM wParam,
                                  LPARAM lParam,
                                  UINT_PTR uIdSubclass,
                                  DWORD_PTR dwRefData) {
    ModRef ref;  // the image must not go away under this procedure

    if (uMsg == g_msgDrag && wParam == kDragUnsnap &&
        (lParam == 0 || IsModTeardownRequest(lParam))) {
        EndDragSnap(hwnd);
        return 0;
    }
    if (g_uninitializing && uMsg != WM_NCDESTROY) {
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }

    switch (uMsg) {
        case WM_MOVING:
        case WM_SIZING: {
            // Ours first and the application's afterwards: whatever it wants
            // to do to the rectangle - a terminal rounding it to whole rows,
            // a window with rules of its own - gets the last word.
            std::lock_guard<std::mutex> lock(g_snapMutex);
            auto it = g_snaps.find(hwnd);
            if (it == g_snaps.end()) {
                break;
            }
            if (uMsg == WM_MOVING) {
                AdjustMove(hwnd, it->second, (RECT*)lParam);
            } else {
                AdjustSize(hwnd, it->second, (UINT)wParam, (RECT*)lParam);
            }
            break;
        }

        case WM_WINDOWPOSCHANGING: {
            // The loop's last word, as the button comes up: its own
            // rectangle, put in place without a WM_MOVING - at the size it
            // started with, after a turn of the wheel with the mouse held
            // still. It gets the one the moves would have had.
            auto* pos = reinterpret_cast<WINDOWPOS*>(lParam);
            if (pos->flags & SWP_NOSIZE) {
                break;
            }
            std::lock_guard<std::mutex> lock(g_snapMutex);
            auto it = g_snaps.find(hwnd);
            if (it == g_snaps.end() || it->second.kind != kDragMove ||
                it->second.scaledWidth <= 0 ||
                (pos->cx == it->second.grabSize.cx &&
                 pos->cy == it->second.grabSize.cy)) {
                break;
            }
            RECT rc{pos->x, pos->y, pos->x + pos->cx, pos->y + pos->cy};
            AdjustMove(hwnd, it->second, &rc);
            pos->x = rc.left;
            pos->y = rc.top;
            pos->cx = rc.right - rc.left;
            pos->cy = rc.bottom - rc.top;
            pos->flags &= ~SWP_NOMOVE;
            break;
        }

        case WM_DPICHANGED: {
            // The invisible border is measured in pixels, and the window has
            // just changed how big a pixel is.
            const LRESULT result = DefSubclassProc(hwnd, uMsg, wParam, lParam);
            const RECT inset = FrameInsetOf(hwnd);
            std::lock_guard<std::mutex> lock(g_snapMutex);
            auto it = g_snaps.find(hwnd);
            if (it != g_snaps.end()) {
                it->second.inset = inset;
                // And the loop's own size for the new scale is the one to go
                // on with.
                it->second.scaledWidth = it->second.scaledHeight = 0;
            }
            return result;
        }

        case WM_EXITSIZEMOVE:
        case WM_NCDESTROY:
            EndDragSnap(hwnd);
            break;

    }

    return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

std::vector<HWND> SnapshotSnappedWindows() {
    std::lock_guard<std::mutex> lock(g_snapMutex);
    std::vector<HWND> result;
    result.reserve(g_snaps.size());
    for (const auto& [hwnd, state] : g_snaps) {
        result.push_back(hwnd);
    }
    return result;
}

// Called on the window's own thread before the loop's first position update.
void BeginDragSnap(HWND root, WPARAM kind, POINT pt, DragSource source) {
    // A move started with the drag modifier can also be resized by the wheel.
    bool wantSnap = g_settings.snap != SnapMode::Off;
    bool wantRatio = kind == kDragResize && g_settings.keepAspectVk != 0;
    bool wantScale = source == DragSource::Modifier && kind == kDragMove && g_settings.wheelScale;
    if (g_uninitializing || (!wantSnap && !wantRatio && !wantScale) ||
        !CanInstallWindowSubclass(root)) {
        return;
    }

    RECT window{};
    if (!GetWindowRect(root, &window)) {
        return;
    }

    SnapState state;
    state.kind = kind;
    state.source = source;
    state.inset = FrameInsetInWindowCoordinates(root, window);
    state.startFrame = WindowToFrame(window, state.inset);

    state.grabOffset = POINT{pt.x - window.left, pt.y - window.top};
    state.grabSize =
        SIZE{window.right - window.left, window.bottom - window.top};
    if (wantSnap) {
        CollectNeighbours(root, &state);
    }

    std::lock_guard admission(g_registrationMutex);
    std::lock_guard lock(g_snapMutex);
    if (g_uninitializing || !g_snaps.emplace(root, std::move(state)).second) {
        return;
    }

    if (!TryInstallWindowSubclass(root, SnapSubclassProc, kSnapSubclassId, 0)) {
        ModLog(L"SetWindowSubclass failed for %p", root);
        g_snaps.erase(root);
    }
}

// On the window's own thread: at the end of the drag, when the window dies,
// or when the teardown asks for it.
void EndDragSnap(HWND hwnd) {
    std::lock_guard lock(g_snapMutex);
    const auto it = g_snaps.find(hwnd);
    if (it != g_snaps.end()) {
        RemoveWindowSubclass(hwnd, SnapSubclassProc, kSnapSubclassId);
        g_snaps.erase(it);
    }
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/hooks.cpp
////////////////////////////////////////////////////////////////////////////////
// Every message an app retrieves passes through here, as does every window it
// creates.
//
// Messages are intercepted with a WH_GETMESSAGE hook rather than by hooking
// GetMessage. Hooking GetMessage looks simpler, but GetMessage *blocks*: an
// idle thread parks inside the hook function, leaving a frame that belongs to
// this mod on its stack for as long as the app has nothing to do. Windhawk
// then cannot unload the mod without those threads eventually returning into
// freed memory, which crashed every process with a message loop (shell
// included) on every disable. A hook procedure only runs for the moment the
// message is handed over. A modifier drag uses a separate owner-thread
// dispatch and cancels its own modal loop before unloading.

#include <tlhelp32.h>

#include <cstddef>

struct NativeCaptionMove {
    HWND hwnd = nullptr;
    POINT grab{};
};

static thread_local NativeCaptionMove g_captionMove;
static bool AreModifierDragHooksReady(DWORD threadId);
static HHOOK InstallModifierDragHook(DWORD threadId);
static void RemoveModifierDragHook(DWORD threadId, HHOOK hook);

namespace {
constexpr UINT_PTR kModifierDragDispatchSubclass = 1;
constexpr PCWSTR kModifierDragReadyProperty = L"HyprlandWindows.ModifierDragReady_" WH_MOD_ID;

struct ModifierDrag {
    HWND hwnd;
    POINT grab;
    WPARAM kind;
    UINT_PTR cookie;
    ULONGLONG postedAt;
};

struct ActiveModifierDrag {
    ModifierDrag request;
    WPARAM command;
    LPARAM position;
    bool attempted = false;
    bool prepared = false;
    bool entered = false;
    bool stopPosted = false;
};

std::mutex g_modifierDragWindowsMutex;
std::unordered_set<HWND> g_modifierDragWindows;
thread_local ModifierDrag g_queuedModifierDrag{};
thread_local ActiveModifierDrag* g_activeModifierDrag;
thread_local ULONGLONG g_modifierDragReleaseTime[2]{};

bool ProbeModifierDragHook(DWORD owner) {
    const HHOOK hook = InstallModifierDragHook(owner);
    if (!hook) {
        return false;
    }
    RemoveModifierDragHook(owner, hook);
    return true;
}

LRESULT CALLBACK ModifierDragDispatchProc(HWND hwnd, UINT message, WPARAM wParam,
                                         LPARAM lParam, UINT_PTR id, DWORD_PTR data);

void ForgetModifierDragWindow(HWND hwnd) {
    std::lock_guard lock(g_modifierDragWindowsMutex);
    g_modifierDragWindows.erase(hwnd);
}

bool DiscardQueuedModifierDrag(bool keepTracked = false) {
    auto& request = g_queuedModifierDrag;
    if (!request.hwnd) {
        return true;
    }
    request.cookie = 0;
    const HWND hwnd = request.hwnd;
    if (IsWindow(hwnd) &&
        !RemoveWindowSubclass(hwnd, ModifierDragDispatchProc, kModifierDragDispatchSubclass)) {
        return false;
    }
    request = {};
    if (!keepTracked) {
        ForgetModifierDragWindow(hwnd);
    }
    return true;
}

void ExpireQueuedModifierDrag(bool right) {
    const auto& request = g_queuedModifierDrag;
    if (request.hwnd && (request.kind == kDragResize) == right) {
        DiscardQueuedModifierDrag();
    }
}

ULONGLONG ModifierDragMessageTime(DWORD timestamp) {
    // MSG::time is the low 32 bits of the system tick at enqueue time.
    const ULONGLONG now = GetTickCount64();
    const DWORD age = static_cast<DWORD>(now) - timestamp;
    return age <= now ? now - age : 0;
}

void ObserveModifierDragRelease(const MSG& msg, bool right) {
    const ULONGLONG releasedAt = ModifierDragMessageTime(msg.time);
    g_modifierDragReleaseTime[right] = std::max(g_modifierDragReleaseTime[right], releasedAt);
    if (g_queuedModifierDrag.postedAt <= releasedAt) {
        ExpireQueuedModifierDrag(right);
    }
}

bool IsMovingOrSizingWindow(HWND hwnd) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(GetCurrentThreadId(), &info) &&
           (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize == hwnd;
}

WPARAM ModifierDragStopReleaseMarker() {
    return reinterpret_cast<WPARAM>(&g_modifierDragWindows);
}

void StopActiveModifierDrag(HWND hwnd) {
    auto* drag = g_activeModifierDrag;
    if (drag && !drag->stopPosted && drag->request.hwnd == hwnd && IsMovingOrSizingWindow(hwnd)) {
        // The native loop consumes a left-button release. With no HWND the
        // packet cannot reach a window procedure if the loop has ended.
        drag->stopPosted = PostThreadMessageW(GetCurrentThreadId(), WM_LBUTTONUP,
                                              ModifierDragStopReleaseMarker(),
                                              static_cast<LPARAM>(drag->request.cookie));
    }
}

bool FilterModifierDragStopRelease(MSG* msg) {
    if (msg->hwnd || msg->message != WM_LBUTTONUP ||
        msg->wParam != ModifierDragStopReleaseMarker()) {
        return false;
    }
    auto* drag = g_activeModifierDrag;
    if (!drag || drag->request.cookie != static_cast<UINT_PTR>(msg->lParam) ||
        !IsMovingOrSizingWindow(drag->request.hwnd)) {
        msg->message = WM_NULL;
    } else {
        drag->stopPosted = false;
    }
    msg->wParam = 0;
    msg->lParam = 0;
    return true;
}

void AdmitModifierDrag(HWND hwnd) {
    auto* drag = g_activeModifierDrag;
    if (!drag || !drag->attempted || drag->entered || !IsMovingOrSizingWindow(hwnd)) {
        return;
    }
    if (drag->request.hwnd != hwnd) {
        // An app can call DefWindowProc for another HWND while it handles
        // our sent system command. CBT does not report that HWND.
        RestoreModifierDragPreparation();
        drag->attempted = false;
        drag->prepared = false;
        return;
    }
    drag->entered = true;
    if (g_uninitializing || !drag->prepared) {
        StopActiveModifierDrag(hwnd);
    } else {
        BeginModifierDrag(hwnd, drag->request.kind, drag->request.grab);
    }
}

LRESULT CALLBACK ModifierDragCbtProc(int code, WPARAM command, LPARAM position) {
    ModRef ref;
    const LRESULT next = CallNextHookEx(nullptr, code, command, position);
    auto* drag = g_activeModifierDrag;
    if (next || !drag || code != HCBT_SYSCOMMAND || drag->entered || drag->attempted ||
        (command & 0xFFF0) != (drag->command & 0xFFF0) ||
        static_cast<DWORD>(position) != static_cast<DWORD>(drag->position)) {
        return next;
    }
    drag->attempted = true;
    WPARAM currentCommand = 0;
    if (!g_uninitializing &&
        MakeModifierDragCommand(drag->request.hwnd, drag->request.kind,
                                drag->request.grab, &currentCommand)) {
        drag->prepared = PrepareModifierDragInput(drag->request.kind);
    }
    return next;
}

void ExecuteModifierDrag(const ModifierDrag& request) {
    const DWORD owner = GetCurrentThreadId();
    WPARAM command = 0;
    if (g_uninitializing || g_activeModifierDrag || IsInMoveSizeLoop() ||
        GetWindowThreadProcessId(request.hwnd, nullptr) != owner ||
        !MakeModifierDragCommand(request.hwnd, request.kind, request.grab, &command)) {
        return;
    }
    const HHOOK hook = InstallModifierDragHook(owner);
    if (!hook) {
        return;
    }
    ActiveModifierDrag active{request, command, MAKELPARAM(request.grab.x, request.grab.y)};
    g_activeModifierDrag = &active;
    g_captionMove = {};
    if (!g_uninitializing) {
        SendMessageW(request.hwnd, WM_SYSCOMMAND, command, active.position);
    }
    g_activeModifierDrag = nullptr;
    RemoveModifierDragHook(owner, hook);
    if (active.entered && !g_uninitializing) {
        ReleaseForcedLeftButton();
        RestoreHiddenAlt();
    } else {
        RestoreModifierDragPreparation();
    }
}

LRESULT CALLBACK ModifierDragDispatchProc(HWND hwnd, UINT message, WPARAM wParam,
                                         LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    ModRef ref;
    if (message == g_msgDrag && wParam == kDragDispatch) {
        const auto request = g_queuedModifierDrag;
        if (request.hwnd == hwnd && request.cookie && request.cookie == static_cast<UINT_PTR>(lParam) &&
            DiscardQueuedModifierDrag(true)) {
            ExecuteModifierDrag(request);
            ForgetModifierDragWindow(hwnd);
        }
        return 0;
    }
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ModifierDragDispatchProc, id);
        g_queuedModifierDrag = {};
        ForgetModifierDragWindow(hwnd);
    } else if (hwnd == g_queuedModifierDrag.hwnd &&
               (message == WM_CANCELMODE || (message == g_msgDrag && wParam == kDragStop &&
                                             IsModTeardownRequest(lParam)))) {
        DiscardQueuedModifierDrag();
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}
}  // namespace

bool QueueModifierDragDispatch(MSG* msg) {
    WPARAM command = 0;
    const DWORD owner = GetCurrentThreadId();
    const POINT point{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
    const bool right = msg->wParam == kDragResize;
    const ULONGLONG postedAt = ModifierDragMessageTime(msg->time);
    // A filtered pump can see the button-up before removing the old request.
    // On a time tie the queue timestamp cannot prove a request is newer.
    if (postedAt <= g_modifierDragReleaseTime[right] ||
        g_activeModifierDrag || IsInMoveSizeLoop() ||
        GetWindowThreadProcessId(msg->hwnd, nullptr) != owner ||
        !MakeModifierDragCommand(msg->hwnd, msg->wParam, point, &command) ||
        !ProbeModifierDragHook(owner) || !DiscardQueuedModifierDrag()) {
        return false;
    }
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing ||
        !TryInstallWindowSubclass(msg->hwnd, ModifierDragDispatchProc, kModifierDragDispatchSubclass, 0)) {
        return false;
    }
    static std::atomic<UINT_PTR> nextCookie{[] {
        LARGE_INTEGER counter{};
        QueryPerformanceCounter(&counter);
        return static_cast<UINT_PTR>(counter.QuadPart);
    }()};
    UINT_PTR cookie = ++nextCookie;
    if (!cookie) {
        cookie = ++nextCookie;
    }
    g_queuedModifierDrag = {msg->hwnd, point, msg->wParam, cookie, postedAt};
    {
        std::lock_guard lock(g_modifierDragWindowsMutex);
        g_modifierDragWindows.insert(msg->hwnd);
    }
    msg->wParam = kDragDispatch;
    msg->lParam = static_cast<LPARAM>(cookie);
    return true;
}

std::vector<HWND> SnapshotModifierDragWindows() {
    std::lock_guard lock(g_modifierDragWindowsMutex);
    return {g_modifierDragWindows.begin(), g_modifierDragWindows.end()};
}

static void TrackCaptionMove(HWND hwnd, WPARAM command, LPARAM position) {
    const WPARAM kind = command & 0xFFF0;
    if (kind != SC_MOVE && kind != SC_SIZE) {
        return;
    }

    if (g_activeModifierDrag && g_activeModifierDrag->request.hwnd == hwnd &&
        command == g_activeModifierDrag->command &&
        static_cast<DWORD>(position) == static_cast<DWORD>(g_activeModifierDrag->position)) {
        return;
    }

    // Native captions and apps with custom chrome both use this mouse
    // variant of SC_MOVE. It can be sent directly or passed through the queue.
    g_captionMove = {};
    if (command != (SC_MOVE | HTCAPTION) ||
        (!g_settings.titleBarDragEffects && !g_settings.topEdgeDragEffects) ||
        !hwnd || GetAncestor(hwnd, GA_ROOT) != hwnd || !IsWindowVisible(hwnd) ||
        IsExcludedClass(hwnd)) {
        return;
    }
    POINT grab{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
    if (!position && !GetCursorPos(&grab)) {
        return;
    }
    const auto source = IsFrameless(hwnd)
        ? GetFramelessCaptionSource(hwnd, MAKELPARAM(grab.x, grab.y)) : CaptionSource::Window;
    const bool enabled = (source == CaptionSource::Mod && g_settings.topEdgeDragEffects) ||
                         (source == CaptionSource::Window && g_settings.titleBarDragEffects);
    if (enabled) {
        g_captionMove = {hwnd, grab};
    }
}

static bool ForwardHostedEdgeButton(const MSG* msg, UINT nonClientMessage) {
    const HWND child = msg->hwnd;
    if (!child || GetCapture() || (!g_settings.topEdgeDrag && !g_settings.topEdgeResize)) {
        return false;
    }
    const HWND owner = GetAncestor(child, GA_ROOT);
    if (!owner || owner == child || GetWindowThreadProcessId(owner, nullptr) == GetCurrentThreadId() ||
        !GetPropW(owner, kManagedFrameProperty)) {
        return false;
    }

    POINT pt = msg->pt;
    if (!AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(child),
                                      GetWindowDpiAwarenessContext(owner)) &&
        (!LogicalToPhysicalPointForPerMonitorDPI(child, &pt) ||
         !PhysicalToLogicalPointForPerMonitorDPI(owner, &pt))) {
        return false;
    }
    const bool right = nonClientMessage == WM_NCRBUTTONDOWN || nonClientMessage == WM_NCRBUTTONUP;
    const LPARAM point = MAKELPARAM(pt.x, pt.y);
    const auto candidate = AdjustHitTest(owner, HTCLIENT, point, false);
    if ((candidate != HTCAPTION && (right || !IsTopResizeHit(candidate))) ||
        !FillsClientArea(child, owner)) {
        return false;
    }

    // The owner confirms it can take the hit. Leave the click with the
    // embedded window if the owner is busy, inaccessible or no longer managed.
    DWORD_PTR hit = HTNOWHERE;
    if (!SendMessageTimeoutW(owner, g_msgEdgeInput, 0, point,
                             SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, 50, &hit) ||
        (hit != HTCAPTION && (right || !IsTopResizeHit(hit))) ||
        GetAncestor(child, GA_ROOT) != owner) {
        return false;
    }
    return PostMessageW(owner, g_msgEdgeInput, nonClientMessage, point);
}

// Called for every message an application removes from its queue. Returns
// with the message replaced by WM_NULL if it was consumed by the mod.
void ProcessRetrievedMessage(MSG* msg) {
    TrackModifierDoubleClickInput(msg);
    const bool onCaptionPanel = IsCaptionPanelWindow(msg->hwnd);
    switch (msg->message) {
        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            ObserveModifierDragRelease(*msg, true);
            break;
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            ObserveModifierDragRelease(*msg, false);
            [[fallthrough]];
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            if (!onCaptionPanel) {
                CancelCaptionPanelPressFromOtherWindow();
            }
            break;
    }
    if (onCaptionPanel) {
        if (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONDBLCLK) {
            ResetModifierDoubleClick();
        }
        return;
    }
    if (g_queuedModifierDrag.hwnd &&
        !(GetAsyncKeyState(PhysicalButtonVk(g_queuedModifierDrag.kind == kDragResize)) & 0x8000)) {
        DiscardQueuedModifierDrag();
    }
    if (!g_activeModifierDrag) {
        ReleaseForcedLeftButton();
        RestoreHiddenAlt();
    }
    RestoreUncoveredAfterReplay();

    bool consumed = false;

    switch (msg->message) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            TrackAltInMove(msg);
            consumed = HandleHotkey(msg);
            break;

        case WM_KEYUP:
        case WM_SYSKEYUP:
            TrackAltInMove(msg);
            consumed = HandleHotkey(msg);
            break;

        case WM_HOTKEY:
            consumed = HandleDesktopHotkey(msg);
            break;

        case WM_SYSCOMMAND:
            TrackCaptionMove(msg->hwnd, msg->wParam, msg->lParam);
            break;

        case WM_TIMER:
            consumed = HandleScaleTimer(msg);
            break;

        case WM_MOUSEMOVE:
        case WM_NCMOUSEMOVE:
            if (g_settings.captionPanelEnabled && msg->hwnd) {
                OnCaptionPanelMouseMove(msg->hwnd, msg->pt);
            }
            break;

        // The shortcut gets first refusal on every button: it can be bound
        // to any of them, and one bound to left or right takes that button
        // away from the drag, which is the user's business to decide.
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            consumed = HandleShortcutButton(msg);
            if (consumed) {
                ResetModifierDoubleClick();
            } else {
                consumed = HandleModifierButtonDown(msg, false);
                if (!consumed && (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONDBLCLK)) {
                    consumed = ForwardHostedEdgeButton(msg, msg->message == WM_LBUTTONDOWN
                        ? WM_NCLBUTTONDOWN : WM_NCLBUTTONDBLCLK);
                }
            }
            break;

        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONDBLCLK:
            consumed =
                HandleShortcutButton(msg) || HandleModifierButtonDown(msg, true);
            if (!consumed && (msg->message == WM_RBUTTONDOWN || msg->message == WM_RBUTTONDBLCLK)) {
                consumed = ForwardHostedEdgeButton(msg, WM_NCRBUTTONDOWN);
            }
            break;

        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
        case WM_NCMBUTTONDOWN:
        case WM_NCMBUTTONDBLCLK:
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK:
        case WM_NCXBUTTONDOWN:
        case WM_NCXBUTTONDBLCLK:
            consumed = HandleShortcutButton(msg);
            break;

        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            g_captionMove = {};
            if (ReplayHeldPress(msg, false)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleLeftButtonUp();
            break;

        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            if (ReplayHeldPress(msg, true)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleButtonUp(true);
            if (!consumed && msg->message == WM_RBUTTONUP) {
                consumed = ForwardHostedEdgeButton(msg, WM_NCRBUTTONUP);
            }
            break;

        case WM_MBUTTONUP:
        case WM_NCMBUTTONUP:
        case WM_XBUTTONUP:
        case WM_NCXBUTTONUP:
            consumed = HandleShortcutButtonUp(msg);
            break;

        default:
            if (!msg->hwnd) {
                break;
            }
            if (msg->message == g_msgDrag) {
                consumed = !HandleDragRequest(msg);
            } else if (msg->message == g_msgFrameless) {
                if (msg->wParam == kActionCaptionHover) {
                    POINT point{};
                    if (g_settings.captionPanelEnabled && GetCursorPos(&point)) {
                        OnCaptionPanelMouseMove(msg->hwnd, point);
                    }
                } else if (msg->wParam == kActionRefreshBorder) {
                    ReapplyBorderColorAfterActivation(msg->hwnd);
                } else {
                    HandleFramelessRequest(msg->hwnd, msg->wParam);
                }
                consumed = true;
            }
            break;
    }

    if (consumed) {
        msg->message = WM_NULL;
        msg->wParam = 0;
        msg->lParam = 0;
    }
}

////////////////////////////////////////////////////////////////////////////////
// The message hook, one per message-pumping thread of this process

// Two hooks per pumping thread. The first is for the messages an application
// retrieves; the second is for the ones sent to its windows, which never go
// near a queue - a window says that it has gained or lost focus by being sent
// WM_NCACTIVATE, and that is the only word the mod gets about a window it has
// not otherwise touched - and a touchpad's two fingers are about to go to
// the app by DM_POINTERHITTEST, sent too (mouse.cpp). The sent move/size
// notification admits modifier drags and lets their effects follow the loop.
struct ThreadHooks {
    std::shared_ptr<void> owner;
    HHOOK getMessage = nullptr;
    HHOOK callWndProc = nullptr;
    HHOOK modifierDrag = nullptr;
    HWND teardownWindow = nullptr;
    HWND teardownProbeWindow = nullptr;
    bool teardownPosted = false;
    bool teardownSent = false;
    bool teardownProbeSearched = false;
    bool preparingTeardown = false;
    bool acknowledged = false;
};

std::mutex g_messageHooksMutex;
std::unordered_map<DWORD, ThreadHooks> g_messageHooks;
static bool g_teardownFallbackSearched;
static std::unordered_map<DWORD, HWND> g_teardownFallbackWindows;
static bool g_teardownProofAbandoned;
static constexpr PCWSTR kTeardownProofProperty = L"HyprlandWindows.TeardownProof_" WH_MOD_ID;
// A callback without a thread handle still owes a return proof. Keep its ID
// until we can track the current owner of that ID or prove the callback's
// thread exited.
static std::unordered_set<DWORD> g_pendingCallbackThreadRegistrations;

// Set once per thread, so the common case - a thread that has its hook
// already - costs nothing. With "*" as the include pattern this runs for every
// window every application ever creates.
thread_local bool g_messageHookAttempted;

static WPARAM CallbackTeardownMarker() {
    return reinterpret_cast<WPARAM>(&g_messageHooks);
}

static HANDLE CallbackTeardownProofMarker() {
    return reinterpret_cast<HANDLE>(&g_teardownProofAbandoned);
}

static bool IsCallbackTeardownProofWindow(HWND window, DWORD owner) {
    return GetWindowThreadProcessId(window, nullptr) == owner &&
           GetPropW(window, kTeardownProofProperty) == CallbackTeardownProofMarker();
}

static bool RestoreCallbackThreadInput() {
    if (!CanTeardownOnCurrentThread()) {
        return false;
    }
    CancelPendingScale();
    return DiscardQueuedModifierDrag() && RestoreDragInput();
}

static void PrepareCallbackThreadTeardown(bool sent) {
    const DWORD id = GetCurrentThreadId();
    bool needProof;
    {
        std::lock_guard lock(g_messageHooksMutex);
        const auto it = g_messageHooks.find(id);
        if (it == g_messageHooks.end()) {
            return;
        }
        auto& hooks = it->second;
        bool& requested = sent ? hooks.teardownSent : hooks.teardownPosted;
        if (!requested) {
            return;
        }
        requested = false;
        if (hooks.teardownWindow || hooks.preparingTeardown) {
            return;
        }
        hooks.preparingTeardown = true;
        needProof = !g_teardownProofAbandoned;
    }

    HWND window = nullptr;
    // The system owns this window procedure. A sent message can prove the
    // owner left our removed hooks even if the app has no windows.
    if (RestoreCallbackThreadInput() && needProof) {
        window = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, nullptr, nullptr, nullptr);
        if (window && !SetPropW(window, kTeardownProofProperty, CallbackTeardownProofMarker())) {
            DestroyWindow(window);
            window = nullptr;
        }
    }
    {
        std::lock_guard lock(g_messageHooksMutex);
        auto& hooks = g_messageHooks.at(id);
        hooks.preparingTeardown = false;
        if (!g_teardownProofAbandoned) {
            hooks.teardownWindow = window;
            return;
        }
    }
    if (window) {
        DestroyWindow(window);
    }
}

LRESULT CALLBACK GetMessageProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    // wParam carries the flags the caller passed to PeekMessage, which often
    // include the PM_QS_* filter bits, so it is a bitwise test. PM_NOREMOVE
    // means the app is only looking at the message; it stays in the queue and
    // we must not consume it.
    if (code == HC_ACTION && (wParam & PM_REMOVE) && lParam) {
        auto* msg = reinterpret_cast<MSG*>(lParam);
        if (FilterModifierDragStopRelease(msg)) {
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
        if (g_uninitializing) {
            if (!msg->hwnd && msg->message == WM_NULL &&
                msg->wParam == CallbackTeardownMarker()) {
                msg->wParam = 0;
                PrepareCallbackThreadTeardown(false);
            } else if (msg->message == WM_TIMER && HandleScaleTimer(msg)) {
                msg->message = WM_NULL;
            }
        } else {
            ProcessRetrievedMessage(msg);
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

LRESULT CALLBACK CallWndProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    if (code == HC_ACTION && lParam) {
        auto* sent = reinterpret_cast<CWPSTRUCT*>(lParam);
        if (sent->message == WM_NCDESTROY && GetPropW(sent->hwnd, kModifierDragReadyProperty)) {
            RemovePropW(sent->hwnd, kModifierDragReadyProperty);
        }
        if (g_uninitializing) {
            if (sent->message == WM_NULL && sent->wParam == CallbackTeardownMarker()) {
                PrepareCallbackThreadTeardown(true);
            } else if (sent->message == WM_ENTERSIZEMOVE) {
                AdmitModifierDrag(sent->hwnd);
            } else if (sent->message == g_msgDrag && sent->wParam == kDragStop &&
                       MatchesModTeardownToken(sent->lParam)) {
                StopActiveModifierDrag(sent->hwnd);
            }
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
        switch (sent->message) {
            case WM_WINDOWPOSCHANGED:
                if (sent->lParam &&
                    (reinterpret_cast<const WINDOWPOS*>(sent->lParam)->flags & SWP_SHOWWINDOW) &&
                    CanAutomaticallyHide(sent->hwnd)) {
                    RequestFrameless(sent->hwnd, kActionAutoHide);
                }
                break;
            case WM_SYSCOMMAND:
                TrackCaptionMove(sent->hwnd, sent->wParam, sent->lParam);
                break;
            case WM_ENTERSIZEMOVE:
                AdmitModifierDrag(sent->hwnd);
                if (g_captionMove.hwnd == sent->hwnd) {
                    BeginDragSnap(sent->hwnd, kDragMove, g_captionMove.grab, DragSource::Caption);
                }
                break;
            case WM_MOVING:
                if (g_captionMove.hwnd == sent->hwnd) {
                    g_captionMove = {};
                    BeginDragFade(sent->hwnd, kDragMove);
                }
                break;
            case WM_NCACTIVATE:
                OnWindowActivation(sent->hwnd, sent->wParam != FALSE);
                break;
            case WM_ACTIVATE:
                // Apps can replace the DWM color while handling activation,
                // after WM_NCACTIVATE. Reapply on the owning thread's queue.
                if (IsBorderColorTarget(sent->hwnd)) {
                    PostMessageW(sent->hwnd, g_msgFrameless, kActionRefreshBorder, 0);
                }
                break;
            case WM_DWMCOLORIZATIONCOLORCHANGED:
                // The accent color moved, so a border set to "accent" follows
                // it. At once, not faded: this is not a focus change.
                if (IsBorderColorTarget(sent->hwnd)) {
                    ApplyBorderColor(sent->hwnd,
                                     GetForegroundWindow() == sent->hwnd);
                }
                break;
            case WM_NCDESTROY:
                ForgetManuallyShownWindow(sent->hwnd);
                ForgetBorderColor(sent->hwnd);
                [[fallthrough]];
            case WM_EXITSIZEMOVE:
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_LBUTTONUP:
            case WM_NCLBUTTONUP:
                ExpireQueuedModifierDrag(false);
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_RBUTTONUP:
            case WM_NCRBUTTONUP:
                ExpireQueuedModifierDrag(true);
                break;
            case DM_POINTERHITTEST:
                // Two fingers on a touchpad, about to go to the app.
                KeepTouchpadFromApp(sent->hwnd, sent->wParam);
                break;
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

static HANDLE OpenCallbackThread(DWORD id) {
    constexpr DWORD access = SYNCHRONIZE | THREAD_QUERY_LIMITED_INFORMATION;
    if (id == GetCurrentThreadId()) {
        HANDLE process = GetCurrentProcess();
        HANDLE owner = nullptr;
        if (DuplicateHandle(process, GetCurrentThread(), process, &owner,
                            access, FALSE, 0)) {
            return owner;
        }
    }
    return OpenThread(access, FALSE, id);
}

// Holding the thread object prevents an old registration from being mistaken
// for a fresh thread that happens to get the same ID.
static ThreadHooks* RegisterCallbackThreadLocked(DWORD id, bool* exited = nullptr) {
    auto it = g_messageHooks.find(id);
    if (it != g_messageHooks.end()) {
        const DWORD wait = WaitForSingleObject(it->second.owner.get(), 0);
        if (wait != WAIT_OBJECT_0) {
            return wait == WAIT_TIMEOUT ? &it->second : nullptr;
        }
    }
    std::erase_if(g_messageHooks, [](const auto& entry) {
        return WaitForSingleObject(entry.second.owner.get(), 0) == WAIT_OBJECT_0;
    });
    HANDLE owner = OpenCallbackThread(id);
    if (!owner) {
        return nullptr;
    }
    const DWORD process = GetCurrentProcessId();
    const DWORD ownerProcess = GetProcessIdOfThread(owner);
    const DWORD wait = WaitForSingleObject(owner, 0);
    if (ownerProcess != process || wait != WAIT_TIMEOUT) {
        if (exited) {
            // A live TID is system-wide unique. A foreign or terminated
            // thread at this ID proves that the original owner cannot run.
            *exited = (ownerProcess && ownerProcess != process) || wait == WAIT_OBJECT_0;
        }
        CloseHandle(owner);
        return nullptr;
    }
    auto& hooks = g_messageHooks[id];
    hooks.owner = std::shared_ptr<void>(owner, CloseHandle);
    return &hooks;
}

bool RecordModCallbackThread() {
    std::lock_guard lock(g_messageHooksMutex);
    const DWORD id = GetCurrentThreadId();
    if (RegisterCallbackThreadLocked(id)) {
        g_pendingCallbackThreadRegistrations.erase(id);
        return true;
    }
    g_pendingCallbackThreadRegistrations.insert(id);
    return false;
}

static void ReconcilePendingCallbackThreadsLocked() {
    std::erase_if(g_pendingCallbackThreadRegistrations, [](DWORD id) {
        bool exited = false;
        // A live same-process successor goes through the same return barrier
        // as the original owner. The stable handle follows that thread object.
        return RegisterCallbackThreadLocked(id, &exited) || exited;
    });
    if (g_pendingCallbackThreadRegistrations.empty()) {
        return;
    }

    // OpenThread can fail while the thread is still alive. Only a complete
    // snapshot taken after these registrations can prove a PID/TID is gone.
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return;
    }
    const DWORD process = GetCurrentProcessId();
    const DWORD coordinator = GetCurrentThreadId();
    std::unordered_set<DWORD> present;
    bool foundCoordinator = false;
    THREADENTRY32 thread{sizeof(thread)};
    BOOL haveThread = Thread32First(snapshot, &thread);
    constexpr size_t ownerFieldEnd = offsetof(THREADENTRY32, th32OwnerProcessID) +
                                     sizeof(thread.th32OwnerProcessID);
    while (haveThread && thread.dwSize >= ownerFieldEnd) {
        if (thread.th32OwnerProcessID == process) {
            const DWORD id = thread.th32ThreadID;
            foundCoordinator |= id == coordinator;
            if (g_pendingCallbackThreadRegistrations.contains(id)) {
                present.insert(id);
            }
        }
        thread.dwSize = sizeof(thread);
        haveThread = Thread32Next(snapshot, &thread);
    }
    const bool complete = !haveThread && GetLastError() == ERROR_NO_MORE_FILES &&
                          foundCoordinator;
    CloseHandle(snapshot);
    if (complete) {
        std::erase_if(g_pendingCallbackThreadRegistrations, [&](DWORD id) {
            return !present.contains(id);
        });
    }
}

// Callers hold g_messageHooksMutex. Publish the owner before allowing Windows
// to enter either callback, including its first call before ModRef starts.
void InstallMessageHookLocked(DWORD threadId) {
    if (g_uninitializing) {
        return;
    }
    auto* registered = RegisterCallbackThreadLocked(threadId);
    if (!registered) {
        return;
    }
    g_pendingCallbackThreadRegistrations.erase(threadId);
    // A thread hook on a thread of this process wants no module handle.
    ThreadHooks& hooks = *registered;
    if (!hooks.getMessage) {
        hooks.getMessage =
            SetWindowsHookExW(WH_GETMESSAGE, GetMessageProc, nullptr, threadId);
        if (!hooks.getMessage) {
            ModLog(L"WH_GETMESSAGE hook failed for thread %u (%u)", threadId,
                   GetLastError());
        }
    }
    // Modifier move and resize need the sent entry notification even with
    // every optional effect off.
    if (!hooks.callWndProc) {
        hooks.callWndProc =
            SetWindowsHookExW(WH_CALLWNDPROC, CallWndProc, nullptr, threadId);
        if (!hooks.callWndProc) {
            ModLog(L"WH_CALLWNDPROC hook failed for thread %u (%u)", threadId,
                   GetLastError());
        }
    }
}

void InstallMessageHookForThread() {
    if (g_messageHookAttempted) {
        return;
    }
    g_messageHookAttempted = true;

    std::lock_guard lock(g_messageHooksMutex);
    InstallMessageHookLocked(GetCurrentThreadId());
}

static bool ModifierDragHooksReadyLocked(const decltype(g_messageHooks)::iterator& it) {
    return !g_uninitializing && it != g_messageHooks.end() &&
           it->second.getMessage && it->second.callWndProc &&
           WaitForSingleObject(it->second.owner.get(), 0) == WAIT_TIMEOUT;
}

static bool AreModifierDragHooksReady(DWORD threadId) {
    std::lock_guard lock(g_messageHooksMutex);
    return ModifierDragHooksReadyLocked(g_messageHooks.find(threadId));
}

bool CanRequestModifierDrag(HWND root) {
    DWORD pid = 0;
    const DWORD owner = GetWindowThreadProcessId(root, &pid);
    if (!owner || !CanInstallWindowSubclass(root) ||
        !AreModifierDragHooksReady(GetCurrentThreadId())) {
        return false;
    }
    // We can verify a temporary hook synchronously on the current thread.
    // Another owner checks the hook itself before it hands out a dispatch
    // token. The property is the cross-process readiness notification.
    if (owner == GetCurrentThreadId()) {
        return !g_activeModifierDrag && ProbeModifierDragHook(owner);
    }
    return pid == GetCurrentProcessId() ? AreModifierDragHooksReady(owner)
                                       : GetPropW(root, kModifierDragReadyProperty) != nullptr;
}

static void PublishModifierDragReadiness(HWND root, DWORD owner) {
    std::lock_guard admission(g_registrationMutex);
    if (AreModifierDragHooksReady(owner)) {
        SetPropW(root, kModifierDragReadyProperty, reinterpret_cast<HANDLE>(1));
    }
}

static BOOL CALLBACK ClearModifierDragReadinessForWindow(HWND hwnd, LPARAM pid) {
    DWORD ownerPid = 0;
    if (GetWindowThreadProcessId(hwnd, &ownerPid) && ownerPid == static_cast<DWORD>(pid)) {
        RemovePropW(hwnd, kModifierDragReadyProperty);
    }
    return TRUE;
}

void ClearModifierDragReadiness() {
    EnumWindows(ClearModifierDragReadinessForWindow, GetCurrentProcessId());
}

static HHOOK InstallModifierDragHook(DWORD threadId) {
    std::lock_guard lock(g_messageHooksMutex);
    const auto it = g_messageHooks.find(threadId);
    if (!ModifierDragHooksReadyLocked(it)) {
        return nullptr;
    }
    auto& hook = it->second.modifierDrag;
    if (!hook) {
        hook = SetWindowsHookExW(WH_CBT, ModifierDragCbtProc, nullptr, threadId);
        if (!hook) {
            ModLog(L"Modifier drag WH_CBT hook failed for thread %u (%u)", threadId, GetLastError());
        }
    }
    return hook;
}

// Covers the threads that already had windows when the mod was loaded; threads
// that come later are caught when they create their first window.
BOOL CALLBACK InstallHookEnumProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    DWORD threadId = GetWindowThreadProcessId(hwnd, &pid);
    if (pid != (DWORD)lParam || !threadId) {
        return TRUE;
    }

    {
        std::lock_guard<std::mutex> lock(g_messageHooksMutex);
        InstallMessageHookLocked(threadId);
    }
    PublishModifierDragReadiness(hwnd, threadId);
    return TRUE;
}

void InstallMessageHooks() {
    EnumWindows(InstallHookEnumProc, (LPARAM)GetCurrentProcessId());
    if (!g_settings.topEdgeDrag && !g_settings.topEdgeResize && !g_settings.captionPanelEnabled) {
        return;
    }

    // EnumWindows skips threads whose only windows are embedded in another
    // process. They must be hooked even if their child existed before mod load.
    const HANDLE threads = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (threads == INVALID_HANDLE_VALUE) {
        return;
    }
    const DWORD process = GetCurrentProcessId();
    THREADENTRY32 entry{sizeof(entry)};
    for (BOOL have = Thread32First(threads, &entry); have; have = Thread32Next(threads, &entry)) {
        if (entry.th32OwnerProcessID != process) {
            continue;
        }
        GUITHREADINFO gui{sizeof(gui)};
        if (GetGUIThreadInfo(entry.th32ThreadID, &gui)) {
            std::lock_guard lock(g_messageHooksMutex);
            InstallMessageHookLocked(entry.th32ThreadID);
        }
    }
    CloseHandle(threads);
}

static bool RemoveMessageHook(HHOOK& hook) {
    if (hook && !UnhookWindowsHookEx(hook) &&
        GetLastError() != ERROR_INVALID_HOOK_HANDLE) {
        return false;
    }
    hook = nullptr;
    return true;
}

static void RemoveModifierDragHook(DWORD threadId, HHOOK hook) {
    std::lock_guard lock(g_messageHooksMutex);
    const auto it = g_messageHooks.find(threadId);
    if (it != g_messageHooks.end() && it->second.modifierDrag == hook) {
        RemoveMessageHook(it->second.modifierDrag);
    }
}

static bool RemoveThreadMessageHooks(ThreadHooks& hooks) {
    const bool removedDrag = RemoveMessageHook(hooks.modifierDrag);
    const bool removedSent = RemoveMessageHook(hooks.callWndProc);
    const bool removedPosted = RemoveMessageHook(hooks.getMessage);
    return removedDrag && removedSent && removedPosted;
}

void RemoveMessageHooks() {
    std::lock_guard lock(g_messageHooksMutex);
    for (auto& [id, hooks] : g_messageHooks) {
        RemoveThreadMessageHooks(hooks);
    }
    if (g_uninitializing) {
        g_messageHooks.clear();
        g_teardownFallbackWindows.clear();
        g_teardownFallbackSearched = false;
        g_teardownProofAbandoned = false;
    }
}

void AbandonCallbackReturnProof() {
    std::vector<std::pair<HWND, DWORD>> probes;
    {
        std::lock_guard lock(g_messageHooksMutex);
        g_teardownProofAbandoned = true;
        g_teardownFallbackWindows.clear();
        for (auto& [id, hooks] : g_messageHooks) {
            if (hooks.teardownWindow) {
                probes.emplace_back(std::exchange(hooks.teardownWindow, nullptr), id);
            }
        }
    }
    // The pinned image still services pending cleanup on each owner. Close
    // only the system-owned proof windows, which have no coordinator now.
    for (const auto& [window, owner] : probes) {
        if (IsCallbackTeardownProofWindow(window, owner)) {
            SendNotifyMessageW(window, WM_CLOSE, 0, 0);
        }
    }
}

struct CallbackWindowSearch {
    DWORD owner;
    HWND window = nullptr;
};

static BOOL CALLBACK FindCallbackChildWindow(HWND hwnd, LPARAM param) {
    auto& search = *reinterpret_cast<CallbackWindowSearch*>(param);
    if (GetWindowThreadProcessId(hwnd, nullptr) != search.owner) {
        return TRUE;
    }
    search.window = hwnd;
    return FALSE;
}

struct CallbackFallbackSearch {
    DWORD process;
    DWORD start;
    DWORD budget;

    bool HasTime() const {
        return GetTickCount() - start < budget;
    }
};

static BOOL CALLBACK RememberCallbackWindow(HWND hwnd, LPARAM param) {
    const auto& search = *reinterpret_cast<const CallbackFallbackSearch*>(param);
    if (!search.HasTime()) {
        return FALSE;
    }
    DWORD process = 0;
    const DWORD owner = GetWindowThreadProcessId(hwnd, &process);
    if (process == search.process && g_messageHooks.contains(owner)) {
        g_teardownFallbackWindows.try_emplace(owner, hwnd);
    }
    return TRUE;
}

static BOOL CALLBACK RememberCallbackWindowTree(HWND hwnd, LPARAM param) {
    if (!RememberCallbackWindow(hwnd, param)) {
        return FALSE;
    }
    // The owning thread can have only a child hosted by a foreign process.
    EnumChildWindows(hwnd, RememberCallbackWindow, param);
    return reinterpret_cast<const CallbackFallbackSearch*>(param)->HasTime();
}

static HWND FindCallbackThreadWindow(DWORD id, DWORD start, DWORD budget) {
    GUITHREADINFO gui{sizeof(gui)};
    if (!GetGUIThreadInfo(id, &gui)) {
        return nullptr;
    }
    CallbackWindowSearch search{id};
    EnumThreadWindows(id, FindCallbackChildWindow, reinterpret_cast<LPARAM>(&search));
    if (search.window) {
        return search.window;
    }
    // EnumThreadWindows misses child and message-only windows. Build one
    // shared index for all recorded owners rather than rescan for each one.
    CallbackFallbackSearch fallback{GetCurrentProcessId(), start, budget};
    if (!g_teardownFallbackSearched && fallback.HasTime()) {
        g_teardownFallbackSearched = true;
        const auto param = reinterpret_cast<LPARAM>(&fallback);
        for (HWND candidate = nullptr;
             fallback.HasTime() &&
             (candidate = FindWindowExW(HWND_MESSAGE, candidate, nullptr, nullptr));) {
            if (!RememberCallbackWindowTree(candidate, param)) {
                break;
            }
        }
        if (fallback.HasTime()) {
            EnumWindows(RememberCallbackWindowTree, param);
        }
    }
    const auto found = g_teardownFallbackWindows.find(id);
    return found == g_teardownFallbackWindows.end() ? nullptr : found->second;
}

bool AcknowledgeCallbackReturns(DWORD start, DWORD budget, bool readyToAcknowledge) {
    const DWORD coordinator = GetCurrentThreadId();
    const bool coordinatorRestoredInput = RestoreCallbackThreadInput();
    std::vector<std::pair<DWORD, std::shared_ptr<void>>> owners;
    {
        std::lock_guard lock(g_messageHooksMutex);
        ReconcilePendingCallbackThreadsLocked();
        for (const auto& [id, hooks] : g_messageHooks) {
            if (!hooks.acknowledged) {
                owners.emplace_back(id, hooks.owner);
            }
        }
    }

    bool complete = readyToAcknowledge && coordinatorRestoredInput;
    for (const auto& [id, owner] : owners) {
        if (WaitForSingleObject(owner.get(), 0) == WAIT_OBJECT_0) {
            continue;
        }

        HWND window = nullptr;
        HWND sentProbe = nullptr;
        {
            std::lock_guard lock(g_messageHooksMutex);
            const auto it = g_messageHooks.find(id);
            if (it == g_messageHooks.end() || it->second.owner != owner) {
                // This thread exited and a callback recorded its successor.
                continue;
            }
            auto& hooks = it->second;
            if (id == coordinator) {
                hooks.acknowledged = coordinatorRestoredInput &&
                                     RemoveThreadMessageHooks(hooks) &&
                                     readyToAcknowledge;
                complete &= hooks.acknowledged;
                continue;
            }

            if (!hooks.teardownWindow && !hooks.preparingTeardown) {
                // ModRef also covers callbacks without a regular message
                // hook. Give those owners the same queue rendezvous.
                if (!hooks.getMessage) {
                    hooks.getMessage = SetWindowsHookExW(WH_GETMESSAGE, GetMessageProc,
                                                         nullptr, id);
                }
                const bool alreadyPosted = hooks.teardownPosted;
                if (hooks.getMessage && !hooks.teardownPosted) {
                    hooks.teardownPosted = PostThreadMessageW(id, WM_NULL,
                                                              CallbackTeardownMarker(), 0);
                }
                if ((alreadyPosted || !hooks.teardownPosted) && !hooks.teardownSent &&
                    GetTickCount() - start < budget) {
                    // A filtered queue may skip thread messages, but a
                    // sent probe can reach the owner through any of its HWNDs.
                    if (!hooks.teardownProbeSearched) {
                        hooks.teardownProbeSearched = true;
                        hooks.teardownProbeWindow = FindCallbackThreadWindow(id, start, budget);
                    }
                    sentProbe = hooks.teardownProbeWindow;
                    if (sentProbe && GetWindowThreadProcessId(sentProbe, nullptr) != id) {
                        hooks.teardownProbeWindow = sentProbe = nullptr;
                    }
                    if (sentProbe && !hooks.callWndProc) {
                        hooks.callWndProc = SetWindowsHookExW(WH_CALLWNDPROC, CallWndProc,
                                                              nullptr, id);
                    }
                    hooks.teardownSent = sentProbe && hooks.callWndProc;
                    if (!hooks.teardownSent) {
                        sentProbe = nullptr;
                    }
                }
            } else if (hooks.teardownWindow && RemoveThreadMessageHooks(hooks)) {
                window = hooks.teardownWindow;
            }
        }

        if (sentProbe && !SendNotifyMessageW(sentProbe, WM_NULL, CallbackTeardownMarker(), 0)) {
            std::lock_guard lock(g_messageHooksMutex);
            auto it = g_messageHooks.find(id);
            if (it != g_messageHooks.end() && it->second.owner == owner) {
                it->second.teardownSent = false;
            }
        }

        const DWORD elapsed = GetTickCount() - start;
        // No callback can still be in its epilogue when the owner handles a
        // sent message after unhooking and the last ModRef decrement.
        if (!readyToAcknowledge || !window || g_modRefCount != 0 || elapsed >= budget ||
            !IsCallbackTeardownProofWindow(window, id) ||
            !SendMessageTimeoutW(window, WM_NULL, 0, 0,
                                 SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT,
                                 std::min<DWORD>(50, budget - elapsed), nullptr)) {
            complete = false;
            continue;
        }

        SendNotifyMessageW(window, WM_CLOSE, 0, 0);
        std::lock_guard lock(g_messageHooksMutex);
        auto it = g_messageHooks.find(id);
        if (it != g_messageHooks.end() && it->second.owner == owner) {
            it->second.acknowledged = true;
            it->second.teardownWindow = nullptr;
        }
    }

    std::lock_guard lock(g_messageHooksMutex);
    return complete && g_pendingCallbackThreadRegistrations.empty() && g_modRefCount == 0 &&
           std::all_of(g_messageHooks.begin(), g_messageHooks.end(), [](const auto& entry) {
               const auto& hooks = entry.second;
               return hooks.acknowledged ||
                      WaitForSingleObject(hooks.owner.get(), 0) == WAIT_OBJECT_0;
           });
}

////////////////////////////////////////////////////////////////////////////////
// Window creation hooks ("hide by default")

void OnWindowCreated(HWND hwnd, DWORD dwStyle) {
    if (!hwnd) {
        return;
    }
    // A thread that creates a window is a thread that will pump messages, so
    // this is where threads born after the mod loaded get their hook.
    InstallMessageHookForThread();
    if (dwStyle & WS_CHILD) {
        TrackFramelessEdgeChild(hwnd);
        return;
    }
    PublishModifierDragReadiness(hwnd, GetCurrentThreadId());
    StartKeyboardServerForWindow();

    if (CanAutomaticallyHide(hwnd) && IsWindowVisible(hwnd)) {
        // Post instead of hiding right here. We are still inside the app's
        // CreateWindowEx call: the window exists but the code that owns it has
        // not run yet, and changing the frame at that point delivers a resize
        // into a half-initialized window. Some apps don't survive that - they
        // fail to start at all. Posting means the work happens once the window
        // is pumping messages, which is exactly when the hotkey path (which
        // has always worked) does it. The cost is that the title bar can be
        // visible for a frame or two first. Initially hidden windows are
        // handled when they are shown.
        RequestFrameless(hwnd, kActionAutoHide);
    }
}

CreateWindowExW_t CreateWindowExW_Original;
HWND WINAPI CreateWindowExW_Hook(DWORD dwExStyle,
                                 LPCWSTR lpClassName,
                                 LPCWSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam) {
    ModRef ref;
    HWND hwnd = CreateWindowExW_Original(dwExStyle, lpClassName, lpWindowName,
                                         dwStyle, X, Y, nWidth, nHeight,
                                         hWndParent, hMenu, hInstance, lpParam);
    if (!g_uninitializing) {
        OnWindowCreated(hwnd, dwStyle);
    }
    return hwnd;
}

CreateWindowExA_t CreateWindowExA_Original;
HWND WINAPI CreateWindowExA_Hook(DWORD dwExStyle,
                                 LPCSTR lpClassName,
                                 LPCSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam) {
    ModRef ref;
    HWND hwnd = CreateWindowExA_Original(dwExStyle, lpClassName, lpWindowName,
                                         dwStyle, X, Y, nWidth, nHeight,
                                         hWndParent, hMenu, hInstance, lpParam);
    if (!g_uninitializing) {
        OnWindowCreated(hwnd, dwStyle);
    }
    return hwnd;
}

////////////////////////////////////////////////////////////////////////////////
// Mod/Source/mod.cpp
////////////////////////////////////////////////////////////////////////////////
// Mod lifecycle: what Windhawk calls to load, reconfigure and unload us.

std::atomic<bool> g_uninitializing;
std::mutex g_registrationMutex;
std::mutex g_modLogMutex;
std::atomic<int> g_modRefCount;
static thread_local unsigned g_runningModCallbacks;
static thread_local bool g_callbackThreadRecorded;
static std::atomic<bool> g_deferredTeardown;
static bool g_modPinnedForTeardown;

ModRef::ModRef() {
    ++g_modRefCount;
    if (!g_callbackThreadRecorded) {
        g_callbackThreadRecorded = RecordModCallbackThread();
    }
    duringShutdown = g_uninitializing;
    if (!duringShutdown) {
        ++g_runningModCallbacks;
    }
}

ModRef::~ModRef() {
    if (!duringShutdown) {
        --g_runningModCallbacks;
    }
    --g_modRefCount;
}

// Every worker is started here and tracked by its thread handle. Dropping
// its reference is the last thing a worker does before returning, so only
// a signaled handle proves that it's left the image.
std::mutex g_threadsMutex;
std::vector<HANDLE> g_threads;

bool StartModThread(LPTHREAD_START_ROUTINE proc, void* param, DWORD* threadId) {
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing) {
        return false;
    }
    g_modRefCount++;  // the thread's own, dropped as it ends
    HANDLE thread = CreateThread(nullptr, 0, proc, param, 0, threadId);
    if (!thread) {
        ModLog(L"CreateThread failed (%u)", GetLastError());
        g_modRefCount--;
        return false;
    }
    std::lock_guard<std::mutex> lock(g_threadsMutex);
    // The ones that are done go, or a long session piles up a handle a drag.
    g_threads.erase(std::remove_if(g_threads.begin(), g_threads.end(),
                                   [](HANDLE h) {
                                       if (WaitForSingleObject(h, 0) !=
                                           WAIT_OBJECT_0) {
                                           return false;
                                       }
                                       CloseHandle(h);
                                       return true;
                                   }),
                    g_threads.end());
    g_threads.push_back(thread);
    return true;
}

static bool ModThreadsStopped() {
    std::lock_guard lock(g_threadsMutex);
    return std::all_of(g_threads.begin(), g_threads.end(), [](HANDLE thread) {
        return WaitForSingleObject(thread, 0) == WAIT_OBJECT_0;
    });
}

void JoinModThreads() {
    std::vector<HANDLE> threads;
    {
        std::lock_guard<std::mutex> lock(g_threadsMutex);
        threads.swap(g_threads);
    }
    for (HANDLE thread : threads) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

HANDLE CreateModReadyEvent(HANDLE* workerReady) {
    HANDLE callerReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!callerReady) {
        return nullptr;
    }
    HANDLE process = GetCurrentProcess();
    if (!DuplicateHandle(process, callerReady, process, workerReady,
                         EVENT_MODIFY_STATE, FALSE, 0)) {
        CloseHandle(callerReady);
        return nullptr;
    }
    return callerReady;
}

struct WindowTeardown {
    HWND hwnd;
    UINT message;
    WPARAM action;
};

static std::vector<WindowTeardown> PendingWindowTeardowns() {
    std::vector<WindowTeardown> pending;
    const auto append = [&](const std::vector<HWND>& windows, UINT message,
                            WPARAM action) {
        for (HWND hwnd : windows) {
            DWORD pid = 0;
            if (GetWindowThreadProcessId(hwnd, &pid) &&
                pid == GetCurrentProcessId()) {
                pending.push_back({hwnd, message, action});
            }
        }
    };
    append(SnapshotModifierDragWindows(), g_msgDrag, kDragStop);
    append(SnapshotFadedWindows(), g_msgDrag, kDragUnfade);
    append(SnapshotSnappedWindows(), g_msgDrag, kDragUnsnap);
    append(SnapshotTouchpadWindows(), g_msgDrag, kDragUntouch);
    append(SnapshotFramelessWindows(), g_msgFrameless, kActionShow);
    return pending;
}

static LPARAM TeardownToken() {
    // Both message IDs are shared across mod versions and processes. A late
    // cleanup belongs only to the copy that requested it.
    return reinterpret_cast<LPARAM>(&g_uninitializing);
}

bool IsModTeardownRequest(LPARAM token) {
    // A sent message can arrive inside a modal loop or a reentrant window
    // procedure while an earlier callback on this thread is still mutating
    // the same window. Retry after that callback has returned.
    return MatchesModTeardownToken(token) && CanTeardownOnCurrentThread();
}

bool MatchesModTeardownToken(LPARAM token) {
    return token == TeardownToken() && g_uninitializing;
}

bool CanTeardownOnCurrentThread() {
    return g_runningModCallbacks == 0;
}

static void SendWindowTeardown(const WindowTeardown& request, DWORD timeout) {
    DWORD pid = 0;
    if (!GetWindowThreadProcessId(request.hwnd, &pid) ||
        pid != GetCurrentProcessId()) {
        return;
    }
    SendMessageTimeoutW(request.hwnd, request.message, request.action,
                        TeardownToken(),
                        SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT,
                        timeout, nullptr);
}

static bool FinishWindowTeardown(DWORD budget) {
    const DWORD start = GetTickCount();
    const auto remaining = [=] {
        if (budget == INFINITE) {
            return budget;
        }
        const DWORD elapsed = GetTickCount() - start;
        return elapsed < budget ? budget - elapsed : 0;
    };

    for (DWORD time = remaining(); time; time = remaining()) {
        const auto pending = PendingWindowTeardowns();
        if (pending.empty()) {
            if (HasUncoveredWindows()) {
                RestoreAllUncovered();
            }
            const bool ready = ModThreadsStopped() && UnregisterCaptionPanelClass();
            if (AcknowledgeCallbackReturns(GetTickCount(), std::min<DWORD>(50, remaining()), ready)) {
                RemoveMessageHooks();
                JoinModThreads();
                return true;
            }
        } else {
            AcknowledgeCallbackReturns(GetTickCount(), std::min<DWORD>(50, remaining()), false);
            for (const WindowTeardown& request : pending) {
                const DWORD left = remaining();
                if (!left) {
                    break;
                }
                SendWindowTeardown(request, std::min<DWORD>(50, left));
            }
        }
        Sleep(std::min<DWORD>(100, remaining()));
    }
    return false;
}

static DWORD WINAPI DeferredWindowTeardownThread(void*) {
    constexpr DWORD waitBudget = 1500;
    if (FinishWindowTeardown(waitBudget)) {
        g_deferredTeardown = false;
    } else {
        // The image is pinned. Keep pending owner-thread cleanup valid, but
        // leave no coordinator polling when an owner cannot answer.
        AbandonCallbackReturnProof();
    }
    return 0;
}

BOOL Wh_ModInit() {
    Wh_Log(L"Init");

    if (g_deferredTeardown) {
        Wh_Log(L"The previous instance still has pending window cleanup");
        return FALSE;
    }
    if (g_modPinnedForTeardown) {
        Wh_Log(L"Restart this process before loading the same mod build again");
        return FALSE;
    }
    g_uninitializing = false;

    g_msgFrameless = RegisterWindowMessageW(L"HyprlandWindows_" WH_MOD_ID);
    g_msgDrag = RegisterWindowMessageW(L"HyprlandWindowsDrag_" WH_MOD_ID);
    g_msgEdgeInput = RegisterWindowMessageW(L"HyprlandWindows_EdgeInput_" WH_MOD_ID);
    if (!g_msgFrameless || !g_msgDrag || !g_msgEdgeInput) {
        Wh_Log(L"RegisterWindowMessage failed");
        return FALSE;
    }

    // Both messages cross process boundaries: a UWP window, for one, is framed
    // by a window of ApplicationFrameHost.exe, which runs at a higher
    // integrity level than the app itself. Without this the UIPI message
    // filter drops the request and nothing happens at all.
    ChangeWindowMessageFilter(g_msgFrameless, MSGFLT_ADD);
    ChangeWindowMessageFilter(g_msgDrag, MSGFLT_ADD);

    LoadSettings();

    // Only short, non-blocking functions are hooked. Message interception is a
    // WH_GETMESSAGE hook instead, installed per thread below.
    WindhawkUtils::SetFunctionHook(CreateWindowExW, CreateWindowExW_Hook,
                                   &CreateWindowExW_Original);
    WindhawkUtils::SetFunctionHook(CreateWindowExA, CreateWindowExA_Hook,
                                   &CreateWindowExA_Original);

    return TRUE;
}

void Wh_ModAfterInit() {
    InstallMessageHooks();
    // In the shell, the thread that keeps the Start menu shut after a Win +
    // mouse gesture and sees the key bindings first - up from the start, so it
    // is there to be found.
    StartKeyboardServer();
    // And the one that takes Win+Tab through the desktops.
    if (IsShellProcess()) {
        StartDesktopThread();
    }
    RefreshBorderColors();
    if (g_settings.hideByDefault) {
        AutoHideExistingWindows();
    }
}

void Wh_ModBeforeUninit() {
    Wh_Log(L"BeforeUninit: restoring title bars");

    // Before anything else, so that nothing installs a hook or subclasses a
    // window behind the teardown's back.
    {
        std::lock_guard admission(g_registrationMutex);
        std::lock_guard logging(g_modLogMutex);
        g_uninitializing = true;
    }
    ClearModifierDragReadiness();

    // The message hooks now only service owner-thread cleanup. They are
    // detached before the final acknowledgment in Wh_ModUninit.
    ShutdownKeyboardServer();
    ShutdownDesktopThread();

    // And stop the border fades before the windows get their defaults back:
    // a color written after that would stay on the window for good.
    FinishBorderFades();
    RestoreAllBorderColors();

    // Let responsive owners restore their windows now. The deadline covers
    // the sweep as a whole, even if a process owns many blocked windows.
    constexpr DWORD waitBudget = 200;
    const DWORD start = GetTickCount();
    for (const WindowTeardown& request : PendingWindowTeardowns()) {
        const DWORD elapsed = GetTickCount() - start;
        const bool sameThread = GetWindowThreadProcessId(request.hwnd, nullptr) ==
                                GetCurrentThreadId();
        if (sameThread || elapsed < waitBudget) {
            const DWORD timeout = sameThread ? 0 : std::min<DWORD>(50, waitBudget - elapsed);
            SendWindowTeardown(request, timeout);
        }
    }
    for (const WindowTeardown& request : PendingWindowTeardowns()) {
        DWORD pid = 0;
        const DWORD owner = GetWindowThreadProcessId(request.hwnd, &pid);
        Wh_Log(L"Window %p (thread %u) still needs owner-thread cleanup",
               request.hwnd, owner);
        // A responsive owner may be inside one of our modal loops. Let every
        // owner see the shutdown token even if the bounded sweep ran out of
        // time before it could send to this window.
        if (owner && owner != GetCurrentThreadId() && pid == GetCurrentProcessId()) {
            SendNotifyMessageW(request.hwnd, request.message, request.action,
                               TeardownToken());
        }
    }
}

void Wh_ModUninit() {
    Wh_Log(L"Uninit");

    ChangeWindowMessageFilter(g_msgFrameless, MSGFLT_REMOVE);
    ChangeWindowMessageFilter(g_msgDrag, MSGFLT_REMOVE);

    // Let workers that were already asked to stop return normally. A GUI
    // callback can be inside an application's procedure and never return,
    // so the engine gets a bounded wait even if all subclasses are detached.
    constexpr DWORD waitBudget = 200;
    const DWORD start = GetTickCount();
    do {
        const bool ready = ModThreadsStopped() && PendingWindowTeardowns().empty() &&
                           !HasUncoveredWindows() && UnregisterCaptionPanelClass();
        if (AcknowledgeCallbackReturns(start, waitBudget, ready)) {
            RemoveMessageHooks();
            JoinModThreads();
            return;
        }
        Sleep(10);
    } while (GetTickCount() - start < waitBudget);

    // Windhawk can now release its image reference and engine context. A
    // callback on an unresponsive GUI thread may still have to return through
    // this image after dropping its last reference count in a destructor.
    // Only the exceptional path pins the DLL, until the process exits.
    const auto address = reinterpret_cast<LPCWSTR>(&DeferredWindowTeardownThread);
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            address, &module)) {
        Wh_Log(L"Cannot locate the mod image (%u)", GetLastError());
        FinishWindowTeardown(INFINITE);
        return;
    }
    if (module != GetModuleHandleW(nullptr)) {
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                    GET_MODULE_HANDLE_EX_FLAG_PIN,
                                address, &module)) {
            Wh_Log(L"Cannot retain the mod image (%u)", GetLastError());
            FinishWindowTeardown(INFINITE);
            return;
        }
        g_modPinnedForTeardown = true;
        Wh_Log(L"The mod image stays mapped until the process exits");
    }
    g_deferredTeardown = true;
    HANDLE thread = CreateThread(nullptr, 0, DeferredWindowTeardownThread,
                                 nullptr, 0, nullptr);
    if (thread) {
        CloseHandle(thread);
        return;
    }

    // The requests already queued may still be handled. Without a worker to
    // confirm completion, keep the reference and reject reloading this copy.
    Wh_Log(L"Cannot start deferred window cleanup (%u); retaining the image",
           GetLastError());
}

void Wh_ModSettingsChanged() {
    Wh_Log(L"SettingsChanged");

    bool wasHidingByDefault = g_settings.hideByDefault;
    const MenuBarMode previousMenuBarMode = g_settings.menuBarMode;
    LoadSettings();

    for (HWND hwnd : SnapshotFramelessWindows()) {
        ApplyCorners(hwnd);
        if (previousMenuBarMode != g_settings.menuBarMode) {
            RequestFrameless(hwnd, kActionRefreshLayout);
        }
    }
    // Which windows the border colors apply to is a setting of its own, so
    // this goes over all of them rather than over the frameless ones.
    InstallMessageHooks();
    RefreshBorderColors();
    DesktopSettingsChanged();

    if (g_settings.hideByDefault) {
        AutoHideExistingWindows();
    } else if (wasHidingByDefault) {
        RestoreAutoHiddenWindows();
    }
}
