// Keep the UI thread stalled until the unload diagnostic arrives.
#include <atomic>
#include <cstdarg>
#include <cwchar>
#include <windows.h>

static HANDLE unloadReported;
static std::atomic<unsigned> unloadReports;
static wchar_t unloadMessage[256];

static void CaptureLog(const wchar_t* format, ...) {
    if (std::wcsncmp(format, L"Unload waiting ", 15) != 0) return;
    if (unloadReports.fetch_add(1)) return;
    va_list args;
    va_start(args, format);
    std::vswprintf(unloadMessage, 256, format, args);
    va_end(args);
    SetEvent(unloadReported);
}

#undef Wh_Log
#define Wh_Log(...) CaptureLog(__VA_ARGS__)
#include "../Mod/windows-border-switch.wh.cpp"

constexpr BorderColor ParseColor(std::wstring_view value, bool perApp = false) {
    return TryParseColor(value, perApp).value_or(BorderColor{});
}

static_assert(TryParseColor(L" DeFaUlt ", true) == BorderColor{});
static_assert(!TryParseColor(L"default") && !TryParseColor(L"hdie", true));
static_assert(!TryParseColor(L"#0078D") && !TryParseColor(L"#ZZZZZZ"));
static_assert(TryParseColor(L"0078D4 ") == TryParseColor(L"#0078D4"));
static_assert(ParseRadius(L"8px") < 0);
static_assert(ParseColor(L"") == BorderColor{});
static_assert(ParseColor(L"  ", true).mode == ColorMode::Inherit);
static_assert(ParseColor(L"default", true).mode == ColorMode::Default);
static_assert(ParseColor(L" HiDe\t").Resolve(0) == DWMWA_COLOR_NONE);
static_assert(ParseColor(L"ACCENT").Resolve(42) == 42);
static_assert(ParseColor(L" #Ff8a01 ").Resolve(0) == RGB(255, 138, 1));
static_assert(ParseColor(L"000000").mode == ColorMode::Custom);
static_assert(ParseColor(L"abcdef").Resolve(0) == RGB(171, 205, 239));
static_assert(ParseColor(L"#FFFFFFFF").Resolve(0) == DWMWA_COLOR_DEFAULT);
static_assert(ParseColor(L"123456z") == BorderColor{});
static_assert(ParseColor(L"12345z") == BorderColor{});
static_assert(ParseRadius(L"") == -1 && ParseRadius(L" 0 ") == 0);
static_assert(ParseRadius(L"16") == 16 && ParseRadius(L"37") == 37);
static_assert(ParseRadius(L"-2") == -1 && ParseRadius(L"0.4") == -1);
static_assert(ParseRadius(L"4294967296") == -1);
static_assert(ParseCorner(L"round") == DWMWCP_ROUND);
static_assert(ParseCorner(L"small") == DWMWCP_ROUNDSMALL);
static_assert(ParseCorner(L"off") == DWMWCP_DONOTROUND);
static_assert(ParseCorner(L"default") == DWMWCP_DEFAULT);
static_assert(!WindowSettings{}.AnyEnabled());
static_assert(WindowSettings{{}, {}, {}, true}.AnyEnabled());
static_assert(WindowSettings{{{}, DWMWCP_ROUND}}.AnyEnabled());
constexpr WindowSettings globalStyles{{ParseColor(L"accent"), DWMWCP_ROUND},
                                      {ParseColor(L"hide"), DWMWCP_DONOTROUND},
                                      {ParseColor(L"ff0000"), DWMWCP_ROUNDSMALL}};
constexpr AppStyle overrides{ParseColor(L"default", true), ParseColor(L"", true),
                             ParseColor(L"hide", true), DWMWCP_DEFAULT};
