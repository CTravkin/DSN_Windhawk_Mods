#include "../Mod/windows-border-switch.wh.cpp"

static_assert(!ExcludesWindow(WindowException::None, true));
static_assert(ExcludesWindow(WindowException::Active, true));
static_assert(!ExcludesWindow(WindowException::Active, false));
static_assert(ExcludesWindow(WindowException::Inactive, false));
static_assert(!ExcludesWindow(WindowException::Inactive, true));
static_assert(ExcludesWindow(WindowException::Both, true));
static_assert(ExcludesWindow(WindowException::Both, false));

static_assert(WindowSettingsUpdate({}, {WindowEffect::HideBorder}) == WindowUpdate::Start);
static_assert(WindowSettingsUpdate({WindowEffect::HideBorder}, {WindowEffect::HideBorder, true}) ==
              WindowUpdate::Refresh);
static_assert(WindowSettingsUpdate({WindowEffect::HideBorder}, {}) == WindowUpdate::Stop);
static_assert(WindowSettingsUpdate({WindowEffect::HideBorder}, {WindowEffect::HideBorder}) ==
              WindowUpdate::None);
static_assert(WindowSettingsUpdate({}, {}) == WindowUpdate::None);

static_assert(WindowEffectFor({}, true, false) == WindowEffect::Default);
static_assert(WindowEffectFor({WindowEffect::HideBorder}, true, false) ==
              WindowEffect::HideBorder);
static_assert(WindowEffectFor({WindowEffect::HideBorder}, false, false) ==
              WindowEffect::Default);
static_assert(WindowEffectFor({WindowEffect::Default, true}, false, false) ==
              WindowEffect::HideBorder);
static_assert(WindowEffectFor({WindowEffect::Default, true}, true, false) ==
              WindowEffect::Default);
static_assert(WindowEffectFor({WindowEffect::RemoveCaptionAccent}, true, false) ==
              WindowEffect::RemoveCaptionAccent);
static_assert(WindowEffectFor({WindowEffect::RemoveCaptionAccent}, false, false) ==
              WindowEffect::Default);
static_assert(WindowEffectFor({WindowEffect::HideBorder, true}, true, true) ==
              WindowEffect::Default);
static_assert(WindowEffectFor({WindowEffect::RemoveCaptionAccent, false, true}, true, true) ==
              WindowEffect::HideBorder);

constexpr WindowSettings kHideInactiveWithCaption{WindowEffect::RemoveCaptionAccent, true, true};

constexpr bool FrameMatches(WindowFrame frame, bool hideBorder, CaptionEffect caption) {
    return frame.hideBorder == hideBorder && frame.caption == caption;
}

static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, true, false, true, true),
                           false, CaptionEffect::Transparent));
static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, false, false, true, true),
                           true, CaptionEffect::Transparent));
static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, false, false, false, true),
                           true, CaptionEffect::Default));
static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, true, false, false, true),
                           false, CaptionEffect::Neutral));
static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, true, true, false, true),
                           true, CaptionEffect::Default));
static_assert(FrameMatches(WindowFrameFor(kHideInactiveWithCaption, true, false, true, false),
                           false, CaptionEffect::Default));

static_assert(ShellBorderFor(ShellHost::Start, L"Windows.UI.Xaml.Controls.Border", L"AcrylicBorder") ==
              ShellBorder::Start);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Shapes.Rectangle", L"BackgroundStroke") ==
              ShellBorder::Taskbar);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Controls.Border", L"AcrylicBorder") ==
              ShellBorder::None);
static_assert(ShellBorderFor(ShellHost::Start, L"Windows.UI.Xaml.Shapes.Rectangle", L"BackgroundStroke") ==
              ShellBorder::None);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Controls.Border", L"BackgroundStroke") ==
              ShellBorder::None);
static_assert(IsStartPane(L"MainMenu"));
static_assert(IsStartPane(L"CompanionRoot"));
static_assert(!IsStartPane(L"SearchRoot"));
static_assert(IsStartBorderParent(L"CompanionRoot", L"Windows.UI.Xaml.Controls.Grid"));
static_assert(IsStartBorderParent(L"", L"Windows.UI.Xaml.Controls.Grid"));
static_assert(!IsStartBorderParent(L"SearchRoot", L"Windows.UI.Xaml.Controls.Grid"));
static_assert(IsKeyboardLayoutBorder(
    L"Windows.UI.Xaml.Controls.Grid", L"Windows.UI.Xaml.Controls.ContentPresenter",
    L"Windows.UI.Xaml.Controls.ContentControl",
    L"WindowsInternal.ComposableShell.Experiences.TextInput.Common.InputSwitcher"));
static_assert(!IsKeyboardLayoutBorder(
    L"Windows.UI.Xaml.Controls.Grid", L"Windows.UI.Xaml.Controls.ContentPresenter",
    L"Windows.UI.Xaml.Controls.ContentControl", L"ControlCenter.ControlCenterView"));
static_assert(ShellBorderFor(ShellHost::Search, L"Windows.UI.Xaml.Controls.Border",
                            L"AppBorder") == ShellBorder::Search);