static_assert(ResolveStyle(globalStyles, {}, true, false) == globalStyles.active);
static_assert(ResolveStyle(globalStyles, {}, false, false) == globalStyles.inactive);
static_assert(ResolveStyle(globalStyles, {}, true, true) == globalStyles.dialog);
static_assert(ResolveStyle(globalStyles, {}, false, true) == globalStyles.dialog);
static_assert(ResolveStyle(globalStyles, overrides, true, false) == WindowStyle{});
static_assert(ResolveStyle(globalStyles, overrides, false, false) == WindowStyle{ParseColor(L"hide")});
static_assert(ResolveStyle(globalStyles, overrides, true, true) == WindowStyle{ParseColor(L"hide")});
static_assert(ResolveStyle({}, overrides, false, true).color.mode == ColorMode::Hide);
static_assert(CaptionFor(true, true, true) == CaptionEffect::Transparent);
static_assert(CaptionFor(true, true, false) == CaptionEffect::Neutral);
static_assert(CaptionFor(false, true, true) == CaptionEffect::Default);
static_assert(CaptionFor(true, false, true) == CaptionEffect::Transparent);
static_assert(CaptionFor(true, false, false) == CaptionEffect::Default);
static_assert(CaptionFor(false, false, true) == CaptionEffect::Default);
static_assert(CaptionFor(false, false, false) == CaptionEffect::Default);
static_assert(CaptionFor(false, true, false) == CaptionEffect::Default);
static_assert(std::wstring_view{kShellSettings[1].key} == L"taskView");
static_assert(KeepProperty({{}, 0}, EditKind::Radius, ShellBorder::Search));
static_assert(!KeepProperty({{}, 0}, EditKind::Brush, ShellBorder::Search));
static_assert(!KeepProperty({{}, 0}, EditKind::ShadowOrder, ShellBorder::Search));
static_assert(KeepProperty({ParseColor(L"hide")}, EditKind::Brush, ShellBorder::Search));
static_assert(KeepProperty({ParseColor(L"hide")}, EditKind::BackgroundSizing, ShellBorder::Search));
static_assert(KeepProperty({ParseColor(L"hide")}, EditKind::ShadowOrder, ShellBorder::Search));
static_assert(!KeepProperty({ParseColor(L"hide")}, EditKind::Radius, ShellBorder::Search));
static_assert(!KeepProperty({ParseColor(L"accent")}, EditKind::BackgroundSizing, ShellBorder::Search));
static_assert(KeepProperty({ParseColor(L"accent")}, EditKind::Brush, ShellBorder::Search));
static_assert(KeepProperty({ParseColor(L"#00ab07")}, EditKind::ShadowOrder, ShellBorder::Search));
static_assert(!KeepProperty({}, EditKind::BackgroundSizing, ShellBorder::Search));

static_assert(KeepProperty({ParseColor(L"hide")}, EditKind::Opacity, ShellBorder::Taskbar));
static_assert(!KeepProperty({ParseColor(L"hide")}, EditKind::Brush, ShellBorder::Taskbar));
static_assert(!KeepProperty({ParseColor(L"accent")}, EditKind::Opacity, ShellBorder::Taskbar));
static_assert(KeepProperty({ParseColor(L"accent")}, EditKind::Brush, ShellBorder::Taskbar));
static_assert(!KeepProperty({}, EditKind::Opacity, ShellBorder::Taskbar));
static_assert(!KeepProperty({ParseColor(L"hide")}, EditKind::Opacity, ShellBorder::Search));

static_assert(IsRadiusLayer(ShellHost::Start, L"RightCompanionDropShadow"));
static_assert(IsRadiusLayer(ShellHost::Start, L"LeftCompanionDropShadow"));
static_assert(!IsRadiusLayer(ShellHost::Start, L"RightCompanionDropShadowDismissTarget"));
static_assert(!IsRadiusLayer(ShellHost::Search, L"RightCompanionDropShadow"));
static_assert(!SupportsPanelRadius(ShellBorder::Taskbar));
static_assert(!SupportsPanelRadius(ShellBorder::Widgets));
static_assert(SupportsPanelRadius(ShellBorder::KeyboardLayout));
static_assert(SupportsPanelRadius(ShellBorder::Start));
static_assert(SupportsPanelRadius(ShellBorder::Search));
static_assert(SupportsPanelRadius(ShellBorder::Notifications));
static_assert(SupportsPanelRadius(ShellBorder::QuickSettings));
static_assert(SupportsPanelRadius(ShellBorder::TaskView));

static_assert(IsRadiusLayer(ShellHost::Search, L"dropshadow"));
static_assert(IsRadiusLayer(ShellHost::Start, L"AcrylicOverlay"));
static_assert(!IsRadiusLayer(ShellHost::Start, L"AccentLayerBorder"));
static_assert(IsRadiusLayer(ShellHost::Search, L"AccentLayerBorder"));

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

constexpr bool CheckDiscovery() {
    PanelDiscovery panel{0};
    if (panel.Retry(0, true) || panel.attempt) return false;
    if (!panel.Retry(100, false) || panel.due != 350) return false;
    if (!panel.Retry(350, false) || panel.due != 1100) return false;
    return !panel.Retry(1100, false);
}
static_assert(CheckDiscovery());
static_assert(CompositePanel(ShellHost::Start) && CompositePanel(ShellHost::Flyouts));
static_assert(!CompositePanel(ShellHost::Widgets) && !CompositePanel(ShellHost::Explorer));
static_assert([] {
    PanelDiscovery item{100};
    return item.Retry(100, true, true) && item.due == 1000 && !item.Retry(1000, false, true);
}());

static_assert([] {
    PanelDiscovery item{100};
    return item.Retry(100, false, true) && item.Retry(350, true, true) &&
           item.due == 1250 && !item.Retry(1250, true, true);
}());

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
    PanelQueue queue;
    g_pendingPanels = &queue;
    for (int i = 0; i < 1000; ++i) ScheduleShellScan(queue, keyboard, i);
    if (queue.size() != 1 || queue.at(keyboard).due != 100) return 8;
    queue.at(keyboard).Retry(100, false);
    ScheduleShellScan(queue, keyboard, 120);
    if (queue.at(keyboard).due != 220 || queue.at(keyboard).attempt != 0) return 9;
    OnShellXamlWindow(nullptr, EVENT_OBJECT_SHOW, ordinary, OBJID_WINDOW, CHILDID_SELF, 0, 0);
    OnShellXamlWindow(nullptr, EVENT_OBJECT_SHOW, core, OBJID_CLIENT, CHILDID_SELF, 0, 0);
    if (queue.size() != 1) return 10;
    OnShellXamlWindow(nullptr, EVENT_OBJECT_UNCLOAKED, core, OBJID_WINDOW, CHILDID_SELF, 0, 0);
    if (queue.size() != 2) return 11;
    OnShellXamlWindow(nullptr, EVENT_OBJECT_CLOAKED, core, OBJID_WINDOW, CHILDID_SELF, 0, 0);
    if (queue.size() != 1 || !queue.contains(keyboard)) return 12;
    if (ScanDuePanels(queue) != INFINITE || !queue.empty()) return 13;
    for (auto event : {EVENT_OBJECT_DESTROY, EVENT_OBJECT_HIDE, EVENT_OBJECT_CLOAKED}) {
        OnShellXamlWindow(nullptr, EVENT_OBJECT_SHOW, keyboard, OBJID_WINDOW, CHILDID_SELF, 0, 0);
        OnShellXamlWindow(nullptr, event, keyboard, OBJID_WINDOW, CHILDID_SELF, 0, 0);
        if (!queue.empty()) return 14;
    }
    g_pendingPanels = nullptr;
    const auto current = CurrentPanelThread();
    PanelThread retired{};
    winrt::handle transient{CreateThread(nullptr, 0, [](void* arg) -> DWORD {
        *static_cast<PanelThread*>(arg) = CurrentPanelThread();
        return 0;
    }, &retired, 0, nullptr)};
    if (!transient || WaitForSingleObject(transient.get(), 5000) != WAIT_OBJECT_0) return 15;
    transient.close();
    retired.id = current.id;  // Simulate reuse of the numeric thread ID.
    g_shellSources.sources.emplace_back(retired, winrt::weak_ref<ShellSource>{});
    g_keyboardLayoutElements.sources.emplace_back(retired, winrt::weak_ref<Xaml::FrameworkElement>{});
    g_shellSources.sources.emplace_back(current, winrt::weak_ref<ShellSource>{});
    PruneClosedIslands();
    if (!g_keyboardLayoutElements.sources.empty() || g_shellSources.sources.size() != 1 ||
        g_shellSources.sources[0].first != current) return 16;
    if (!DestroyWindow(keyboard) || !DestroyWindow(core) || !DestroyWindow(ordinary) ||
        CurrentThreadOwnsShellXamlWindow()) return 6;

    // A new owner must reap exited threads without a settings change.
    for (int i = 0; i < 16; ++i) {
        winrt::handle owner{CreateThread(nullptr, 0, [](void*) -> DWORD {
            CurrentPanelThread();
            return 0;
        }, nullptr, 0, nullptr)};
        if (!owner || WaitForSingleObject(owner.get(), 5000) != WAIT_OBJECT_0 ||
            g_panelOwners.size() != 2) return 17;
    }
    if (FindAppRule(0).has_value() || FindAppRule(GetCurrentProcessId()) != AppStyle{}) return 18;
    {
        PanelWrite write;
        if (!write.admitted || g_panelWriters != 1) return 19;
    }
    if (g_panelWriters) return 20;

    // Failed removal leaves a live but disabled delegate. Reuse it on
    // re-enable, but don't revive a pending registration or a dead delegate.
    {
        auto lifetime = std::make_shared<FocusLifetime>();
        FocusSubscription pending{{}, lifetime};
        lifetime->active = false;
        if (!pending.ResumeIfLive() || lifetime->active) return 30;
        pending.token.value = 1;
        if (!pending.ResumeIfLive() || !lifetime->active) return 31;
        lifetime.reset();
        if (pending.ResumeIfLive() || g_focusDelegates) return 32;
    }

    // A timed-out request must not run after delivery resumes. A successful
    // retry on that UI thread must remain cleanable after its last flyout dies.
    struct UiProbe {
        winrt::handle ready{CreateEventW(nullptr, FALSE, FALSE, nullptr)};
        winrt::handle resume{CreateEventW(nullptr, FALSE, FALSE, nullptr)};
        HWND flyout = nullptr;
        HWND endpoint = nullptr;
    } probe;
    winrt::handle reported{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    if (!reported) return 33;
    unloadReported = reported.get();
    DWORD uiThread = 0;
    winrt::handle ui{CreateThread(nullptr, 0, [](void* arg) -> DWORD {
        auto& probe = *static_cast<UiProbe*>(arg);
        probe.flyout = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0,
                                       HWND_MESSAGE, nullptr, nullptr, nullptr);
        SetEvent(probe.ready.get());
        if (WaitForSingleObject(probe.resume.get(), 5000) != WAIT_OBJECT_0) return 1;
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (!msg.hwnd && msg.message == WM_APP) {
                DestroyWindow(probe.flyout);
                const auto owner = CurrentPanelThread();
                {
                    std::lock_guard lock(g_ownerMutex);
                    probe.endpoint = g_panelOwners.at(owner.generation).endpoint;
                }
                SetEvent(probe.ready.get());
                if (WaitForSingleObject(unloadReported, 8000) != WAIT_OBJECT_0) return 2;
            } else {
                DispatchMessageW(&msg);
            }
        }
        return 0;
    }, &probe, 0, &uiThread)};
    if (!ui || WaitForSingleObject(probe.ready.get(), 5000) != WAIT_OBJECT_0 || !probe.flyout) return 22;
    bool delivered = true;
    RequestShellScan(probe.flyout, ShellScan::Discover, &delivered);
    if (delivered || g_dispatch.id || !g_pendingUnhooks.empty()) return 23;
    SetEvent(probe.resume.get());
    RequestShellScan(probe.flyout, ShellScan::Discover, &delivered);
    if (!delivered || !PostThreadMessageW(uiThread, WM_APP, 0, 0)) return 24;
    if (WaitForSingleObject(probe.ready.get(), 5000) != WAIT_OBJECT_0 || !IsWindow(probe.endpoint)) return 25;
    if (unloadReports) return 34;
    const auto started = GetTickCount64();
    Wh_ModBeforeUninit();
    if (unloadReports != 1 || GetTickCount64() - started < 1900 ||
        !std::wcsstr(unloadMessage, L"restoring panel") ||
        !std::wcsstr(unloadMessage, L"scan=in progress") ||
        !std::wcsstr(unloadMessage, (L"thread=" + std::to_wstring(uiThread) + L",").c_str())) return 35;
    if (IsWindow(probe.endpoint) || g_focusDelegates || !g_pendingUnhooks.empty()) return 26;
    PostThreadMessageW(uiThread, WM_QUIT, 0, 0);
    if (WaitForSingleObject(ui.get(), 5000) != WAIT_OBJECT_0) return 27;
    Wh_ModUninit();
    if (g_shellXamlEdits || g_widgetEdits || PanelWrite{}.admitted || g_shellCallbacks) return 21;
    Xaml::Hosting::IDesktopWindowXamlSourceFactory factory{nullptr};
    SetXamlContent original = nullptr;
    HookFactoryMethod(factory, 7, CaptureShellContent, original);
    return original ? 7 : 0;
}