static_assert(ShellBorderFor(ShellHost::Search, L"Windows.UI.Xaml.Controls.Border",
                            L"AccentAppBorder") == ShellBorder::Search);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Grid",
                            L"CalendarCenterGrid") == ShellBorder::Notifications);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Grid",
                            L"NotificationCenterGrid") == ShellBorder::Notifications);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Grid",
                            L"ControlCenterRegion") == ShellBorder::QuickSettings);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Grid",
                            L"MediaTransportControlsRegion") == ShellBorder::QuickSettings);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Border",
                            L"ToastBackgroundBorder") == ShellBorder::Notifications);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Border",
                            L"ToastBackgroundBorder2") == ShellBorder::Notifications);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Border",
                            L"ItemOpaquePlating") == ShellBorder::None);
static_assert(ShellBorderFor(ShellHost::Search, L"Windows.UI.Xaml.Controls.Grid",
                            L"CalendarCenterGrid") == ShellBorder::None);
static_assert(ShellBorderFor(ShellHost::Widgets, L"Microsoft.UI.Xaml.Controls.Border",
                            L"NavigationViewBorder") == ShellBorder::Widgets);
static_assert(ShellBorderFor(ShellHost::Widgets, L"Microsoft.UI.Xaml.Controls.Border",
                            L"WidgetFrameBorder") == ShellBorder::None);
static_assert(ShellBorderFor(ShellHost::Widgets, L"Microsoft.UI.Xaml.Controls.Grid",
                            L"WidgetBoardHost") == ShellBorder::Widgets);
static_assert(ShellBorderFor(ShellHost::Widgets, L"Microsoft.UI.Xaml.Controls.Grid",
                            L"WidgetBoardContent") == ShellBorder::Widgets);
static_assert(ShellBorderFor(ShellHost::Widgets, L"WidgetBoard.WidgetHostContentControl",
                            L"WidgetBoardContent") == ShellBorder::Widgets);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Controls.Border",
                            L"VirtualDesktopBarBackground") == ShellBorder::TaskView);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Controls.Border",
                            L"VirtualDesktopSwitcherBackground") == ShellBorder::TaskView);
static_assert(ShellBorderFor(ShellHost::Explorer, L"Windows.UI.Xaml.Controls.Border",
                            L"BorderHighlight") == ShellBorder::None);

static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Border",
                            L"CalendarHeaderMinimizedOverlay") == ShellBorder::Notifications);
static_assert(ShellBorderFor(ShellHost::Flyouts, L"Windows.UI.Xaml.Controls.Border",
                            L"VirtualDesktopBarBackground") ==
              ShellBorder::None);

static_assert(CanReusePanel(ShellScan::Recheck, 1, 1, true, 750));
static_assert(!CanReusePanel(ShellScan::Discover, 1, 1, true, 750));
static_assert(!CanReusePanel(ShellScan::Settings, 1, 1, true, 750));
static_assert(!CanReusePanel(ShellScan::Recheck, 1, 2, true, 750));
static_assert(!CanReusePanel(ShellScan::Recheck, 1, 1, false, 750));
static_assert(!CanReusePanel(ShellScan::Recheck, 1, 1, true, 4500));

HWND MakeTestWindow(PCWSTR name) {
    WNDCLASSW cls{};
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpfnWndProc = DefWindowProcW;
    cls.lpszClassName = name;
    if (!RegisterClassW(&cls)) {
        return nullptr;
    }
    return CreateWindowExW(0, name, L"", WS_OVERLAPPED, 0, 0, 10, 10,
                           nullptr, nullptr, cls.hInstance, nullptr);
}

int main() {
    const DWORD thread = GetCurrentThreadId();
    g_shellHost = ShellHost::Search;
    const HWND ordinary = MakeTestWindow(L"BorderPolicyTest");
    if (!ordinary || !ShellWindows(false).empty()) return 1;
    const HWND core = MakeTestWindow(kCoreWindow);
    if (!core || ShellWindows(false)[thread] != core || !ShellWindows(true).empty()) return 2;
    g_shellHost = ShellHost::Widgets;
    if (IsShellXamlWindow(core) || !ShellWindows(false).empty()) return 3;
    g_shellHost = ShellHost::Flyouts;
    if (!IsShellXamlWindow(core) || ShellWindows(false)[thread] != core) return 4;
    g_shellHost = ShellHost::Explorer;
    const HWND keyboard = MakeTestWindow(L"Shell_InputSwitchTopLevelWindow");
    if (!keyboard || ShellWindows(false)[thread] != keyboard || !CurrentThreadOwnsShellXamlWindow()) return 5;
    if (!DestroyWindow(keyboard) || !DestroyWindow(core) || !DestroyWindow(ordinary) ||
        CurrentThreadOwnsShellXamlWindow()) return 6;

    Wh_ModBeforeUninit();
    Xaml::Hosting::IDesktopWindowXamlSourceFactory factory{nullptr};
    SetXamlContent original = nullptr;
    HookFactoryMethod(factory, 7, CaptureShellContent, original);
    return original ? 7 : 0;
}
