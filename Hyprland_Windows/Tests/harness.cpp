// Test harness for the mod. Compiles the *bundled* mod (so the bundler itself
// is covered too) with Windhawk's WH_EDITING stubs and exercises it against
// real windows on the desktop. Run build.ps1, which bundles first.
//
// Usage: harness.exe [--dpi-unaware] [--no-input] [--desktops] [--new-desktop]
//                    [--gestures] [--top-edge] [--title-bar-fade] [--caption-panel] [--border]
//   --dpi-unaware   don't opt into per-monitor DPI awareness
//   --no-input      skip the tests that inject mouse input
//   --desktops      only the Win+Tab tests
//   --new-desktop   with them, make a desktop and take it away again - once
//                   followed by the shell's Task View crashing
//   --gestures      only the window action and shortcut tests
//   --top-edge      only the upper-edge hit tests on native windows
//   --title-bar-fade  only native title bar translucency
//   --caption-panel  only the hover panel for caption buttons
//   --border         only border color, scope and focus-change tests
//   --review        only the window-behavior regressions from code review
//   --shutdown      only delayed cleanup of a window on a busy UI thread
//   --shutdown-active  same cleanup with the UI blocked inside the subclass chain
//   --shutdown-responsive  verifies the acknowledged synchronous cleanup path
//   --shutdown-windowless  verifies teardown and timer cleanup after the last window closes
//   --shutdown-stalled     verifies the deferred worker stops for a stalled owner
//   --shutdown-late-window verifies queued cleanup after the deferred worker stops
//   --shutdown-mouse       verifies pending releases when a new press arrives during teardown
#include <dwmapi.h>

static int TestGetIntSetting(PCWSTR format, ...);
static PCWSTR TestGetStringSetting(PCWSTR format, ...);
static HWND TestGetForegroundWindow();
static BOOL TestSystemParametersInfoW(UINT action, UINT param, PVOID data, UINT flags);
static BOOL TestGetCursorPos(LPPOINT point);
static SHORT TestGetAsyncKeyState(int key);
static int TestGetSystemMetrics(int index);
static UINT TestSendInput(UINT count, LPINPUT inputs, int size);
static HRESULT TestDwmSetWindowAttribute(HWND hwnd, DWORD attribute, LPCVOID value, DWORD size);

#define Wh_GetIntSetting TestGetIntSetting
#define Wh_GetStringSetting TestGetStringSetting
#define GetForegroundWindow TestGetForegroundWindow
#define SystemParametersInfoW TestSystemParametersInfoW
#define GetCursorPos TestGetCursorPos
#define GetAsyncKeyState TestGetAsyncKeyState
#define GetSystemMetrics TestGetSystemMetrics
#define SendInput TestSendInput
#define DwmSetWindowAttribute TestDwmSetWindowAttribute
#include "../build/hyprland-windows.wh.cpp"
#undef Wh_GetIntSetting
#undef Wh_GetStringSetting
#undef GetForegroundWindow
#undef SystemParametersInfoW
#undef GetCursorPos
#undef GetAsyncKeyState
#undef GetSystemMetrics
#undef SendInput
#undef DwmSetWindowAttribute

#include <shellapi.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>

// What the mod keeps to itself, asked of it by the tests.
static bool IsBorderFading(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_borderMutex);
    return g_borderFades.count(hwnd) != 0;
}

static bool IsDragFading(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_fadeMutex);
    return g_fades.count(hwnd) != 0;
}

static bool IsSnapping(HWND hwnd) {
    std::lock_guard lock(g_snapMutex);
    return g_snaps.contains(hwnd);
}

// The last press on this thread, forgotten: the next one starts afresh.
static void ForgetLastPress() {
    g_lastPressTick = 0;
    g_lastPressRoot = nullptr;
}

static int g_failures = 0;
static int g_passes = 0;

static std::unordered_map<std::wstring, int> g_testIntSettings;
static std::unordered_map<std::wstring, std::wstring> g_testStringSettings;
static thread_local HWND g_testForegroundWindow;
static thread_local bool g_testHighContrast;
static thread_local const POINT* g_testDragCursor;
static thread_local int g_testSnapKey;
static thread_local bool g_testSnapKeyDown;
static thread_local bool g_testSwapButtons;
static thread_local bool g_testPhysicalPrimaryDown;
static thread_local UINT g_testSendInputResult = static_cast<UINT>(-1);
struct TestMouseInjection {
    UINT calls = 0;
    DWORD flags = 0;
};
static thread_local TestMouseInjection* g_testMouseInjection;
struct TestBorderAttribute {
    HWND window;
    COLORREF color = DWMWA_COLOR_DEFAULT;
};
static thread_local TestBorderAttribute* g_testBorderAttribute;

static HWND TestGetForegroundWindow() {
    return g_testForegroundWindow ? g_testForegroundWindow : GetForegroundWindow();
}

static BOOL TestSystemParametersInfoW(UINT action, UINT param, PVOID data, UINT flags) {
    if (g_testHighContrast && action == SPI_GETHIGHCONTRAST) {
        static_cast<HIGHCONTRASTW*>(data)->dwFlags = HCF_HIGHCONTRASTON;
        return TRUE;
    }
    return SystemParametersInfoW(action, param, data, flags);
}

static BOOL TestGetCursorPos(LPPOINT point) {
    if (!g_testDragCursor) {
        return GetCursorPos(point);
    }
    *point = *g_testDragCursor;
    return TRUE;
}

static SHORT TestGetAsyncKeyState(int key) {
    if (g_testSwapButtons && (key == VK_LBUTTON || key == VK_RBUTTON)) {
        return key == VK_RBUTTON && g_testPhysicalPrimaryDown ? static_cast<SHORT>(0x8000) : 0;
    }
    if (g_testDragCursor && key == g_testSnapKey) {
        return g_testSnapKeyDown ? static_cast<SHORT>(0x8000) : 0;
    }
    return GetAsyncKeyState(key);
}

static int TestGetSystemMetrics(int index) {
    return index == SM_SWAPBUTTON && g_testSwapButtons ? TRUE : GetSystemMetrics(index);
}

static UINT TestSendInput(UINT count, LPINPUT inputs, int size) {
    if (g_testMouseInjection) {
        ++g_testMouseInjection->calls;
        for (UINT i = 0; i < count; ++i) {
            if (inputs[i].type == INPUT_MOUSE) {
                g_testMouseInjection->flags |= inputs[i].mi.dwFlags;
            }
        }
        return count;
    }
    if (g_testSendInputResult != static_cast<UINT>(-1)) {
        return g_testSendInputResult;
    }
    return SendInput(count, inputs, size);
}

static HRESULT TestDwmSetWindowAttribute(HWND hwnd, DWORD attribute, LPCVOID value, DWORD size) {
    HRESULT result = DwmSetWindowAttribute(hwnd, attribute, value, size);
    if (SUCCEEDED(result) && attribute == DWMWA_BORDER_COLOR && size == sizeof(COLORREF) &&
        g_testBorderAttribute && hwnd == g_testBorderAttribute->window) {
        g_testBorderAttribute->color = *static_cast<const COLORREF*>(value);
    }
    return result;
}

static int TestGetIntSetting(PCWSTR format, ...) {
    wchar_t name[256];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(name, ARRAYSIZE(name), _TRUNCATE, format, args);
    va_end(args);
    auto it = g_testIntSettings.find(name);
    return it == g_testIntSettings.end() ? 0 : it->second;
}

static PCWSTR TestGetStringSetting(PCWSTR format, ...) {
    wchar_t name[256];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(name, ARRAYSIZE(name), _TRUNCATE, format, args);
    va_end(args);
    auto it = g_testStringSettings.find(name);
    return it == g_testStringSettings.end() ? L"" : it->second.c_str();
}

static std::vector<WindowShortcut> SetTestWindowShortcuts(
    std::vector<WindowShortcut> shortcuts) {
    std::lock_guard lock(g_settings.windowShortcutsMutex);
    return std::exchange(g_settings.windowShortcuts, std::move(shortcuts));
}

#define CHECK(cond, ...)                          \
    do {                                          \
        if (cond) {                               \
            g_passes++;                           \
            printf("PASS: " __VA_ARGS__);         \
        } else {                                  \
            g_failures++;                         \
            printf("FAIL: " __VA_ARGS__);         \
        }                                         \
        printf("\n");                             \
        fflush(stdout);                           \
    } while (0)

// Screenshots go to the "out" directory next to harness.exe.
static std::string g_outDir;

static std::string OutDirNextToExe() {
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir = path;
    dir.erase(dir.find_last_of("\\/") + 1);
    return dir + "out\\";
}

// Pumps messages the way an application does, with the mod's hook logic
// applied to every retrieved message.
static void Pump(DWORD ms) {
    DWORD end = GetTickCount() + ms;
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            ProcessRetrievedMessage(&msg);
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        DWORD now = GetTickCount();
        if ((int)(end - now) <= 0) {
            break;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, end - now, QS_ALLINPUT);
    }
}

static RECT ClientRectOnScreen(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    MapWindowPoints(hwnd, nullptr, (POINT*)&rc, 2);
    return rc;
}

static void PrintRects(const char* label, HWND hwnd) {
    RECT w, c = ClientRectOnScreen(hwnd);
    GetWindowRect(hwnd, &w);
    printf("  %s: window (%ld,%ld)-(%ld,%ld) client (%ld,%ld)-(%ld,%ld)\n",
           label, w.left, w.top, w.right, w.bottom, c.left, c.top, c.right,
           c.bottom);
}

static bool SaveBmp(const char* path, int w, int h, const void* bgra) {
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = -h;  // top-down
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    ih.biCompression = BI_RGB;
    DWORD imageSize = (DWORD)w * h * 4;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + imageSize;
    FILE* f = fopen(path, "wb");
    if (!f) {
        return false;
    }
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    fwrite(bgra, imageSize, 1, f);
    fclose(f);
    return true;
}

// Captures what DWM actually shows on screen for the given rect.
static void CaptureScreen(RECT rc, const char* name) {
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, bmp);
    BitBlt(mem, 0, 0, w, h, screen, rc.left, rc.top, SRCCOPY | CAPTUREBLT);
    GdiFlush();
    std::string path = g_outDir + name + ".bmp";
    bool ok = SaveBmp(path.c_str(), w, h, bits);
    printf("  screenshot %s (%dx%d): %s\n", name, w, h, ok ? "saved" : "FAILED");
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

static void CaptureWindow(HWND hwnd, const char* name, int margin = 24) {
    RECT rc;
    GetWindowRect(hwnd, &rc);
    rc.left -= margin;
    rc.top -= margin;
    rc.right += margin;
    rc.bottom += margin;
    CaptureScreen(rc, name);
}

////////////////////////////////////////////////////////////////////////////////
// Test window

static int g_sizeMoveEnter, g_sizeMoveExit;
// Mouse moves the window got while a move/resize loop was running: the loop
// owns the mouse for as long as it lasts. Counted from WM_ENTERSIZEMOVE,
// because the request that starts a resize is answered asynchronously, so
// ordinary input still reaches the app until then.
static int g_mouseMovesSeen;
// Clicks the window got in its client area, which during a Win + mouse drag
// has to stay zero: neither the press the mod consumes nor the synthetic one
// it drives the resize loop with may reach the app.
static int g_clientClicksSeen;
// The translucency of a window being dragged, sampled from another thread:
// this one is inside the modal loop for as long as the drag lasts.
static std::atomic<bool> g_fadeSawLayered;
static std::atomic<int> g_fadeMinAlpha;
// An application that does work of its own before DefWindowProc gets around
// to starting the loop, which is every application with anything to do. The
// release that ends a resize can be on its way during that gap, and the test
// window can stand in for such an application by waiting here.
static std::atomic<int> g_sizeCommandDelayMs;
static thread_local bool g_testAppSetsCaptionCursor;
static thread_local bool g_testAppOwnsCaption;

static LRESULT CALLBACK TestWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ENTERSIZEMOVE:
            g_sizeMoveEnter++;
            g_mouseMovesSeen = 0;
            break;
        case WM_EXITSIZEMOVE:
            g_sizeMoveExit++;
            break;
        case WM_MOUSEMOVE:
            g_mouseMovesSeen++;
            break;
        case WM_NCHITTEST:
            if (g_testAppOwnsCaption) {
                return HTCAPTION;
            }
            break;
        case WM_NCMOUSEMOVE:
            if (g_testAppSetsCaptionCursor) {
                SetCursor(LoadCursorW(nullptr, IDC_ARROW));
                return 0;
            }
            break;
        case WM_SYSCOMMAND:
            if ((wp & 0xFFF0) == SC_SIZE && g_sizeCommandDelayMs > 0) {
                // Pumped, not just waited: an application that gets around to
                // its own queue here - a nested loop, a COM call, DoEvents -
                // retrieves the release that was posted for the loop that has
                // not started yet, and the mod then swallows it as its own.
                DWORD end = GetTickCount() + g_sizeCommandDelayMs;
                while ((int)(end - GetTickCount()) > 0) {
                    MSG m;
                    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
                        ProcessRetrievedMessage(&m);
                        TranslateMessage(&m);
                        DispatchMessageW(&m);
                    }
                    Sleep(5);
                }
            }
            break;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONUP:
            g_clientClicksSeen++;
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            HBRUSH bg = CreateSolidBrush(RGB(230, 240, 255));
            FillRect(hdc, &rc, bg);
            DeleteObject(bg);
            // Red line on the very first client rows: shows where the client
            // area starts in the screenshots.
            RECT line{rc.left, rc.top, rc.right, rc.top + 2};
            HBRUSH red = CreateSolidBrush(RGB(220, 0, 0));
            FillRect(hdc, &line, red);
            DeleteObject(red);
            SetBkMode(hdc, TRANSPARENT);
            WCHAR text[128];
            swprintf(text, 128, L"client %ldx%ld", rc.right - rc.left,
                     rc.bottom - rc.top);
            TextOutW(hdc, 12, 12, text, (int)wcslen(text));
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND CreateTestWindow(PCWSTR title, bool withMenu, int x, int y) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = TestWndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"HyprlandWindowsTestWnd";
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        RegisterClassW(&wc);
        registered = true;
    }

    HMENU menu = nullptr;
    if (withMenu) {
        menu = CreateMenu();
        HMENU file = CreatePopupMenu();
        AppendMenuW(file, MF_STRING, 1, L"&Open");
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)file, L"&File");
        AppendMenuW(menu, MF_STRING, 2, L"&Edit");
        AppendMenuW(menu, MF_STRING, 3, L"&Help");
    }

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST, L"HyprlandWindowsTestWnd", title,
                                WS_OVERLAPPEDWINDOW, x, y, 560, 360, nullptr,
                                menu, GetModuleHandleW(nullptr), nullptr);
    // A child control covering part of the client, like real apps have.
    CreateWindowExW(0, L"BUTTON", L"child button", WS_CHILD | WS_VISIBLE, 20,
                    60, 160, 32, hwnd, (HMENU)100, GetModuleHandleW(nullptr),
                    nullptr);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    // If the real mod is installed in Windhawk it is injected into this
    // process too and may have auto-hidden the title bar already ("hide by
    // default"). Ask it to put the title bar back so the copy compiled into
    // the harness is the only one acting on the window.
    static const UINT realModMsgs[] = {
        RegisterWindowMessageW(L"HyprlandWindows_local@hyprland-windows"),
        RegisterWindowMessageW(L"HyprlandWindows_hyprland-windows"),
    };
    for (UINT m : realModMsgs) {
        PostMessageW(hwnd, m, kActionShow, 0);
    }
    Pump(200);
    return hwnd;
}

static bool RealModLoaded() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }
    MODULEENTRY32W me{sizeof(me)};
    bool found = false;
    for (BOOL ok = Module32FirstW(snap, &me); ok && !found;
         ok = Module32NextW(snap, &me)) {
        found = wcsstr(me.szModule, L"hyprland-windows") != nullptr;
    }
    CloseHandle(snap);
    return found;
}

////////////////////////////////////////////////////////////////////////////////
// Unit tests for the pure helpers

static void TestProgramListMatching() {
    const std::wstring paint = L"C:\\Program Files\\Paint\\mspaint.exe";
    const std::wstring anotherPaint = L"D:\\Tools\\Paint\\mspaint.exe";
    CHECK(ProgramEntryMatches(L" MSPaint.EXE ", paint) &&
              ProgramEntryMatches(L"mspaint.exe", anotherPaint),
          "a process name matches both installed copies");
    CHECK(ProgramEntryMatches(L" \"c:/program files/paint/MSPaint.exe\" ", paint),
          "a full path accepts case, slashes and copy-as-path quotes");
    CHECK(ProgramEntryMatches(L"C:\\Program Files\\Paint\\mspaint.exe", paint) &&
              !ProgramEntryMatches(L"C:\\Program Files\\Paint\\mspaint.exe", anotherPaint),
          "a full path selects only the named copy");
    CHECK(ProgramEntryMatches(L"\\\\?\\C:\\Program Files\\Paint\\mspaint.exe", paint) &&
              ProgramEntryMatches(L"//?/UNC/server/share/tool.exe", L"\\\\server\\share\\tool.exe"),
          "extended-length drive and UNC prefixes match their ordinary paths");
    const std::wstring longPath = L"C:\\" + std::wstring(270, L'a') + L"\\tool.exe";
    CHECK(ProgramEntryMatches(longPath.c_str(), longPath), "paths longer than MAX_PATH match");
    CHECK(!ProgramEntryMatches(L"Paint\\mspaint.exe", paint) &&
              !ProgramEntryMatches(L"", paint) && !ProgramEntryMatches(L"paint.exe", paint),
          "relative paths and empty or different names do not match");
    CHECK(!ThisProgramName().empty(), "the running executable still has a process name");
}

static void TestParsers() {
    printf("\n== parsers ==\n");
    TestProgramListMatching();
    CHECK(ParseKeyName(L"H") == 'H', "key 'H'");
    CHECK(ParseKeyName(L" h ") == 'H', "key ' h ' (trim + upper)");
    CHECK(ParseKeyName(L"7") == '7', "key '7'");
    CHECK(ParseKeyName(L"F12") == VK_F12, "key F12");
    CHECK(ParseKeyName(L"f1") == VK_F1, "key f1");
    CHECK(ParseKeyName(L"F25") == 0, "key F25 rejected");
    CHECK(ParseKeyName(L"Space") == VK_SPACE, "key Space");
    CHECK(ParseKeyName(L"PageUp") == VK_PRIOR, "key PageUp");
    CHECK(ParseKeyName(L"VK_INSERT") == VK_INSERT, "key VK_INSERT");
    CHECK(ParseKeyName(L"NumPad5") == VK_NUMPAD5, "key NumPad5");
    CHECK(ParseKeyName(L"0x48") == 0x48, "key 0x48");
    CHECK(ParseKeyName(L"") == 0, "key '' disabled");
    CHECK(ParseKeyName(L"nonsense") == 0, "key nonsense rejected");
    CHECK(ParseKeyName(nullptr) == 0, "key nullptr");

    CHECK(ParseBorderColor(L"") == kColorUntouched, "color '' untouched");
    CHECK(ParseBorderColor(L"default") == kColorUntouched,
          "color default untouched");
    CHECK(ParseBorderColor(L"none") == DWMWA_COLOR_NONE, "color none");
    CHECK(ParseBorderColor(L"#33ccff") == RGB(0x33, 0xcc, 0xff),
          "color #33ccff");
    CHECK(ParseBorderColor(L"33CCFF") == RGB(0x33, 0xcc, 0xff),
          "color 33CCFF (no #)");
    CHECK(ParseBorderColor(L"#fff") == RGB(255, 255, 255), "color #fff");
    CHECK(ParseBorderColor(L"accent") == kColorAccent, "color accent");
    CHECK(ParseBorderColor(L" ACCENT ") == kColorAccent,
          "color ' ACCENT ' (trim + case)");
    CHECK(ParseBorderColor(L"#12345") == kColorUntouched,
          "color #12345 rejected");
    CHECK(ParseBorderColor(L"#gg0000") == kColorUntouched,
          "color #gg0000 rejected");

    CHECK(ParseCorners(L"round") == DWMWCP_ROUND, "corners round");
    CHECK(ParseCorners(L"roundsmall") == DWMWCP_ROUNDSMALL,
          "corners roundsmall");
    CHECK(ParseCorners(L"none") == DWMWCP_DONOTROUND, "corners none");
    CHECK(ParseCorners(L"default") == DWMWCP_DEFAULT, "corners default");

    // An unset setting must fall back to the default combo, or a fresh install
    // where Windhawk has not written the settings out would have no hotkey.
    Hotkey def = ParseHotkey(L"");
    CHECK(def.vk == 'H' && def.ctrl && def.alt && !def.shift && !def.win,
          "hotkey '' falls back to Ctrl+Alt+H");
    Hotkey explicitCombo = ParseHotkey(L"Ctrl+Alt+H");
    CHECK(explicitCombo.vk == 'H' && explicitCombo.ctrl &&
              explicitCombo.alt && !explicitCombo.shift && !explicitCombo.win,
          "hotkey Ctrl+Alt+H");
    Hotkey winShift = ParseHotkey(L" win + shift + f4 ");
    CHECK(winShift.vk == VK_F4 && winShift.win && winShift.shift &&
              !winShift.ctrl && !winShift.alt,
          "hotkey 'win + shift + f4' (spacing and case)");
    Hotkey supers = ParseHotkey(L"Super+Control+Space");
    CHECK(supers.vk == VK_SPACE && supers.win && supers.ctrl,
          "hotkey Super/Control aliases");
    CHECK(ParseHotkey(L"none").vk == 0, "hotkey 'none' disables");
    CHECK(ParseHotkey(L"OFF").vk == 0, "hotkey 'off' disables");
    CHECK(ParseHotkey(L"H").vk == 'H' && !ParseHotkey(L"H").ctrl,
          "hotkey with no modifiers");
    CHECK(ParseHotkey(L"Ctrl+").vk == 0 && ParseHotkey(L"Ctrl+").ctrl,
          "hotkey with a trailing + and no key");
    CHECK(ParseHotkey(L"Ctrl+Alt+nonsense").vk == 0,
          "hotkey with an unknown key name");

    CHECK(ParseMenuBarMode(L"hide") == MenuBarMode::Hide, "menu mode hide");
    CHECK(ParseMenuBarMode(L"keepMenu") == MenuBarMode::KeepMenu,
          "menu mode keepMenu");
    CHECK(ParseMenuBarMode(L"skip") == MenuBarMode::Skip, "menu mode skip");
    CHECK(ParseMenuBarMode(L"") == MenuBarMode::Hide, "menu mode default");


    CHECK(AnimationProgress(0, 100) == 0.0, "an animation starts at zero");
    CHECK(AnimationProgress(100, 100) == 1.0, "and is done at its duration");
    CHECK(AnimationProgress(150, 100) == 1.0, "past which it stays done");
    CHECK(AnimationProgress(0, 0) == 1.0, "a zero-length one is done at once");
    double halfway = AnimationProgress(50, 100);
    CHECK(halfway > 0.49 && halfway < 0.51, "halfway is halfway (%.3f)",
          halfway);
    CHECK(AnimationProgress(25, 100) < 0.25 &&
              AnimationProgress(75, 100) > 0.75,
          "and it eases in and out");

    CHECK(BlendColor(RGB(0, 0, 0), RGB(255, 255, 255), 0.0) == RGB(0, 0, 0),
          "a blend starts on the first color");
    CHECK(BlendColor(RGB(0, 0, 0), RGB(255, 255, 255), 1.0) ==
              RGB(255, 255, 255),
          "and ends on the second");
    CHECK(BlendColor(RGB(0, 0, 0), RGB(200, 100, 50), 0.5) ==
              RGB(100, 50, 25),
          "every channel on its own (0x%06lX)",
          BlendColor(RGB(0, 0, 0), RGB(200, 100, 50), 0.5));
    CHECK(IsBlendableColor(RGB(1, 2, 3)), "a color can be blended");
    CHECK(!IsBlendableColor(DWMWA_COLOR_NONE), "\"no border\" cannot");
    CHECK(!IsBlendableColor(kColorUntouched), "neither can \"untouched\"");
    CHECK(!IsBlendableColor((COLORREF)DWMWA_COLOR_DEFAULT),
          "nor the system default");

    // "accent" is a color to fade through, unlike the two states above: it is
    // resolved to a real one every time it is used.
    COLORREF accent = AccentBorderColor();
    printf("  the accent color here is 0x%06lX\n", accent);
    CHECK(IsBlendableColor(accent), "the accent color resolves to a color");
    COLORREF wasActive = g_settings.borderActive;
    g_settings.borderActive = kColorAccent;
    CHECK(BorderColorFor(true) == accent, "and is what an accent border gets");
    CHECK(IsBlendableColor(BorderColorFor(true)),
          "so a fade to or from it works like any other color");
    g_settings.borderActive = wasActive;

    RECT rc{100, 100, 300, 300};
    CHECK(ResizeEdgeForPoint(rc, {120, 120}) == WMSZ_TOPLEFT, "corner top-left");
    CHECK(ResizeEdgeForPoint(rc, {280, 120}) == WMSZ_TOPRIGHT,
          "corner top-right");
    CHECK(ResizeEdgeForPoint(rc, {120, 280}) == WMSZ_BOTTOMLEFT,
          "corner bottom-left");
    CHECK(ResizeEdgeForPoint(rc, {280, 280}) == WMSZ_BOTTOMRIGHT,
          "corner bottom-right");

    CHECK(ParseDragTranslucency(L"") == DragTranslucency::Both,
          "translucency defaults to both drags");
    CHECK(ParseDragTranslucency(L"fade") == DragTranslucency::Both,
          "translucency fade");
    CHECK(ParseDragTranslucency(L"move") == DragTranslucency::MoveOnly,
          "translucency move only");
    CHECK(ParseDragTranslucency(L"opaque") == DragTranslucency::Off,
          "translucency opaque");
    CHECK(ParseDragTranslucency(L" OFF ") == DragTranslucency::Off,
          "translucency off");

    CHECK(ClampedSetting(0, 85, 10, 100) == 85,
          "a setting that was never written means the default");
    CHECK(ClampedSetting(50, 85, 10, 100) == 50, "a setting in range is kept");
    CHECK(ClampedSetting(400, 85, 10, 100) == 100, "a setting is clamped high");
    CHECK(ClampedSetting(3, 85, 10, 100) == 10, "a setting is clamped low");

    CHECK(DragAlphaFor(255, 85) == 216, "85%% of an opaque window (%d)",
          DragAlphaFor(255, 85));
    CHECK(DragAlphaFor(200, 50) == 100, "half of an already translucent one");
    CHECK(DragAlphaFor(255, 100) == 255, "100%% changes nothing");

    CHECK(FadeAlphaAt(255, 200, 100, 0) == 255, "a fade starts where it was");
    CHECK(FadeAlphaAt(255, 200, 100, 100) == 200, "and ends where it goes");
    CHECK(FadeAlphaAt(255, 200, 100, 150) == 200, "past its end it holds");
    CHECK(FadeAlphaAt(255, 200, 0, 0) == 200, "a zero-length fade is instant");
    BYTE half = FadeAlphaAt(255, 200, 100, 50);
    CHECK(half < 255 && half > 200, "halfway is in between (%d)", half);
    CHECK(FadeAlphaAt(255, 200, 100, 25) > FadeAlphaAt(255, 200, 100, 75),
          "and a fade only goes one way");
}

////////////////////////////////////////////////////////////////////////////////
// Geometry / rendering tests

struct CaptionPanelSample {
    DWORD peak = 0;
    size_t glyphPixels = 0;
};

static CaptionPanelSample RenderCaptionPanelPreview(CaptionPanel& panel,
    const CaptionPanelPalette& palette, const char* name, BYTE backdrop, size_t button) {
    if (!PaintCaptionPanel(panel, palette)) {
        return {};
    }
    panel.dirty = true;
    const auto& surface = panel.surface;
    std::vector<DWORD> image(surface.size.cx * surface.size.cy);
    CaptionPanelSample sample;
    for (size_t i = 0; i < image.size(); ++i) {
        const DWORD pixel = surface.pixels[i];
        const DWORD alpha = pixel >> 24;
        const DWORD base = backdrop * (255 - alpha) / 255;
        image[i] = (pixel & 0xFFFFFF) + base * 0x010101;
        if (alpha && (i % surface.size.cx) / panel.layout.buttonWidth == button) {
            ++sample.glyphPixels;
            if (alpha > (sample.peak >> 24)) {
                sample.peak = pixel;
            }
        }
    }
    SaveBmp((g_outDir + name).c_str(), surface.size.cx, surface.size.cy, image.data());
    return sample;
}

static LRESULT CALLBACK UseNativeCaptionForTest(HWND hwnd, UINT msg, WPARAM wp,
                                               LPARAM lp, UINT_PTR, DWORD_PTR) {
    return msg == WM_NCCALCSIZE ? DefWindowProcW(hwnd, msg, wp, lp)
                                : DefSubclassProc(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK AppCaptionButtonsForTest(HWND hwnd, UINT msg, WPARAM wp,
                                                LPARAM lp, UINT_PTR, DWORD_PTR frame) {
    if (msg == WM_NCHITTEST) {
        const POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        const auto layout = GetCaptionPanelLayout(frame ? reinterpret_cast<HWND>(frame) : hwnd);
        if (frame && point.y < layout.bounds.top +
                (layout.bounds.bottom - layout.bounds.top) * 2 / 3) {
            return HTTRANSPARENT;
        }
        const int button = CaptionPanelButtonAt(layout, point);
        if (button >= 0) {
            static constexpr LRESULT hits[] = {HTMINBUTTON, HTMAXBUTTON, HTCLOSE};
            return hits[button];
        }
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK AppCaptionDragForTest(HWND hwnd, UINT msg, WPARAM wp,
                                             LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_NCHITTEST) {
        const RECT frame = CaptionFrameOf(hwnd);
        const POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        const int halfHeight = GetSystemMetricsForDpi(SM_CYSIZE, WindowDpi(hwnd)) / 2;
        if (PtInRect(&frame, point) && point.y >= frame.top + halfHeight &&
            point.y < frame.top + halfHeight * 2 &&
            point.x < frame.left + (frame.right - frame.left) / 2) {
            return HTCAPTION;
        }
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void TestCaptionPressMessages() {
    HWND owner = CreateTestWindow(L"Hypr primary button timer", false, 120, 120);
    if (!owner || !MakeFrameless(owner, false)) {
        CHECK(false, "create the primary button timer test owner");
        if (owner) DestroyWindow(owner);
        return;
    }

    const HINSTANCE module = RegisterCaptionPanelClass();
    HWND window = module ? CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        kCaptionPanelClass, L"", WS_POPUP, 0, 0, 1, 1, owner, nullptr, module, nullptr) : nullptr;
    if (window) {
        const auto panel = std::make_shared<CaptionPanel>(owner, window, nullptr,
            FramelessWindowId(owner), CaptionPanelLayout{});
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(
            new std::shared_ptr<CaptionPanel>(panel)));
        g_captionPanel = panel.get();
        panel->pressed = WindowAction::Close;
        panel->updating = true;  // leave layout and painting outside this input test
        const POINT cursor{};
        const POINT* previousCursor = std::exchange(g_testDragCursor, &cursor);
        g_testSwapButtons = g_testPhysicalPrimaryDown = true;
        SendMessageW(window, WM_TIMER, kCaptionPanelTimer, 0);
        CHECK(panel->pressed == WindowAction::Close,
              "panel retains a press while the swapped primary button is held");
        g_testPhysicalPrimaryDown = false;
        SendMessageW(window, WM_TIMER, kCaptionPanelTimer, 0);
        CHECK(panel->pressed == WindowAction::Close,
              "a timer cannot cancel a press before the window receives button-up");
        SendMessageW(window, WM_MOUSEMOVE, 0, 0);
        CHECK(panel->pressed == WindowAction::None,
              "logical mouse input without the primary button can cancel a stale press");
        g_testSwapButtons = false;
        g_testDragCursor = previousCursor;
        DestroyWindow(window);
    } else {
        CHECK(false, "create a caption panel for the swapped primary button test");
    }
    RestoreFrame(owner);
    DestroyWindow(owner);
}

static void TestCaptionPanel() {
    TestCaptionPressMessages();
    printf("\n== caption buttons on hover ==\n");
    constexpr PCWSTR widthKey = L"titleBar.captionPanelOptions.revealWidth";
    g_testIntSettings[widthKey] = 56;
    CHECK(ReadCaptionPanelRevealWidth() == 56, "the reveal width accepts a saved number");
    g_testIntSettings[widthKey] = 0;
    CHECK(ReadCaptionPanelRevealWidth() == 0, "numeric zero uses the width of the buttons");
    g_testIntSettings.erase(widthKey);
    g_testStringSettings[widthKey] = L" 40 ";
    CHECK(ReadCaptionPanelRevealWidth() == 40, "a previously saved text width still works");
    g_testStringSettings[widthKey] = L"";
    CHECK(ReadCaptionPanelRevealWidth() == 0, "a previously blank width stays automatic");
    g_testStringSettings[widthKey] = L"-10";
    CHECK(ReadCaptionPanelRevealWidth() == 0, "a negative legacy width stays automatic");
    g_testStringSettings[widthKey] = L"40px";
    CHECK(ReadCaptionPanelRevealWidth() == 0, "an invalid legacy width stays automatic");
    g_testStringSettings.erase(widthKey);
    CaptionPanelFade fade;
    fade.SetTarget(255, 100, 60);
    CHECK(fade.AlphaAt(100) == 0 && fade.AlphaAt(130) == 128 &&
              fade.AlphaAt(160) == 255, "fade-in reaches the target in 60 ms");
    fade.SetTarget(0, 130, 120);
    const BYTE fadingOut = fade.AlphaAt(190);
    fade.SetTarget(255, 190, 60);
    CHECK(fadingOut == 64 && fade.AlphaAt(190) == fadingOut &&
              fade.AlphaAt(250) == 255, "re-entering during fade-out continues smoothly");
    fade.SetTarget(0, 250, 0);
    CHECK(fade.AlphaAt(250) == 0, "zero duration changes opacity immediately");
    g_settings.captionPanelRevealHeight = 8;
    g_settings.captionPanelRevealWidth = 0;
    const RECT frame{-600, -320, 0, 240};
    const auto layout96 = MakeCaptionPanelLayout(frame, 96);
    const auto layout144 = MakeCaptionPanelLayout(frame, 144);
    CHECK(layout96.buttonWidth == GetSystemMetricsForDpi(SM_CXSIZE, 96) &&
              layout144.buttonWidth == GetSystemMetricsForDpi(SM_CXSIZE, 144) &&
              layout144.bounds.right == frame.right &&
              layout144.bounds.top == frame.top &&
              layout144.bounds.bottom > layout96.bounds.bottom,
          "system caption metrics scale with DPI and preserve the panel anchor");
    CHECK(layout96.reveal.bottom - frame.top == 8 &&
              layout96.reveal.left == layout96.bounds.left &&
              layout144.reveal.bottom - frame.top == 12,
          "the default reveal area is 8 px high and as wide as the buttons");
    g_settings.captionPanelRevealHeight = 0;
    g_settings.captionPanelRevealWidth = 0;
    const auto automatic = MakeCaptionPanelLayout(frame, 96);
    CHECK(EqualRect(&automatic.reveal, &automatic.bounds),
          "zero on both axes uses the full button area");
    g_settings.captionPanelRevealWidth = 40;
    const auto narrow = MakeCaptionPanelLayout(frame, 144);
    CHECK(narrow.reveal.right - narrow.reveal.left == 60 &&
              narrow.reveal.bottom == narrow.bounds.bottom,
          "an explicit width scales independently from the automatic height");
    g_settings.captionPanelRevealHeight = 8;
    g_settings.captionPanelRevealWidth = 0;

    HWND owner = CreateTestWindow(L"Hypr caption buttons", false, 120, 120);
    if (!owner) {
        CHECK(false, "create a native window for the hover panel");
        return;
    }
    g_testForegroundWindow = owner;
    g_settings.captionPanelFadeIn = 0;
    g_settings.captionPanelFadeOut = 0;
    auto pointer = [owner](int button, bool belowReveal = false) {
        const auto layout = GetCaptionPanelLayout(owner);
        return POINT{layout.bounds.left + button * layout.buttonWidth + layout.buttonWidth / 2,
                     belowReveal ? layout.bounds.bottom - 2 : layout.bounds.top + 2};
    };
    auto hover = [&](int button) {
        MSG mouse{};
        mouse.hwnd = owner;
        mouse.message = WM_NCMOUSEMOVE;
        mouse.pt = pointer(button);
        ProcessRetrievedMessage(&mouse);
    };
    auto click = [&](int button, bool timerBeforeRelease = false) {
        POINT point = pointer(button, true);
        const POINT screen = point;
        HWND hit = WindowFromPoint(point);
        const bool ownHit = g_captionPanel && hit == g_captionPanel->window;
        CHECK(ownHit, "Windows targets the panel below the reveal strip");
        if (!ownHit || !ScreenToClient(hit, &point)) {
            return;
        }
        const LPARAM client = MAKELPARAM(point.x, point.y);
        SendMessageW(hit, WM_LBUTTONDOWN, MK_LBUTTON, client);
        if (timerBeforeRelease) {
            const POINT* previousCursor = std::exchange(g_testDragCursor, &screen);
            SendMessageW(hit, WM_TIMER, kCaptionPanelTimer, 0);
            g_testDragCursor = previousCursor;
        }
        SendMessageW(hit, WM_LBUTTONUP, 0, client);
        Pump(80);
    };

    g_settings.captionPanelEnabled = false;
    hover(2);
    CHECK(!g_captionPanel, "the panel is off by default");
    g_settings.captionPanelEnabled = true;
    hover(2);
    CHECK(!g_captionPanel, "an ordinary window with a visible title bar cannot open the panel");
    MakeFrameless(owner, false);
    const POINT corner = pointer(2);
    const POINT covered = pointer(1);
    HWND obstruction = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"HyprlandWindowsTestWnd", L"", WS_POPUP, covered.x - 12, covered.y - 12, 24, 40,
        nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (obstruction) {
        ShowWindow(obstruction, SW_SHOWNOACTIVATE);
        g_testForegroundWindow = obstruction;
        hover(1);
        CHECK(WindowFromPoint(covered) == obstruction && !g_captionPanel,
              "a covered reveal area does not open the inactive window's panel");
        const HWND foreground = GetForegroundWindow();
        hover(2);
        CHECK(g_captionPanel && IsWindowVisible(g_captionPanel->window),
              "a visible reveal area opens the inactive window's panel");
        if (g_captionPanel) {
            const HWND panel = g_captionPanel->window;
            const HWND visual = g_captionPanel->visual;
            CHECK(GetForegroundWindow() == foreground &&
                      SendMessageW(panel, WM_MOUSEACTIVATE, (WPARAM)owner, 0) == MA_NOACTIVATE,
                  "hover and clicks on an inactive panel do not request activation");
            HWND above = visual;
            while (above && above != obstruction) {
                above = GetWindow(above, GW_HWNDPREV);
            }
            CHECK(above == obstruction &&
                      WindowFromPoint(pointer(1, true)) == obstruction &&
                      WindowFromPoint(pointer(2, true)) == panel,
                  "the inactive panel draws and takes clicks only on the exposed side");
            click(0, true);
            CHECK(IsIconic(owner) && !IsWindow(panel),
                  "the minimize button works on the inactive window when a timer precedes release");
            ShowWindow(owner, SW_RESTORE);
            DismissCaptionPanel(owner);
        }
        DestroyWindow(obstruction);
        g_testForegroundWindow = owner;
    } else {
        CHECK(false, "create an overlapping test window");
    }
    const auto reveal = GetCaptionPanelLayout(owner).reveal;
    OnCaptionPanelMouseMove(owner, {corner.x, reveal.bottom});
    CHECK(!g_captionPanel, "a pointer below the 8 px reveal strip does not open the panel");
    hover(0);
    CHECK(g_captionPanel && IsWindowVisible(g_captionPanel->window),
          "the default reveal strip also opens the panel over the minimize button");
    if (g_captionPanel) {
        HWND panel = g_captionPanel->window;
        const auto& surface = g_captionPanel->surface;
        CHECK(g_captionPanel->alpha == 255, "the panel fades to the full palette opacity");
        CHECK(surface.pixels && surface.pixels[0] == 0 &&
                  surface.pixels[surface.size.cx - 1] == 0 &&
                  surface.pixels[surface.size.cx * (surface.size.cy - 1)] == 0,
              "the pixels around the icons are fully transparent");
        HWND visual = g_captionPanel->visual;
        CHECK(GetWindow(panel, GW_OWNER) == owner &&
                  GetWindow(visual, GW_OWNER) == panel && IsWindowVisible(visual) &&
                  (GetWindowLongPtrW(panel, GWL_EXSTYLE) &
                   (WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW)) ==
                      (WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW),
              "owned panel stays out of Alt+Tab and the taskbar");
        const POINT blank{g_captionPanel->layout.bounds.left + 1,
                          g_captionPanel->layout.bounds.bottom - 2};
        CHECK(SendMessageW(panel, WM_MOUSEACTIVATE, (WPARAM)owner, 0) == MA_NOACTIVATE &&
                  WindowFromPoint(pointer(2)) == panel && WindowFromPoint(blank) == panel,
              "the entire visible panel receives input without taking focus");
        const auto lightNormal = RenderCaptionPanelPreview(
            *g_captionPanel, kCaptionPanelLight, "caption-panel-light.bmp", 243, 2);
        const auto darkNormal = RenderCaptionPanelPreview(
            *g_captionPanel, kCaptionPanelDark, "caption-panel-dark.bmp", 32, 2);
        OnCaptionPanelMouseMove(owner, pointer(2, true));
        const auto lightHover = RenderCaptionPanelPreview(
            *g_captionPanel, kCaptionPanelLight, "caption-panel-light-hover.bmp", 243, 2);
        const auto darkHover = RenderCaptionPanelPreview(
            *g_captionPanel, kCaptionPanelDark, "caption-panel-dark-hover.bmp", 32, 2);
        const DWORD coverage = darkHover.peak >> 24;
        CHECK(coverage > 0 && darkHover.peak == coverage * 0x01010101 &&
                  darkNormal.peak == ((coverage * 0x87 + 127) / 255) * 0x01010101,
              "the dark theme uses tertiary white and hovers in primary white");
        CHECK(lightNormal.peak == ((coverage * 0x72 + 127) / 255) << 24 &&
                  lightHover.peak == ((coverage * 0xE4 + 127) / 255) << 24,
              "the light theme uses tertiary black and hovers in primary black");
        CHECK(coverage > 0 && lightNormal.glyphPixels == lightHover.glyphPixels &&
                  darkNormal.glyphPixels == darkHover.glyphPixels,
              "hover changes the glyph color without changing its size");
        BOOL immersive = FALSE;
        const HRESULT lightFrame = DwmSetWindowAttribute(
            owner, DWMWA_USE_IMMERSIVE_DARK_MODE, &immersive, sizeof(immersive));
        CHECK(SUCCEEDED(lightFrame) && GetCaptionPanelPalette(owner).normal.opacity == 0x72,
              "a window with a light caption uses the light palette");
        immersive = TRUE;
        const HRESULT appFrame = DwmSetWindowAttribute(
            owner, DWMWA_USE_IMMERSIVE_DARK_MODE, &immersive, sizeof(immersive));
        DWORD appsUseLightTheme = 1;
        DWORD size = sizeof(appsUseLightTheme);
        RegGetValueW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &appsUseLightTheme, &size);
        CHECK(SUCCEEDED(appFrame) && GetCaptionPanelPalette(owner).normal.opacity ==
                  (appsUseLightTheme ? 0x72 : 0x87),
              "an immersive caption follows the Windows app theme");
        g_testHighContrast = true;
        const auto contrastPalette = GetCaptionPanelPalette(owner);
        const auto contrast = RenderCaptionPanelPreview(
            *g_captionPanel, contrastPalette, "caption-panel-contrast.bmp", 243, 2);
        g_testHighContrast = false;
        CHECK(contrastPalette.normal.color == GetSysColor(COLOR_WINDOWTEXT) &&
                  contrastPalette.hover.color == GetSysColor(COLOR_HOTLIGHT) &&
                  (contrast.peak >> 24) == coverage,
              "high contrast uses system colors ahead of the per-window dark theme");
        hover(0);
        CHECK(IsWindow(panel) && g_captionPanel->hot == 0,
              "moving from the corner across the buttons keeps the panel open");
        // The menu might still show the state from when last opened on a
        // normal window, even after the system has maximized the window.
        const HMENU menu = GetSystemMenu(owner, FALSE);
        const UINT oldRestore = EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | MF_GRAYED);
        click(1);
        CHECK(IsZoomed(owner), "middle button maximizes the owner");
        CHECK(!IsSystemCommandEnabled(owner, SC_RESTORE),
              "the fixture retains a stale normal-window Restore menu state");
        const auto maximizedLayout = GetCaptionPanelLayout(owner);
        const int rightmost = static_cast<int>(std::bitset<ARRAYSIZE(kCaptionPanelActions)>(
            maximizedLayout.buttons).count()) - 1;
        if (rightmost >= 0) hover(rightmost);
        if (g_captionPanel) {
            const auto layout = g_captionPanel->layout;
            MONITORINFO monitor{sizeof(monitor)};
            CHECK(GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST),
                                 &monitor) &&
                      layout.bounds.right == monitor.rcWork.right &&
                      layout.bounds.top == monitor.rcWork.top,
                  "maximized panel aligns with the visible work area");
            const bool canRestore = CaptionPanelActionAt(layout, 1) == WindowAction::ToggleMaximize;
            CHECK(canRestore, "the Restore button remains available with a stale menu state");
            if (canRestore) {
                click(1);
                CHECK(!IsZoomed(owner), "middle button restores the owner");
            }
        } else {
            CHECK(false, "open the panel while the owner is maximized");
        }
        if (IsZoomed(owner)) ShowWindow(owner, SW_RESTORE);
        EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | (oldRestore & (MF_DISABLED | MF_GRAYED)));
    }

    hover(2);
    if (g_captionPanel) {
        HWND panel = g_captionPanel->window;
        click(0);
        CHECK(IsIconic(owner) && !IsWindow(panel), "minimize hides the panel");
    } else {
        CHECK(false, "open the panel to test minimize");
    }
    ShowWindow(owner, SW_RESTORE);
    hover(2);
    if (g_captionPanel) {
        HWND panel = g_captionPanel->window;
        const auto rect = g_captionPanel->layout.bounds;
        OnCaptionPanelMouseMove(owner, {rect.left - 1, rect.bottom + 1});
        CHECK(!IsWindow(panel) && WindowFromPoint(pointer(2, true)) == owner,
              "an instant fade-out removes the panel from hit testing");
    }
    hover(2);
    SendMessageW(owner, WM_NCACTIVATE, FALSE, 0);
    CHECK(g_captionPanel, "a hovered panel stays visible when its owner loses activation");
    hover(2);
    RestoreFrame(owner);
    CHECK(!g_captionPanel, "restoring the title bar removes the panel");
    MakeFrameless(owner, false);
    RECT ownerBounds{};
    GetWindowRect(owner, &ownerBounds);
    if (SetWindowSubclass(owner, UseNativeCaptionForTest, 9, 0)) {
        RefreshFrame(owner);
        CHECK(IsFrameless(owner) && ClientRectOnScreen(owner).top > ownerBounds.top,
              "the fixture can expose a native title bar while the frame is still tracked");
        hover(2);
        CHECK(!g_captionPanel, "a tracked frame with a visible native title bar cannot open the panel");
        DismissCaptionPanel(owner);
        RemoveWindowSubclass(owner, UseNativeCaptionForTest, 9);
        RefreshFrame(owner);
    } else {
        CHECK(false, "restore native caption geometry without changing the mod's state");
    }
    hover(2);
    HWND framedCover = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        L"HyprlandWindowsTestWnd", L"Framed cover", WS_OVERLAPPEDWINDOW,
        ownerBounds.left, ownerBounds.top, ownerBounds.right - ownerBounds.left,
        ownerBounds.bottom - ownerBounds.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (framedCover && g_captionPanel) {
        const HWND input = g_captionPanel->window;
        const POINT at = pointer(2, true);
        CHECK(SetWindowPos(framedCover, input, 0, 0, 0, 0,
                           SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW) &&
                  GetWindow(owner, GW_HWNDPREV) == framedCover &&
                  !IsFrameless(framedCover),
              "a titled window can enter the z-order between a frame and its open panel");
        OnCaptionPanelMouseMove(owner, at);
        CHECK(WindowFromPoint(at) == framedCover,
              "an already open panel cannot overlap a window with its own title bar");
        DismissCaptionPanel(owner);
    } else {
        CHECK(false, "create a titled obstruction for an already open panel");
    }
    if (framedCover) {
        DestroyWindow(framedCover);
    }
    hover(2);
    if (g_captionPanel && SetWindowSubclass(owner, AppCaptionButtonsForTest, 10, 0)) {
        const POINT point = pointer(2, true);
        CHECK(point.y >= ClientRectOnScreen(owner).top &&
                  SendMessageW(owner, WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y)) == HTCLOSE,
              "the frameless client can still expose its own caption buttons");
        UpdateCaptionPanel(*g_captionPanel, point, GetTickCount() + 300);
        CHECK(!g_captionPanel, "a visible panel closes when the app supplies caption buttons");
        DismissCaptionPanel(owner);
        hover(2);
        CHECK(!g_captionPanel, "an app with working caption buttons cannot open a duplicate panel");
        DismissCaptionPanel(owner);
        RemoveWindowSubclass(owner, AppCaptionButtonsForTest, 10);
    } else {
        CHECK(false, "switch the app to its own title-bar controls while the panel is visible");
    }
    InvalidateCaptionHit(owner);
    hover(2);
    if (g_captionPanel && SetWindowSubclass(owner, AppCaptionDragForTest, 11, 0)) {
        const POINT point = pointer(2, true);
        CHECK(SendMessageW(owner, WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y)) == HTCLIENT,
              "the app's preserved drag region can leave the button area entirely client-owned");
        UpdateCaptionPanel(*g_captionPanel, point, GetTickCount() + 300);
        CHECK(!g_captionPanel, "the panel closes when the app adds its own drag region");
        DismissCaptionPanel(owner);
        hover(2);
        CHECK(!g_captionPanel, "the app's own drag region suppresses the panel");
        DismissCaptionPanel(owner);
        RemoveWindowSubclass(owner, AppCaptionDragForTest, 11);
        InvalidateCaptionHit(owner);
        hover(2);
        CHECK(g_captionPanel, "the panel can return when the app removes its drag region");
        DismissCaptionPanel(owner);
    } else {
        CHECK(false, "switch the app to its own drag region while the panel is visible");
    }
    const auto childLayout = GetCaptionPanelLayout(owner);
    const auto clientBounds = ClientRectOnScreen(owner);
    HWND captionChild = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        childLayout.bounds.left - clientBounds.left, childLayout.bounds.top - clientBounds.top,
        childLayout.bounds.right - childLayout.bounds.left,
        childLayout.bounds.bottom - childLayout.bounds.top, owner, nullptr,
        GetModuleHandleW(nullptr), nullptr);
    if (captionChild && SetWindowSubclass(captionChild, AppCaptionButtonsForTest, 10,
                                          reinterpret_cast<DWORD_PTR>(owner))) {
        const POINT at = pointer(2, true);
        const LPARAM point = MAKELPARAM(at.x, at.y);
        CHECK(SendMessageW(owner, WM_NCHITTEST, 0, point) != HTCLOSE &&
                  SendMessageW(captionChild, WM_NCHITTEST, 0, point) == HTCLOSE,
              "a child can handle caption buttons below a transparent reveal strip");
        hover(2);
        CHECK(!g_captionPanel, "caption buttons handled by a child also suppress the overlay");
        DismissCaptionPanel(owner);
    } else {
        CHECK(false, "create a child window for the application's caption buttons");
    }
    if (captionChild) {
        DestroyWindow(captionChild);
    }
    hover(2);
    if (g_captionPanel) {
        HWND panel = g_captionPanel->window;
        click(2);
        CHECK(!IsWindow(owner) && !IsWindow(panel), "close dismisses the owner and its panel");
    } else {
        CHECK(false, "open the panel to test close");
    }
    if (IsWindow(owner)) {
        DestroyWindow(owner);
    }
    HWND unloadOwner = CreateTestWindow(L"Hypr caption unload", false, 120, 120);
    if (unloadOwner) {
        g_testForegroundWindow = unloadOwner;
        MakeFrameless(unloadOwner, false);
        const auto layout = GetCaptionPanelLayout(unloadOwner);
        const POINT at{layout.bounds.right - layout.buttonWidth / 2,
                       layout.bounds.top + 2};
        OnCaptionPanelMouseMove(unloadOwner, at);
        if (g_captionPanel) {
            HWND panel = g_captionPanel->window;
            Wh_ModBeforeUninit();
            CHECK(!IsWindow(panel) && !IsFrameless(unloadOwner),
                  "unloading removes the live panel and restores the title bar");
        } else {
            CHECK(false, "open the panel to test unloading");
        }
        DestroyWindow(unloadOwner);
    }
    g_testForegroundWindow = nullptr;
    g_settings.captionPanelEnabled = false;
    g_settings.captionPanelFadeIn = 60;
    g_settings.captionPanelFadeOut = 120;
    UnregisterCaptionPanelClass();
}

static void CheckNativeDragSnap(HWND hwnd, POINT grab) {
    RECT proposed{};
    GetWindowRect(hwnd, &proposed);
    OffsetRect(&proposed, 32, 0);
    {
        std::lock_guard lock(g_snapMutex);
        auto it = g_snaps.find(hwnd);
        CHECK(it != g_snaps.end(), "native movement starts the shared magnetic edges");
        if (it == g_snaps.end()) {
            return;
        }
        auto& state = it->second;
        const RECT frame = WindowToFrame(proposed, state.inset);
        state.windows = {{frame.right + 4, frame.top, frame.right + 180, frame.bottom}};
        state.monitors.clear();
    }
    const POINT cursor{grab.x + 32, grab.y};
    g_testDragCursor = &cursor;
    g_testSnapKey = g_settings.snapModifierVk;
    auto moved = [&](bool pressed) {
        RECT result = proposed;
        g_testSnapKeyDown = pressed;
        SendMessageW(hwnd, WM_MOVING, 0, reinterpret_cast<LPARAM>(&result));
        return result;
    };
    const RECT released = moved(false);
    const RECT held = moved(true);
    const RECT releasedAgain = moved(false);
    const bool scaled = ScaleDraggedWindow(hwnd, 1.1);
    g_testDragCursor = nullptr;
    RECT snapped = proposed;
    OffsetRect(&snapped, 4, 0);
    CHECK(EqualRect(&released, &proposed) && EqualRect(&held, &snapped) &&
              EqualRect(&releasedAgain, &proposed),
          "the configured key controls shared snapping during native movement");
    CHECK(!scaled, "native caption snapping leaves wheel scaling to modifier drags");
}

static void WaitForNativeDragFade(HWND hwnd) {
    // The installed mod can react to the same messages with its own fade time.
    const DWORD start = GetTickCount();
    do {
        Pump(20);
    } while ((IsDragFading(hwnd) ||
              (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED)) &&
             GetTickCount() - start < 2200);
}

static LRESULT CALLBACK ObserveTitleBarMove(HWND hwnd, UINT message, WPARAM wp,
                                           LPARAM lp, UINT_PTR, DWORD_PTR data) {
    if (message == WM_SYSCOMMAND &&
        ((wp & 0xFFF0) == SC_MOVE || (wp & 0xFFF0) == SC_SIZE)) {
        *reinterpret_cast<WPARAM*>(data) = wp;
        return 0;
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static void TestTitleBarDragFade() {
    printf("\n== native title bar translucency ==\n");
    HWND hwnd = CreateTestWindow(L"Hypr title bar fade test", false, 120, 120);
    if (!hwnd) {
        CHECK(false, "create the title bar test window");
        return;
    }
    auto configure = [](bool enabled, PCWSTR mode) {
        g_testIntSettings[L"drag.fadeTitleBar"] = enabled;
        g_testIntSettings[L"drag.fadeOut"] = 1;
        g_testStringSettings[L"drag.translucency"] = mode;
        g_testStringSettings[L"snap.mode"] = L"windows";
        g_testStringSettings[L"snap.modifier"] = L"ctrl";
        g_testStringSettings[L"snap.modifierWhen"] = L"hold";
        LoadSettings();
        InstallMessageHooks();
    };
    auto button = [hwnd](UINT message, WPARAM part) {
        MSG click{};
        click.hwnd = hwnd;
        click.message = message;
        click.wParam = part;
        ProcessRetrievedMessage(&click);
    };
    auto move = [hwnd] {
        RECT bounds{};
        GetWindowRect(hwnd, &bounds);
        SendMessageW(hwnd, WM_MOVING, 0, reinterpret_cast<LPARAM>(&bounds));
    };
    WPARAM lastSystemCommand = 0;
    if (!SetWindowSubclass(hwnd, ObserveTitleBarMove, 1,
                           reinterpret_cast<DWORD_PTR>(&lastSystemCommand))) {
        CHECK(false, "observe move commands in the test window");
        DestroyWindow(hwnd);
        return;
    }
    const WPARAM mouseMove = SC_MOVE | HTCAPTION;
    auto enter = [hwnd] {
        SendMessageW(hwnd, WM_ENTERSIZEMOVE, 0, 0);
    };
    auto command = [hwnd](WPARAM kind) {
        SendMessageW(hwnd, WM_SYSCOMMAND, kind, 0);
    };
    auto finish = [hwnd] {
        SendMessageW(hwnd, WM_EXITSIZEMOVE, 0, 0);
        WaitForNativeDragFade(hwnd);
    };

    configure(false, L"move");
    command(mouseMove);
    enter();
    move();
    CHECK(!IsDragFading(hwnd) && !IsSnapping(hwnd), "title bar drag effects are off by default");
    finish();

    configure(true, L"move");
    move();
    CHECK(!IsDragFading(hwnd), "a move without a mouse move command does not fade");
    command(SC_SIZE);
    move();
    CHECK(!IsDragFading(hwnd), "a resize edge does not activate title bar translucency");
    RECT client = ClientRectOnScreen(hwnd);
    LPARAM captionPoint = MAKELPARAM((client.left + client.right) / 2, client.top - 4);
    SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, captionPoint);
    CHECK(lastSystemCommand == mouseMove, "the native caption generates a mouse move command");
    enter();
    CHECK(!IsDragFading(hwnd), "the move command by itself does not fade");
    CheckNativeDragSnap(hwnd, {GET_X_LPARAM(captionPoint), GET_Y_LPARAM(captionPoint)});
    move();
    CHECK(IsDragFading(hwnd), "moving by the title bar starts the shared drag fade");
    finish();
    CHECK(!IsDragFading(hwnd) &&
              !(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED),
          "the original opacity is restored after title bar movement");
    CHECK(!IsSnapping(hwnd), "ending a native move removes the shared snap state");

    const POINT pointer{GET_X_LPARAM(captionPoint), GET_Y_LPARAM(captionPoint)};
    g_testDragCursor = &pointer;
    command(mouseMove);
    button(WM_NCLBUTTONUP, HTCAPTION);
    move();
    CHECK(!IsDragFading(hwnd), "a released title bar click does not arm another move");

    configure(true, L"opaque");
    command(mouseMove);
    enter();
    move();
    CHECK(!IsDragFading(hwnd) && IsSnapping(hwnd),
          "turning global translucency off leaves title bar snapping enabled");
    finish();
    configure(true, L"move");
    g_testStringSettings[L"snap.mode"] = L"none";
    LoadSettings();
    command(mouseMove);
    enter();
    move();
    CHECK(IsDragFading(hwnd) && !IsSnapping(hwnd),
          "turning global snapping off leaves title bar translucency enabled");
    finish();

    configure(true, L"move");
    command(SC_MOVE);
    enter();
    move();
    CHECK(!IsDragFading(hwnd) && !IsSnapping(hwnd),
          "the system menu or keyboard move skips the title bar effects");
    finish();

    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE, style & ~WS_CAPTION);
    command(mouseMove);
    move();
    CHECK(IsDragFading(hwnd), "custom chrome can send the mouse move command directly");
    finish();
    PostMessageW(hwnd, WM_SYSCOMMAND, mouseMove, 0);
    Pump(0);
    move();
    CHECK(IsDragFading(hwnd), "custom chrome can also post the mouse move command");
    finish();
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);

    RequestFrameless(hwnd, kActionHide);
    Pump(100);
    CHECK(IsFrameless(hwnd), "the title bar test window can be made frameless");
    command(mouseMove);
    move();
    CHECK(!IsDragFading(hwnd), "title bar translucency requires a visible title bar");
    g_testAppOwnsCaption = true;
    command(mouseMove);
    move();
    CHECK(IsDragFading(hwnd), "an app-owned caption keeps the normal title bar effects");
    finish();
    g_testAppOwnsCaption = false;
    g_testDragCursor = nullptr;
    DestroyWindow(hwnd);
    g_testIntSettings.erase(L"drag.fadeTitleBar");
    g_testIntSettings.erase(L"drag.fadeOut");
    g_testStringSettings.erase(L"drag.translucency");
    g_testStringSettings.erase(L"snap.mode");
    g_testStringSettings.erase(L"snap.modifier");
    g_testStringSettings.erase(L"snap.modifierWhen");
    LoadSettings();
    InstallMessageHooks();
}

struct CaptionCommands {
    bool move = false;
    bool simulateMoveLoop = false;
    bool fadeAtMove = false;
    bool snapAtMove = false;
    bool checkSnap = false;
    bool menu = false;
    bool menuState = false;
    bool expectMinimize = true;
    bool disableNativeSizeWhileOpen = false;
    bool addCustomItemOnInit = false;
    bool selectCustomItem = false;
    bool removeCustomItemOnClose = false;
    bool queuedCustomSelection = false;
    bool removedCustomItem = false;
    int customCommands = 0;
    int menuInit = 0;
    int popupInit = 0;
    RECT menuRect{};
};

constexpr UINT_PTR kCaptionMenuTestTimer = 0x100;
constexpr UINT kDynamicSystemMenuTestItem = 0x1234;

static LRESULT CALLBACK ObserveCaptionCommands(HWND hwnd, UINT message,
                                               WPARAM wp, LPARAM lp,
                                               UINT_PTR, DWORD_PTR data) {
    auto& commands = *reinterpret_cast<CaptionCommands*>(data);
    if (message == WM_SYSCOMMAND && wp == kDynamicSystemMenuTestItem) {
        ++commands.customCommands;
        return 0;
    }
    if (message == WM_SYSCOMMAND && (wp & 0xFFF0) == SC_MOVE) {
        commands.move = true;
        if (commands.simulateMoveLoop) {
            SendMessageW(hwnd, WM_ENTERSIZEMOVE, 0, 0);
            commands.snapAtMove = IsSnapping(hwnd);
            if (commands.checkSnap) {
                CheckNativeDragSnap(hwnd, {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)});
            }
            RECT bounds{};
            GetWindowRect(hwnd, &bounds);
            SendMessageW(hwnd, WM_MOVING, 0, reinterpret_cast<LPARAM>(&bounds));
            commands.fadeAtMove = IsDragFading(hwnd);
            SendMessageW(hwnd, WM_EXITSIZEMOVE, 0, 0);
        }
        return 0;
    }
    if (message == WM_INITMENU || message == WM_INITMENUPOPUP) {
        const HMENU menu = GetSystemMenu(hwnd, FALSE);
        if (reinterpret_cast<HMENU>(wp) == menu) {
            if (message == WM_INITMENU) {
                ++commands.menuInit;
            } else {
                commands.menu = true;
                ++commands.popupInit;
                if (commands.addCustomItemOnInit) {
                    AppendMenuW(menu, MF_STRING, kDynamicSystemMenuTestItem, L"Dynamic item");
                }
            }
        }
    }
    if (commands.removeCustomItemOnClose && message == WM_UNINITMENUPOPUP &&
        reinterpret_cast<HMENU>(wp) == GetSystemMenu(hwnd, FALSE)) {
        commands.removedCustomItem = DeleteMenu(reinterpret_cast<HMENU>(wp),
                                                kDynamicSystemMenuTestItem, MF_BYCOMMAND);
    }
    if (message == WM_ENTERIDLE && wp == MSGF_MENU &&
        GetWindowRect(reinterpret_cast<HWND>(lp), &commands.menuRect)) {
        if (commands.selectCustomItem) {
            if (!commands.queuedCustomSelection) {
                commands.queuedCustomSelection = true;
                const HWND popup = reinterpret_cast<HWND>(lp);
                PostMessageW(popup, WM_KEYDOWN, VK_UP, 0);
                PostMessageW(popup, WM_KEYDOWN, VK_RETURN, 0);
            }
            return 0;
        }
        const HMENU original = GetSystemMenu(hwnd, FALSE);
        const HMENU menu = g_topEdgeMenu ? g_topEdgeMenu->display : original;
        const bool maximized = IsZoomed(hwnd);
        auto enabled = [](HMENU menu, UINT command) {
            const UINT state = GetMenuState(menu, command, MF_BYCOMMAND);
            return state != static_cast<UINT>(-1) && !(state & (MF_DISABLED | MF_GRAYED));
        };
        commands.menuState =
            enabled(menu, SC_RESTORE) == (maximized && enabled(original, SC_RESTORE)) &&
            enabled(menu, SC_MOVE) == (!maximized && enabled(original, SC_MOVE)) &&
            enabled(menu, SC_SIZE) == (!maximized && enabled(original, SC_SIZE)) &&
            enabled(menu, SC_MAXIMIZE) == (!maximized && enabled(original, SC_MAXIMIZE)) &&
            enabled(menu, SC_MINIMIZE) == commands.expectMinimize;
        if (commands.disableNativeSizeWhileOpen) {
            EnableMenuItem(original, SC_SIZE, MF_BYCOMMAND | MF_GRAYED);
        }
        EndMenu();
    }
    if (message == WM_TIMER && wp == kCaptionMenuTestTimer) {
        EndMenu();
        return 0;
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static void TestTopEdgeDrag() {
    printf("\n== top-edge dragging ==\n");
    auto hit = [](HWND hwnd, LONG x, LONG y) {
        return SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(x, y));
    };
    HWND hwnd = CreateTestWindow(L"Hypr top-edge test", false, 120, 120);
    auto settings = [](int resize, int drag, int height) {
        g_testIntSettings[L"titleBar.topEdgeResize"] = resize;
        g_testIntSettings[L"titleBar.topEdgeDrag"] = drag;
        g_testIntSettings[L"titleBar.topEdgeDragOptions.height"] = height;
        g_testIntSettings[L"titleBar.topEdgeDragOptions.systemMenu"] = 1;
        g_testIntSettings[L"titleBar.topEdgeDragOptions.doubleClick"] = 1;
        LoadSettings();
    };
    auto restoreSettings = [] {
        g_testIntSettings.erase(L"titleBar.topEdgeResize");
        g_testIntSettings.erase(L"titleBar.topEdgeDrag");
        g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.height");
        g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.systemMenu");
        g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.doubleClick");
        LoadSettings();
    };

    if (!hwnd) {
        CHECK(false, "create the top-edge test window");
        return;
    }
    RequestFrameless(hwnd, kActionHide);
    Pump(200);
    CHECK(IsFrameless(hwnd), "title bar is hidden");
    RECT rect{};
    GetWindowRect(hwnd, &rect);
    LONG middle = (rect.left + rect.right) / 2;
    int handle = ResizeHandleHeight(hwnd);
    const int baseHandle = GetSystemMetricsForDpi(SM_CYSIZEFRAME, 96) +
                           GetSystemMetricsForDpi(SM_CXPADDEDBORDER, 96);
    const int dragHeight = MulDiv(8, handle, baseHandle);
    const int split = (handle + 1) / 2;
    printf("  dpi=%u resize handle=%d drag height=%d\n",
           WindowDpi(hwnd), handle, dragHeight);

    settings(0, 0, 0);
    CHECK(hit(hwnd, middle, rect.top) == HTCLIENT, "both off leaves the top edge clickable");
    settings(1, 0, 0);
    CHECK(hit(hwnd, middle, rect.top + handle - 1) == HTTOP &&
          hit(hwnd, middle, rect.top + handle) == HTCLIENT,
          "resize only keeps the full system resize strip");
    settings(0, 1, 0);
    CHECK(hit(hwnd, middle, rect.top) == HTCAPTION &&
          hit(hwnd, middle, rect.top + dragHeight - 1) == HTCAPTION &&
          hit(hwnd, middle, rect.top + dragHeight) == HTCLIENT,
          "drag only uses the default 8 pixels scaled with the system resize strip");
    settings(1, 1, 8);
    CHECK(hit(hwnd, middle, rect.top + split - 1) == HTTOP &&
          hit(hwnd, middle, rect.top + split) == HTCAPTION &&
          hit(hwnd, middle, rect.top + split + dragHeight - 1) == HTCAPTION &&
          hit(hwnd, middle, rect.top + split + dragHeight) == HTCLIENT,
          "combined mode halves the resize strip and adds the full drag strip");
    CHECK(hit(hwnd, rect.left + 1, rect.top + split - 1) == HTTOPLEFT &&
          hit(hwnd, rect.right - 1, rect.top + split - 1) == HTTOPRIGHT,
          "combined mode keeps both resize corners");
    CHECK(hit(hwnd, rect.left + 1, rect.top + split) == HTLEFT &&
          hit(hwnd, rect.right - 1, rect.top + split) == HTRIGHT,
          "the drag strip leaves both side edges available");

    settings(0, 1, 12);
    const int customHeight = MulDiv(12, handle, baseHandle);
    CHECK(hit(hwnd, middle, rect.top + customHeight - 1) == HTCAPTION &&
          hit(hwnd, middle, rect.top + customHeight) == HTCLIENT,
          "the configured drag height sets the boundary");

    settings(1, 1, 8);
    auto caption = hit(hwnd, middle, rect.top + split);
    if (caption == HTCAPTION) {
        const LPARAM point = MAKELPARAM(middle, rect.top + split);
        CaptionCommands commands;
        const bool observing = SetWindowSubclass(
            hwnd, ObserveCaptionCommands, 1, reinterpret_cast<DWORD_PTR>(&commands));
        auto openMenu = [hwnd](LPARAM at) {
            SetTimer(hwnd, kCaptionMenuTestTimer, 1000, nullptr);
            SendMessageW(hwnd, WM_NCRBUTTONDOWN, HTCAPTION, at);
            SendMessageW(hwnd, WM_NCRBUTTONUP, HTCAPTION, at);
            KillTimer(hwnd, kCaptionMenuTestTimer);
        };
        if (observing) {
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, caption, point);
            CHECK(commands.move, "a native caption press starts the system move command");
            openMenu(point);
            CHECK(commands.menu, "right-clicking the drag strip opens the system menu");
            CHECK(commands.menuState, "the system menu uses the restored window's commands");
            const LONG menuEdge = GetSystemMetrics(SM_MENUDROPALIGNMENT)
                                     ? commands.menuRect.right
                                     : commands.menuRect.left;
            CHECK(!IsRectEmpty(&commands.menuRect) &&
                      std::abs(menuEdge - GET_X_LPARAM(point)) <= 4 &&
                      std::abs(commands.menuRect.top - GET_Y_LPARAM(point)) <= 4,
                  "window menu opens at the click (%ld,%ld), actual (%ld,%ld)",
                  (long)GET_X_LPARAM(point), (long)GET_Y_LPARAM(point),
                  menuEdge, commands.menuRect.top);

            HMENU systemMenu = GetSystemMenu(hwnd, FALSE);
            EnableMenuItem(systemMenu, SC_MINIMIZE, MF_BYCOMMAND | MF_GRAYED);
            commands = {};
            commands.expectMinimize = false;
            openMenu(point);
            CHECK(commands.menuState &&
                      (GetMenuState(systemMenu, SC_MINIMIZE, MF_BYCOMMAND) & MF_GRAYED),
                  "the top-edge menu respects a disabled command and retains the application's setting");
            EnableMenuItem(systemMenu, SC_MINIMIZE, MF_BYCOMMAND | MF_ENABLED);

            const int itemCount = GetMenuItemCount(systemMenu);
            commands = {};
            commands.addCustomItemOnInit = true;
            openMenu(point);
            CHECK(commands.menuInit == 1 && commands.popupInit == 1 &&
                      GetMenuItemCount(systemMenu) == itemCount + 1,
                  "a system menu that becomes custom receives one cycle of initialization");
            DeleteMenu(systemMenu, kDynamicSystemMenuTestItem, MF_BYCOMMAND);

            for (const bool removeOnClose : {false, true}) {
                commands = {};
                commands.addCustomItemOnInit = true;
                commands.selectCustomItem = true;
                commands.removeCustomItemOnClose = removeOnClose;
                openMenu(point);
                Pump(50);
                CHECK(commands.queuedCustomSelection && commands.customCommands == 1 &&
                          commands.removedCustomItem == removeOnClose,
                      "the selected application command is delivered once, removed on close=%d",
                      removeOnClose);
                DeleteMenu(systemMenu, kDynamicSystemMenuTestItem, MF_BYCOMMAND);
            }

            g_testIntSettings[L"titleBar.topEdgeDragOptions.height"] = 8;
            g_testIntSettings[L"titleBar.topEdgeDragOptions.systemMenu"] = 0;
            g_testIntSettings[L"titleBar.topEdgeDragOptions.doubleClick"] = 0;
            LoadSettings();
            commands = {};
            openMenu(point);
            CHECK(!commands.menu, "the top-edge switch disables the right-click menu");
            SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, caption, point);
            CHECK(!IsZoomed(hwnd), "the top-edge switch disables native double-click maximize");
            ShowWindow(hwnd, SW_RESTORE);

            commands.simulateMoveLoop = true;
            g_testStringSettings[L"snap.mode"] = L"windows";
            g_testStringSettings[L"snap.modifier"] = L"shift";
            g_testStringSettings[L"snap.modifierWhen"] = L"hold";
            LoadSettings();
            InstallMessageHooks();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, caption, point);
            CHECK(!commands.fadeAtMove && !commands.snapAtMove,
                  "top-edge drag effects are off by default");
            g_testIntSettings[L"titleBar.topEdgeDragOptions.translucency"] = 1;
            g_testIntSettings[L"drag.fadeOut"] = 1;
            g_testStringSettings[L"drag.translucency"] = L"opaque";
            LoadSettings();
            InstallMessageHooks();
            commands.checkSnap = true;
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, caption, point);
            CHECK(!commands.fadeAtMove && commands.snapAtMove && !IsSnapping(hwnd),
                  "top-edge snapping runs without translucency and is removed on release");
            commands.checkSnap = false;
            g_testStringSettings[L"drag.translucency"] = L"move";
            LoadSettings();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, caption, point);
            CHECK(commands.fadeAtMove, "top-edge movement uses the existing drag fade");
            WaitForNativeDragFade(hwnd);
            CHECK(!IsDragFading(hwnd) &&
                      !(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED),
                  "top-edge movement restores the original opacity");
            commands = {};
            g_testIntSettings[L"titleBar.topEdgeDragOptions.systemMenu"] = 1;
            g_testIntSettings[L"titleBar.topEdgeDragOptions.doubleClick"] = 1;
            g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.translucency");
            g_testIntSettings.erase(L"drag.fadeOut");
            g_testStringSettings.erase(L"drag.translucency");
            g_testStringSettings.erase(L"snap.mode");
            g_testStringSettings.erase(L"snap.modifier");
            g_testStringSettings.erase(L"snap.modifierWhen");
            LoadSettings();
            InstallMessageHooks();
        } else {
            CHECK(false, "observe the caption move and menu commands");
        }
        SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, caption,
                     point);
        CHECK(IsZoomed(hwnd), "a native caption double-click maximizes the window");
        RECT client = ClientRectOnScreen(hwnd);
        middle = (client.left + client.right) / 2;
        const LONG top = CaptionFrameOf(hwnd).top;
        caption = hit(hwnd, middle, top);
        CHECK(caption == HTCAPTION, "maximized windows can be dragged from the visible top");
        if (caption == HTCAPTION) {
            const LPARAM maxPoint = MAKELPARAM(middle, top);
            if (observing) {
                commands = {};
                commands.disableNativeSizeWhileOpen = true;
                openMenu(maxPoint);
                CHECK(commands.menu && commands.menuState,
                      "the system menu uses the maximized window's commands");
                HMENU original = GetSystemMenu(hwnd, FALSE);
                CHECK(GetMenuState(original, SC_SIZE, MF_BYCOMMAND) & MF_GRAYED,
                      "an application change during popup tracking is not rolled back");
                EnableMenuItem(original, SC_SIZE, MF_BYCOMMAND | MF_ENABLED);
                const UINT previous = GetMenuState(original, SC_RESTORE, MF_BYCOMMAND);
                EnableMenuItem(original, SC_RESTORE, MF_BYCOMMAND | MF_ENABLED);
                commands = {};
                openMenu(maxPoint);
                CHECK(commands.menu && commands.menuState &&
                          !(GetMenuState(original, SC_RESTORE, MF_BYCOMMAND) & MF_GRAYED),
                      "the maximized menu exposes Restore when the app allows it");
                EnableMenuItem(original, SC_RESTORE, MF_BYCOMMAND |
                               (previous & (MF_DISABLED | MF_GRAYED)));
            }
            SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, caption, maxPoint);
            CHECK(!IsZoomed(hwnd), "a native caption double-click restores the window");
        }
        if (observing) {
            RemoveWindowSubclass(hwnd, ObserveCaptionCommands, 1);
        }
        ShowWindow(hwnd, SW_RESTORE);
    }

    {
        const POINT pointer{(rect.left + rect.right) / 2, rect.top + split};
        g_testDragCursor = &pointer;
        HCURSOR arrow = LoadCursorW(nullptr, IDC_ARROW);
        HCURSOR move = LoadCursorW(nullptr, IDC_SIZEALL);
        HCURSOR previousCursor = SetCursor(arrow);
        const LPARAM cursorMessage = MAKELPARAM(HTCAPTION, WM_NCMOUSEMOVE);
        SendMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd),
                     cursorMessage);
        CHECK(GetCursor() == arrow, "the move cursor is off by default");
        g_testIntSettings[L"titleBar.topEdgeDragOptions.cursor"] = 1;
        LoadSettings();
        SendMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd),
                     cursorMessage);
        CHECK(GetCursor() == move, "the drag strip uses the system move cursor when enabled");
        g_testAppSetsCaptionCursor = true;
        SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCAPTION, MAKELPARAM(pointer.x, pointer.y));
        CHECK(GetCursor() == move, "the drag strip keeps its cursor after an application's mouse move");
        SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCAPTION, MAKELPARAM(pointer.x, pointer.y + 60));
        CHECK(GetCursor() == arrow, "the application's cursor is kept outside the drag strip");
        g_testAppOwnsCaption = true;
        CHECK(hit(hwnd, pointer.x, pointer.y) == HTCAPTION,
              "the app may still own a draggable caption inside the top-edge rectangle");
        SendMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd), cursorMessage);
        CHECK(GetCursor() == arrow, "an app-owned caption keeps its own cursor on WM_SETCURSOR");
        SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCAPTION, MAKELPARAM(pointer.x, pointer.y));
        CHECK(GetCursor() == arrow, "an app-owned caption keeps its own cursor after moving the mouse");
        g_testAppOwnsCaption = false;
        if (SetWindowSubclass(hwnd, AppCaptionButtonsForTest, 10, 0)) {
            CHECK(!g_settings.captionPanelEnabled && HasAppCaptionButtons(hwnd, GetTickCount(), true),
                  "caption controls can survive the frame change with the overlay disabled");
            CHECK(hit(hwnd, pointer.x, pointer.y) != HTCAPTION,
                  "caption controls preserve the app's upper edge even outside the button area");
            SendMessageW(hwnd, WM_NCMOUSEMOVE, HTCAPTION, MAKELPARAM(pointer.x, pointer.y));
            CHECK(GetCursor() == arrow, "a surviving caption keeps its cursor near the top edge");
            RemoveWindowSubclass(hwnd, AppCaptionButtonsForTest, 10);
            HasAppCaptionButtons(hwnd, GetTickCount(), true);
        } else {
            CHECK(false, "add app-owned caption buttons for the top-edge test");
        }
        if (SetWindowSubclass(hwnd, AppCaptionDragForTest, 11, 0)) {
            const POINT button{rect.right - 4 * handle, rect.top + split};
            g_testDragCursor = &button;
            CHECK(!HasAppCaptionButtons(hwnd, GetTickCount(), true) &&
                      HasAppCaptionControls(hwnd, GetTickCount(), true),
                  "the app exposes a drag area but keeps its caption buttons in the client");
            const auto buttonHit = hit(hwnd, button.x, button.y);
            CHECK(buttonHit == HTCLIENT, "the app's client-side caption button keeps client input");
            SetCursor(arrow);
            SendMessageW(hwnd, WM_SETCURSOR, reinterpret_cast<WPARAM>(hwnd),
                         MAKELPARAM(buttonHit, WM_MOUSEMOVE));
            CHECK(GetCursor() == arrow, "the move cursor does not cover the app's client-side button");
            CHECK(hit(hwnd, button.x, rect.top) == HTTOP, "the top resize edge still works");
            RemoveWindowSubclass(hwnd, AppCaptionDragForTest, 11);
            HasAppCaptionControls(hwnd, GetTickCount(), true);
        } else {
            CHECK(false, "add a caption with client-side buttons for the top-edge test");
        }
        g_testAppSetsCaptionCursor = false;
        SetCursor(previousCursor);
        g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.cursor");
        LoadSettings();
        g_testDragCursor = nullptr;
    }
    if (SetWindowSubclass(hwnd, UseNativeCaptionForTest, 12, 0)) {
        RefreshFrame(hwnd);
        CHECK(ClientRectOnScreen(hwnd).top > rect.top &&
                  hit(hwnd, (rect.left + rect.right) / 2, rect.top + split) == HTTOP,
              "a visible native caption keeps native hit testing while its frame is tracked");
        RemoveWindowSubclass(hwnd, UseNativeCaptionForTest, 12);
        RefreshFrame(hwnd);
    } else {
        CHECK(false, "restore a native frame for the top-edge test");
    }

    SetWindowLongPtrW(hwnd, GWL_STYLE,
                      GetWindowLongPtrW(hwnd, GWL_STYLE) & ~WS_THICKFRAME);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_FRAMECHANGED);
    RECT client = ClientRectOnScreen(hwnd);
    middle = (client.left + client.right) / 2;
    CHECK(hit(hwnd, middle, CaptionFrameOf(hwnd).top + 2) == HTCAPTION,
          "an unresizable window uses the drag strip from the top");
    DestroyWindow(hwnd);

    settings(1, 1, 64);
    g_settings.menuBarMode = MenuBarMode::KeepMenu;
    HWND menu = CreateTestWindow(L"Hypr top-edge menu test", true, 120, 120);
    if (menu) {
        RequestFrameless(menu, kActionHide);
        Pump(200);
        MENUBARINFO info{sizeof(info)};
        CHECK(GetMenuBarInfo(menu, OBJID_MENU, 1, &info) &&
              hit(menu, (info.rcBar.left + info.rcBar.right) / 2,
                  (info.rcBar.top + info.rcBar.bottom) / 2) == HTMENU,
              "the classic menu wins even when it intersects the drag strip");
        DestroyWindow(menu);
    } else {
        CHECK(false, "create the classic-menu test window");
    }
    restoreSettings();
}

static LRESULT CALLBACK AppOwnsTopHitForTest(HWND hwnd, UINT message, WPARAM wp,
                                            LPARAM lp, UINT_PTR, DWORD_PTR) {
    return message == WM_NCHITTEST ? HTCAPTION : DefSubclassProc(hwnd, message, wp, lp);
}

static LRESULT CALLBACK AppExtendsClientToTopForTest(HWND hwnd, UINT message, WPARAM wp,
                                                    LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (message != WM_NCCALCSIZE) {
        return DefSubclassProc(hwnd, message, wp, lp);
    }
    RECT* client = wp ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0]
                      : reinterpret_cast<RECT*>(lp);
    const LONG top = client->top;
    DefSubclassProc(hwnd, message, wp, lp);
    client->top = top;
    return 0;
}

static LRESULT CALLBACK ObserveHostedPress(HWND hwnd, UINT message, WPARAM wp, LPARAM lp,
                                           UINT_PTR, DWORD_PTR data) {
    if (message == WM_NCLBUTTONDOWN) {
        *reinterpret_cast<bool*>(data) = wp == HTCAPTION && GetKeyState(VK_LBUTTON) < 0;
        return 0;
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static void TestForeignThreadClient() {
    HWND owner = CreateTestWindow(L"Hypr fixed-size window with embedded content", false, 120, 120);
    if (!owner) {
        CHECK(false, "create a fixed-size window for the embedded client");
        return;
    }
    SetWindowLongPtrW(owner, GWL_STYLE, GetWindowLongPtrW(owner, GWL_STYLE) & ~WS_THICKFRAME);
    RefreshFrame(owner);
    RECT before{};
    GetClientRect(owner, &before);
    std::atomic<HWND> child{};
    std::atomic<bool> created{};
    std::atomic<bool> stop{};
    std::atomic<bool> checkInput{};
    std::atomic<int> inputResults{-1};
    POINT hovered{}, dragged{};
    std::thread embedded([&] {
        child = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY,
            0, 0, before.right, before.bottom, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
        created = true;
        while (!stop) {
            Pump(10);
            if (checkInput.exchange(false)) {
                OnCaptionPanelMouseMove(child, hovered);
                MSG press{child, WM_LBUTTONDOWN, MK_LBUTTON, 0, 0, dragged};
                const bool edge = ForwardHostedEdgeButton(&press, WM_NCLBUTTONDOWN);
                press.pt.y += 40;
                const bool body = ForwardHostedEdgeButton(&press, WM_NCLBUTTONDOWN);
                inputResults = (edge ? 1 : 0) | (body ? 2 : 0);
            }
        }
        if (child) DestroyWindow(child);
        child = nullptr;
    });
    for (int i = 0; i < 100 && !created; ++i) Pump(10);
    if (created && child) {
        g_settings.topEdgeDrag = true;
        g_settings.topEdgeResize = true;
        g_settings.captionPanelEnabled = true;
        g_settings.captionPanelRevealHeight = 8;
        g_settings.captionPanelFadeIn = 0;
        InstallMessageHooks();
        {
            std::lock_guard lock(g_messageHooksMutex);
            const auto hooks = g_messageHooks.find(GetWindowThreadProcessId(child, nullptr));
            CHECK(hooks != g_messageHooks.end() && hooks->second.getMessage,
                  "mod initialization finds a GUI thread hosting only a child");
        }
        CHECK(MakeFrameless(owner, false), "hide the embedded client's native title bar");
        RECT client{};
        GetClientRect(owner, &client);
        CHECK(EqualRect(&before, &client), "hiding keeps the embedded client's layout size");
        const auto frame = CaptionFrameOf(owner);
        const POINT drag{(frame.left + frame.right) / 2, frame.top + 2};
        const POINT reveal{frame.right - 12, frame.top + 2};
        CHECK(ClientRectOnScreen(owner).top == frame.top && WindowFromPoint(drag) == child &&
                  SendMessageW(owner, WM_NCHITTEST, 0, MAKELPARAM(drag.x, drag.y)) == HTCAPTION,
              "the drag band covers the embedded client without leaving a non-client row");
        CHECK(WindowFromPoint({drag.x, frame.top + 40}) == child,
              "the embedded child still receives ordinary client input");
        hovered = reveal;
        dragged = drag;
        const POINT* previousCursor = std::exchange(g_testDragCursor, &reveal);
        checkInput = true;
        for (int i = 0; i < 100 && inputResults < 0; ++i) Pump(10);
        Pump(20);
        g_testDragCursor = previousCursor;
        CHECK(inputResults == 1, "the owner accepts an embedded edge press and leaves the body alone");
        CHECK(g_captionPanel && g_captionPanel->owner == owner,
              "the owner can reveal its buttons over a foreign-thread client");

        BYTE original[256]{}, released[256]{};
        bool synchronizedPress = false;
        if (GetKeyboardState(original) &&
            SetWindowSubclass(owner, ObserveHostedPress, 18, reinterpret_cast<DWORD_PTR>(&synchronizedPress))) {
            std::copy(std::begin(original), std::end(original), std::begin(released));
            released[VK_LBUTTON] &= ~0x80;
            SetKeyboardState(released);
            g_testSwapButtons = g_testPhysicalPrimaryDown = true;
            SendMessageW(owner, g_msgEdgeInput, WM_NCLBUTTONDOWN, MAKELPARAM(drag.x, drag.y));
            g_testPhysicalPrimaryDown = false;
            ReleaseForcedLeftButton();
            CHECK(synchronizedPress && GetKeyState(VK_LBUTTON) >= 0,
                  "a hosted press starts with the owner's logical button down and releases it");
            g_testSwapButtons = false;
            SetKeyboardState(original);
            RemoveWindowSubclass(owner, ObserveHostedPress, 18);
        } else {
            CHECK(false, "observe synchronized button state on the hosted press");
        }
        RestoreFrame(owner);
        LoadSettings();
    } else {
        CHECK(false, "create client content on a separate thread");
    }
    stop = true;
    while (child) Pump(10);
    embedded.join();
    DestroyWindow(owner);
}

static void TestChildInTopEdge() {
    printf("\n== top edge with a custom full-client frame ==\n");
    HWND hwnd = CreateTestWindow(L"Hypr top edge toolbar", false, 120, 120);
    if (!hwnd) {
        CHECK(false, "create the toolbar test window");
        return;
    }
    CHECK(SetWindowSubclass(hwnd, AppExtendsClientToTopForTest, 12, 0),
          "the application extends its client to the top of the frame");
    RefreshFrame(hwnd);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_BAR_CLASSES};
    InitCommonControlsEx(&controls);
    auto toolbar = [hwnd] {
        return CreateWindowExW(0, TOOLBARCLASSNAMEW, L"",
            WS_CHILD | WS_VISIBLE | CCS_NOPARENTALIGN | CCS_NORESIZE,
            0, 0, 440, 40, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    };
    HWND child = toolbar();
    g_settings.topEdgeResize = true;
    g_settings.topEdgeDrag = true;
    g_settings.topEdgeDragHeight = 8;
    MakeFrameless(hwnd, false);
    RECT bounds{};
    GetWindowRect(hwnd, &bounds);
    const int resizeHeight = (ResizeHandleHeight(hwnd) + 1) / 2;
    const LONG x = bounds.left + 200;
    const POINT resize{x, bounds.top + resizeHeight - 1};
    const POINT move{x, bounds.top + resizeHeight + 1};
    const POINT command{x, bounds.top + resizeHeight + 14};
    CHECK(child && WindowFromPoint(resize) == hwnd && WindowFromPoint(move) == hwnd,
          "a same-thread toolbar defers the resize and drag strips to its frame");
    CHECK(WindowFromPoint(command) == child,
          "the toolbar still receives its ordinary client area");
    HWND edit = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"Edit", L"",
                                WS_CHILD | WS_VISIBLE, 0, 0, 440, 40,
                                hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (edit) {
        SetWindowPos(edit, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        OnWindowCreated(edit, WS_CHILD);
        CHECK(WindowFromPoint(resize) == edit && WindowFromPoint(move) == edit,
              "an ordinary child control keeps its input on both strips");
        HasAppCaptionButtons(hwnd, GetTickCount(), true);
        DestroyWindow(edit);
        std::lock_guard lock(g_windowsMutex);
        CHECK(!g_edgeChildren.contains(edit) && !g_windows.at(hwnd).captionProbes.buttons.known,
              "destroying a child without parent notification invalidates the caption scan");
    } else {
        CHECK(false, "create an interactive child without parent notification");
    }
    if (child) {
        DestroyWindow(child);
    }
    RECT client{};
    GetClientRect(hwnd, &client);
    HWND surface = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY,
        0, 0, client.right, client.bottom, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (surface) {
        OnWindowCreated(surface, WS_CHILD);
        const LPARAM edgePoint = MAKELPARAM(resize.x, resize.y);
        CHECK(SendMessageW(hwnd, WM_NCHITTEST, 0, edgePoint) == HTTOP &&
                  WindowFromPoint(resize) == hwnd,
              "a full-client surface lets the frame receive the top resize hit");
        CHECK(WindowFromPoint(move) == hwnd && WindowFromPoint(command) == surface,
              "a full-client surface yields the drag band and keeps ordinary client input");
        if (SetWindowSubclass(hwnd, AppOwnsTopHitForTest, 12, 0)) {
            CHECK(WindowFromPoint(resize) == surface,
                  "the surface keeps input if the frame returns its own drag hit");
            RemoveWindowSubclass(hwnd, AppOwnsTopHitForTest, 12);
        } else {
            CHECK(false, "give the top hit back to the application");
        }
        g_settings.topEdgeDrag = false;
        CHECK(WindowFromPoint(move) == hwnd,
              "resize alone uses the full resize strip above the client surface");
        g_settings.topEdgeResize = false;
        CHECK(WindowFromPoint(resize) == surface,
              "turning resize off restores input to the entire client surface");
        g_settings.topEdgeResize = true;
        g_settings.topEdgeDrag = true;
        DestroyWindow(surface);
    } else {
        CHECK(false, "create a native surface filling its owner");
    }
    child = toolbar();
    if (child) {
        OnWindowCreated(child, WS_CHILD);
        CHECK(WindowFromPoint(resize) == hwnd && WindowFromPoint(move) == hwnd,
              "a toolbar created after hiding the title bar also defers the edge");
        g_settings.topEdgeResize = false;
        g_settings.topEdgeDrag = false;
        CHECK(WindowFromPoint(move) == child, "disabling both features restores the toolbar area");
    } else {
        CHECK(false, "create a toolbar while the title bar is hidden");
    }
    RestoreFrame(hwnd);
    {
        std::lock_guard lock(g_windowsMutex);
        CHECK(!g_edgeChildren.contains(child),
              "restoring the title bar also releases the toolbar hit-test hook");
    }
    DestroyWindow(hwnd);
    LoadSettings();
}

static void TestReviewedWindowOwnership() {
    printf("\n== application window and input ownership ==\n");
    HWND hwnd = CreateTestWindow(L"Hypr window ownership", false, 220, 220);
    if (!hwnd) {
        CHECK(false, "create the window ownership fixture");
        return;
    }

    SetWindowLongPtrW(hwnd, GWL_STYLE, GetWindowLongPtrW(hwnd, GWL_STYLE) & ~WS_THICKFRAME);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RECT before{}, after{};
    GetWindowRect(hwnd, &before);
    const int savedStep = g_settings.wheelStep.exchange(10);
    ScaleWindow(hwnd, WHEEL_DELTA);
    g_settings.wheelStep = savedStep;
    GetWindowRect(hwnd, &after);
    CHECK(IsFrameWindow(hwnd) && !CanScale(hwnd) && EqualRect(&before, &after),
          "the wheel keeps a fixed window's bounds and leaves its input alone");

    const DWM_WINDOW_CORNER_PREFERENCE original = DWMWCP_ROUNDSMALL;
    const DWM_WINDOW_CORNER_PREFERENCE appUpdate = DWMWCP_ROUND;
    const auto setCorners = [hwnd](DWM_WINDOW_CORNER_PREFERENCE corners) {
        return SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                               &corners, sizeof(corners)));
    };
    const auto hasCorners = [hwnd](DWM_WINDOW_CORNER_PREFERENCE expected) {
        DWM_WINDOW_CORNER_PREFERENCE actual{};
        return SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                               &actual, sizeof(actual))) && actual == expected;
    };
    const int savedCorners = g_settings.corners.exchange(DWMWCP_DONOTROUND);
    CHECK(setCorners(original) && MakeFrameless(hwnd, false) && hasCorners(DWMWCP_DONOTROUND),
          "the mod can override the application's original corners");
    RestoreFrame(hwnd);
    CHECK(hasCorners(original), "revealing the title bar restores the original corners");

    CHECK(setCorners(original) && MakeFrameless(hwnd, false) && setCorners(appUpdate),
          "the application can update its corners after the mod's write");
    RestoreFrame(hwnd);
    CHECK(hasCorners(appUpdate), "restoring the frame keeps a later application update");

    CHECK(setCorners(original) && MakeFrameless(hwnd, false),
          "prepare a hidden title bar with mod-owned corners");
    g_settings.corners = DWMWCP_DEFAULT;
    ApplyCorners(hwnd);
    CHECK(hasCorners(original), "clearing the setting restores the original corners immediately");
    RestoreFrame(hwnd);
    g_settings.corners = savedCorners;
    DestroyWindow(hwnd);

    KBDLLHOOKSTRUCT altUp{};
    altUp.vkCode = VK_LMENU;
    for (UINT inserted : {0U, 1U, 2U, 3U}) {
        g_winMaskArmed = g_maskAlt = true;
        g_testSendInputResult = inserted;
        const LRESULT result = LowLevelKeyboardProc(HC_ACTION, WM_SYSKEYUP,
                                                    reinterpret_cast<LPARAM>(&altUp));
        CHECK(result == (inserted == 3 ? 1 : 0) && !g_winMaskArmed && !g_maskAlt,
              "mask consumes physical key-up only if all three events reach the input (%u)", inserted);
    }
    g_testSendInputResult = static_cast<UINT>(-1);
}

static LRESULT CALLBACK TestChildMenuHit(HWND hwnd, UINT message, WPARAM wp, LPARAM lp,
                                        UINT_PTR, DWORD_PTR) {
    return message == WM_NCHITTEST ? HTMENU : DefSubclassProc(hwnd, message, wp, lp);
}

static void TestReviewedWindowBehavior() {
    printf("\n== window behavior regressions ==\n");

    HANDLE workerReady = nullptr;
    HANDLE callerReady = CreateModReadyEvent(&workerReady);
    if (callerReady) CloseHandle(callerReady);
    CHECK(workerReady && SetEvent(workerReady),
          "the worker can signal readiness after the caller times out and closes its handle");
    if (workerReady) CloseHandle(workerReady);

    g_testIntSettings[L"titleBar.hideByDefault"] = 1;
    g_testStringSettings[L"titleBar.exclude[0]"] = L"";
    g_testStringSettings[L"titleBar.exclude[1]"] = ThisProgramName();
    LoadSettings();
    CHECK(!g_settings.hideByDefault, "a blank row does not hide a later exclusion");
    g_testIntSettings.erase(L"titleBar.hideByDefault");
    g_testStringSettings.erase(L"titleBar.exclude[0]");
    g_testStringSettings.erase(L"titleBar.exclude[1]");
    LoadSettings();

    g_testIntSettings[L"titleBar.topEdgeDragOptions.height"] = 0;
    g_testIntSettings[L"titleBar.topEdgeDragOptions.cursor"] = 1;
    g_testIntSettings[L"titleBar.topEdgeDragOptions.systemMenu"] = 0;
    g_testIntSettings[L"titleBar.topEdgeDragOptions.doubleClick"] = 0;
    g_testIntSettings[L"titleBar.topEdgeDragOptions.translucency"] = 1;
    LoadSettings();
    CHECK(g_settings.topEdgeDragHeight == kDefaultTopEdgeDragHeight &&
              g_settings.topEdgeDragCursor && !g_settings.topEdgeDragSystemMenu &&
              !g_settings.topEdgeDragDoubleClick && g_settings.topEdgeDragEffects,
          "an invalid height does not change the other saved top-edge options");
    g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.height");
    g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.cursor");
    g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.systemMenu");
    g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.doubleClick");
    g_testIntSettings.erase(L"titleBar.topEdgeDragOptions.translucency");
    LoadSettings();

    HWND owner = CreateTestWindow(L"Hypr caption action eligibility", false, 120, 120);
    if (!owner) {
        CHECK(false, "create the review caption test window");
        return;
    }
    g_settings.captionPanelEnabled = true;
    g_settings.captionPanelRevealHeight = 96;
    g_settings.captionPanelFadeIn = 0;
    g_settings.captionPanelFadeOut = 0;
    g_testForegroundWindow = owner;
    MakeFrameless(owner, false);
    const auto original = GetCaptionPanelLayout(owner);
    const POINT corner{original.bounds.right - original.buttonWidth / 2, original.bounds.top + 2};
    const POINT outside{corner.x, original.bounds.bottom + 5};
    const auto sendButton = [](HWND hwnd, UINT message, POINT point) {
        ScreenToClient(hwnd, &point);
        SendMessageW(hwnd, message, message == WM_LBUTTONDOWN ? MK_LBUTTON : 0,
                     MAKELPARAM(point.x, point.y));
    };
    OnCaptionPanelMouseMove(owner, corner);
    if (g_captionPanel && WindowFromPoint(outside) == owner) {
        HWND panel = g_captionPanel->window;
        sendButton(panel, WM_LBUTTONDOWN, corner);
        OnCaptionPanelMouseMove(owner, outside);
        const auto sendOwnerButton = [&](UINT message) {
            POINT client = outside;
            ScreenToClient(owner, &client);
            MSG input{owner, message, message == WM_LBUTTONDOWN ? MK_LBUTTON : 0U,
                      MAKELPARAM(client.x, client.y), GetTickCount(), outside};
            ProcessRetrievedMessage(&input);
            DispatchMessageW(&input);
        };
        if (GetCapture() == panel) {
            sendButton(panel, WM_LBUTTONUP, outside);
        } else {
            sendOwnerButton(WM_LBUTTONUP);
        }
        sendOwnerButton(WM_LBUTTONDOWN);
        OnCaptionPanelMouseMove(owner, corner);
        sendButton(panel, WM_LBUTTONUP, corner);
        MSG pending{};
        CHECK(!PeekMessageW(&pending, owner, g_msgDrag, g_msgDrag, PM_REMOVE),
              "release without a matching panel press cannot post Close");
    } else {
        CHECK(false, "open the caption panel and reach the owner outside the input rectangle");
    }
    HMENU menu = GetSystemMenu(owner, FALSE);
    CHECK(menu && EnableMenuItem(menu, SC_CLOSE, MF_BYCOMMAND | MF_GRAYED) != -1,
          "disable Close in the application's system menu");
    MSG close{owner, g_msgDrag, kDragAction, (LPARAM)WindowAction::Close};
    CHECK(!CanTakeAction(owner, WindowAction::Close) && !HandleDragRequest(&close),
          "disabled native Close is rejected before and during command dispatch");
    OnCaptionPanelMouseMove(owner, corner);
    RECT compact{};
    const bool hasCompactPanel = g_captionPanel && GetWindowRect(g_captionPanel->window, &compact);
    CHECK(hasCompactPanel && compact.right == original.bounds.right &&
              compact.right - compact.left == 2 * original.buttonWidth,
          "removing an unavailable button packs the two remaining buttons at the right");
    if (hasCompactPanel) {
        HWND panel = g_captionPanel->window;
        sendButton(panel, WM_LBUTTONDOWN, corner);
        sendButton(panel, WM_LBUTTONUP, corner);
        MSG pending{};
        const bool gotCommand = PeekMessageW(&pending, owner, g_msgDrag, g_msgDrag, PM_REMOVE);
        const bool queuedAction = pending.message == g_msgDrag && pending.wParam == kDragAction &&
                                  pending.lParam == (LPARAM)WindowAction::ToggleMaximize;
        const bool translatedAction =
            pending.message == WM_SYSCOMMAND && pending.wParam == SC_MAXIMIZE;
        CHECK(gotCommand && (queuedAction || translatedAction),
              "the rightmost visible button now maximizes");
    }
    EnableMenuItem(menu, SC_CLOSE, MF_BYCOMMAND | MF_ENABLED);
    OnCaptionPanelMouseMove(owner, corner);
    CHECK(g_captionPanel && GetWindowRect(g_captionPanel->window, &compact) &&
              EqualRect(&compact, &original.bounds),
          "the open panel shows Close again when the application re-enables it");
    EnableMenuItem(menu, SC_CLOSE, MF_BYCOMMAND | MF_GRAYED);
    EnableMenuItem(menu, SC_MINIMIZE, MF_BYCOMMAND | MF_GRAYED);
    EnableMenuItem(menu, SC_MAXIMIZE, MF_BYCOMMAND | MF_GRAYED);
    OnCaptionPanelMouseMove(owner, corner);
    CHECK(!g_captionPanel, "the panel is absent when every command is unavailable");
    DestroyWindow(owner);
    g_testForegroundWindow = nullptr;
    LoadSettings();

    owner = CreateTestWindow(L"Hypr fixed classic menu", true, 120, 120);
    if (!owner) {
        CHECK(false, "create a fixed window with a classic menu");
        return;
    }
    SetWindowLongPtrW(owner, GWL_STYLE, GetWindowLongPtrW(owner, GWL_STYLE) & ~WS_THICKFRAME);
    g_settings.menuBarMode = MenuBarMode::KeepMenu;
    MakeFrameless(owner, false);
    CHECK(IsFrameless(owner) && CanTakeAction(owner, WindowAction::Minimize) &&
              CanTakeAction(owner, WindowAction::ToggleTitleBar),
          "Keep menu preserves minimize and restoring the title bar on a fixed window");
    g_testStringSettings[L"titleBar.menuBar"] = L"hide";
    Wh_ModSettingsChanged();
    Pump(80);
    CHECK(IsFrameless(owner) &&
              (GetWindowLongPtrW(owner, GWL_STYLE) & WS_CAPTION) == WS_CAPTION,
          "changing classic menu mode updates the already hidden fixed window");
    g_testStringSettings[L"titleBar.menuBar"] = L"skip";
    Wh_ModSettingsChanged();
    Pump(80);
    CHECK(!IsFrameless(owner), "Skip restores an existing window with a classic menu");
    g_testStringSettings.erase(L"titleBar.menuBar");
    DestroyWindow(owner);
    LoadSettings();

    owner = CreateTestWindow(L"Hypr child owns menu hit", false, 120, 120);
    if (!owner) {
        CHECK(false, "create the owner of the custom child menu");
        return;
    }
    HWND child = CreateWindowExW(0, L"STATIC", L"", WS_VISIBLE | WS_CHILD, 0, 0,
                                 400, 30, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    const bool customHit = child && SetWindowSubclass(child, TestChildMenuHit, 19, 0);
    g_settings.topEdgeDrag = true;
    g_settings.topEdgeResize = true;
    MakeFrameless(owner, false);
    RECT outer{};
    GetWindowRect(owner, &outer);
    const LPARAM hitPoint = MAKELPARAM(outer.left + 200, outer.top + (ResizeHandleHeight(owner) + 1) / 2 + 1);
    CHECK(customHit && SendMessageW(child, WM_NCHITTEST, 0, hitPoint) == HTMENU,
          "the top strip preserves the child window's menu hit");
    DestroyWindow(owner);
    LoadSettings();
}

static void TestInputHostWindowProtection() {
    printf("\n== InputHost window procedure ownership ==\n");
    constexpr PCWSTR adapter = L"Microsoft.Windows.System.WindowsMessageDeliveryAdapter";
    const auto setAdapter = [](HWND hwnd) {
        return SetPropW(hwnd, adapter, reinterpret_cast<HANDLE>(1));
    };

    HWND protectedWindow = CreateTestWindow(L"InputHost owned window", false, 120, 120);
    if (!protectedWindow || !setAdapter(protectedWindow)) {
        CHECK(false, "create a window with an InputHost delivery adapter");
        if (protectedWindow) DestroyWindow(protectedWindow);
        return;
    }

    const auto procedure = GetWindowLongPtrW(protectedWindow, GWLP_WNDPROC);
    const auto style = GetWindowLongPtrW(protectedWindow, GWL_STYLE);
    const auto client = ClientRectOnScreen(protectedWindow);
    const bool automatic = g_settings.hideByDefault.exchange(true);
    CHECK(!CanAutomaticallyHide(protectedWindow), "automatic hiding skips InputHost windows");
    CHECK(!MakeFrameless(protectedWindow, false), "manual hiding skips InputHost windows");
    auto after = ClientRectOnScreen(protectedWindow);
    CHECK(!IsFrameless(protectedWindow) && !GetPropW(protectedWindow, kManagedFrameProperty) &&
          GetWindowLongPtrW(protectedWindow, GWL_STYLE) == style &&
          GetWindowLongPtrW(protectedWindow, GWLP_WNDPROC) == procedure &&
          EqualRect(&client, &after), "a refused frame change leaves the procedure and geometry intact");
    RestoreFrame(protectedWindow);
    g_settings.hideByDefault = automatic;

    InstallMessageHooks();
    CHECK(!CanRequestModifierDrag(protectedWindow),
          "the modifier leaves the original click with the InputHost window");

    const auto snap = g_settings.snap.exchange(SnapMode::Monitor);
    BeginDragSnap(protectedWindow, kDragMove, {170, 170}, DragSource::Caption);
    CHECK(GetWindowLongPtrW(protectedWindow, GWLP_WNDPROC) == procedure &&
          !g_snaps.contains(protectedWindow), "a caption move never subclasses InputHost for snap");
    EndDragSnap(protectedWindow);
    g_settings.snap = snap;

    const auto translucency = g_settings.dragTranslucency.exchange(DragTranslucency::Both);
    const int opacity = g_settings.dragOpacity.exchange(85);
    const auto exStyle = GetWindowLongPtrW(protectedWindow, GWL_EXSTYLE);
    BeginDragFade(protectedWindow, kDragMove);
    CHECK(!IsDragFading(protectedWindow) &&
          GetWindowLongPtrW(protectedWindow, GWLP_WNDPROC) == procedure &&
          GetWindowLongPtrW(protectedWindow, GWL_EXSTYLE) == exStyle,
          "a drag leaves InputHost's procedure and composition unchanged");
    EndDragFade(protectedWindow);
    g_settings.dragTranslucency = translucency;
    g_settings.dragOpacity = opacity;
    RemovePropW(protectedWindow, adapter);
    DestroyWindow(protectedWindow);

    HWND owner = CreateTestWindow(L"Ordinary owner of an InputHost child", false, 120, 120);
    HWND child = owner ? CreateWindowExW(0, L"STATIC", L"", WS_VISIBLE | WS_CHILD,
                                         0, 0, 400, 40, owner, nullptr,
                                         GetModuleHandleW(nullptr), nullptr) : nullptr;
    if (!child || !setAdapter(child)) {
        CHECK(false, "create an InputHost child under a normal window");
        if (owner) DestroyWindow(owner);
        return;
    }
    const auto childProcedure = GetWindowLongPtrW(child, GWLP_WNDPROC);
    CHECK(MakeFrameless(owner, false), "a normal owner can still hide its caption");
    CHECK(!g_edgeChildren.contains(child) &&
          GetWindowLongPtrW(child, GWLP_WNDPROC) == childProcedure,
          "the mod leaves an InputHost child's procedure intact");
    RemovePropW(child, adapter);
    DestroyWindow(owner);
}

static void TestFramelessGeometry(bool withMenu, MenuBarMode mode) {
    const char* modeName = mode == MenuBarMode::KeepMenu ? "keepMenu" : "hide";
    printf("\n== frameless geometry (%s%s) ==\n",
           withMenu ? "menu bar, mode=" : "no menu", withMenu ? modeName : "");
    std::string suffix = withMenu ? std::string("_menu_") + modeName : "";
    g_settings.menuBarMode = mode;
    bool keepMenu = withMenu && mode == MenuBarMode::KeepMenu;

    HWND hwnd = CreateTestWindow(withMenu ? L"Hypr test (menu)" : L"Hypr test",
                                 withMenu, 120, 120);
    Pump(400);

    RECT win0, cli0 = ClientRectOnScreen(hwnd);
    GetWindowRect(hwnd, &win0);
    LONG_PTR style0 = GetWindowLongPtrW(hwnd, GWL_STYLE);
    PrintRects("before", hwnd);
    UINT dpi = WindowDpi(hwnd);
    int handle = ResizeHandleHeight(hwnd);
    printf("  dpi=%u resize handle=%d caption+frame=%ld\n", dpi, handle,
           cli0.top - win0.top);
    CHECK(cli0.top > win0.top, "window has a title bar before hiding");
    CaptureWindow(hwnd, ("before" + suffix).c_str());

    // Hide via the same path the hotkey uses: a posted request handled by
    // the message hook on the window's thread.
    RequestFrameless(hwnd, kActionToggle);
    Pump(400);
    CHECK(IsFrameless(hwnd), "window is tracked as frameless");

    RECT win1, cli1 = ClientRectOnScreen(hwnd);
    GetWindowRect(hwnd, &win1);
    LONG_PTR style1 = GetWindowLongPtrW(hwnd, GWL_STYLE);
    PrintRects("hidden", hwnd);
    CHECK(win1.left == win0.left && win1.top == win0.top &&
              win1.right == win0.right && win1.bottom < win0.bottom,
          "the outer window loses height at its bottom edge");
    CHECK(cli1.left == cli0.left && cli1.right == cli0.right &&
              cli1.bottom - cli1.top == cli0.bottom - cli0.top,
          "the client keeps its width and height");

    long midX = (win1.left + win1.right) / 2;
    long menuHeight = 0;
    if (keepMenu) {
        MENUBARINFO mbi{sizeof(mbi)};
        GetMenuBarInfo(hwnd, OBJID_MENU, 0, &mbi);
        menuHeight = mbi.rcBar.bottom - mbi.rcBar.top;
        printf("  menu bar rect (%ld,%ld)-(%ld,%ld)\n", mbi.rcBar.left,
               mbi.rcBar.top, mbi.rcBar.right, mbi.rcBar.bottom);
        CHECK((style1 & WS_CAPTION) != WS_CAPTION, "keepMenu: WS_CAPTION removed");
        CHECK(menuHeight > 0, "keepMenu: menu bar still exists");
        CHECK(mbi.rcBar.top == win1.top + handle,
              "keepMenu: menu bar sits right below the frame strip (%ld vs %ld)",
              mbi.rcBar.top, win1.top + handle);
        RECT adjusted{};
        AdjustWindowRectExForDpi(&adjusted, (DWORD)style1, TRUE,
                                 (DWORD)GetWindowLongPtrW(hwnd, GWL_EXSTYLE),
                                 dpi);
        CHECK(cli1.top == win1.top - adjusted.top,
              "keepMenu: client starts below frame + menu bar (%ld vs %ld)",
              cli1.top, win1.top - adjusted.top);
        CHECK(cli1.top - win1.top <= cli0.top - win0.top - handle,
              "keepMenu: the title bar height is gone");
        LRESULT menuHit = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                       MAKELPARAM(midX, win1.top + handle + 5));
        CHECK(menuHit == HTMENU, "keepMenu: menu bar is HTMENU (%ld)",
              (long)menuHit);
        LRESULT stripHit = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                        MAKELPARAM(midX, win1.top + 2));
        CHECK(stripHit == HTTOP, "keepMenu: frame strip is HTTOP (%ld)",
              (long)stripHit);
    } else {
        CHECK(style1 == style0, "window styles untouched");
        CHECK(cli1.top == win1.top,
              "the client extends to the top without a visible input strip");
        LRESULT topHit = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                      MAKELPARAM(midX, win1.top + 2));
        LRESULT cornerL = SendMessageW(
            hwnd, WM_NCHITTEST, 0, MAKELPARAM(win1.left + handle + 2, win1.top + 2));
        LRESULT cornerR = SendMessageW(
            hwnd, WM_NCHITTEST, 0, MAKELPARAM(win1.right - handle - 2, win1.top + 2));
        LRESULT below = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                     MAKELPARAM(midX, win1.top + handle + 20));
        LRESULT menuBand = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                        MAKELPARAM(midX, win1.top + 60));
        CHECK(topHit == HTTOP, "top strip hit test is HTTOP (%ld)", (long)topHit);
        CHECK(cornerL == HTTOPLEFT, "top-left corner is HTTOPLEFT (%ld)",
              (long)cornerL);
        CHECK(cornerR == HTTOPRIGHT, "top-right corner is HTTOPRIGHT (%ld)",
              (long)cornerR);
        CHECK(below == HTCLIENT, "below the strip is HTCLIENT (%ld)", (long)below);
        CHECK(menuBand == HTCLIENT,
              "former caption/menu band is plain HTCLIENT (%ld)", (long)menuBand);
        g_settings.topEdgeResize = false;
        LRESULT topHitOff = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                         MAKELPARAM(midX, win1.top + 2));
        g_settings.topEdgeResize = true;
        CHECK(topHitOff == HTCLIENT,
              "top strip is HTCLIENT when topEdgeResize is off (%ld)",
              (long)topHitOff);
    }
    LRESULT leftEdge = SendMessageW(hwnd, WM_NCHITTEST, 0,
                                    MAKELPARAM(win1.left + 2, win1.top + 100));
    CHECK(leftEdge == HTLEFT, "left edge still resizes (%ld)", (long)leftEdge);

    CaptureWindow(hwnd, ("hidden" + suffix).c_str());

    // Maximize: the client must start at the work area, not above it.
    ShowWindow(hwnd, SW_MAXIMIZE);
    Pump(500);
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(mon, &mi);
    RECT winMax, cliMax = ClientRectOnScreen(hwnd);
    GetWindowRect(hwnd, &winMax);
    PrintRects("maximized", hwnd);
    printf("  work area (%ld,%ld)-(%ld,%ld)\n", mi.rcWork.left, mi.rcWork.top,
           mi.rcWork.right, mi.rcWork.bottom);
    CHECK(IsZoomed(hwnd), "window is maximized");
    RECT expectedClient = mi.rcWork;
    if (keepMenu) {
        MENUBARINFO mbi{sizeof(mbi)};
        GetMenuBarInfo(hwnd, OBJID_MENU, 0, &mbi);
        CHECK(mbi.rcBar.top == mi.rcWork.top,
              "maximized: menu bar starts at the work area top");
        // Frame strip is off-screen, so only the menu bar's NC height is left
        RECT adjusted{};
        AdjustWindowRectExForDpi(&adjusted,
                                 (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE),
                                 TRUE,
                                 (DWORD)GetWindowLongPtrW(hwnd, GWL_EXSTYLE),
                                 dpi);
        // KeepMenu delegates the entire layout to Windows. On a desktop
        // without a taskbar, the native maximized frame may cover the monitor.
        expectedClient = {winMax.left - adjusted.left, winMax.top - adjusted.top,
                          winMax.right - adjusted.right, winMax.bottom - adjusted.bottom};
    }
    CHECK(cliMax.top == expectedClient.top,
          "maximized: client top at work area top (+menu) (%ld vs %ld)",
          cliMax.top, expectedClient.top);
    CHECK(cliMax.left == expectedClient.left && cliMax.right == expectedClient.right &&
              cliMax.bottom == expectedClient.bottom,
          "maximized: other client edges match the expected frame layout");
    LRESULT maxHit = SendMessageW(
        hwnd, WM_NCHITTEST, 0,
        MAKELPARAM((mi.rcWork.left + mi.rcWork.right) / 2, mi.rcWork.top + 2));
    CHECK(maxHit == (keepMenu ? HTMENU : HTCLIENT),
          "maximized: top row hit test (%ld)", (long)maxHit);
    RECT shot{mi.rcWork.left, mi.rcMonitor.top,
              std::min(mi.rcWork.left + 500L, mi.rcWork.right),
              mi.rcWork.top + 160};
    CaptureScreen(shot, ("maximized" + suffix).c_str());

    ShowWindow(hwnd, SW_RESTORE);
    Pump(500);
    RECT cliRestored = ClientRectOnScreen(hwnd);
    RECT winRestored;
    GetWindowRect(hwnd, &winRestored);
    PrintRects("restored", hwnd);
    CHECK(EqualRect(&winRestored, &win1), "restored window keeps its compact rect");
    CHECK(cliRestored.top == cli1.top, "restored client top");

    // Show the title bar again.
    RequestFrameless(hwnd, kActionToggle);
    Pump(400);
    CHECK(!IsFrameless(hwnd), "window no longer tracked");
    RECT cli2 = ClientRectOnScreen(hwnd);
    PrintRects("shown", hwnd);
    CHECK(EqualRect(&cli2, &cli0), "client rect back to original");
    CHECK(GetWindowLongPtrW(hwnd, GWL_STYLE) == style0,
          "window style back to original");
    CaptureWindow(hwnd, ("shown" + suffix).c_str());

    // Hotkey path: plain key (no modifiers) so no real key state is needed.
    g_settings.hotkey = Hotkey{'H', false, false, false, false};
    MSG key{hwnd, WM_KEYDOWN, 'H', 1, 0, {0, 0}};
    ProcessRetrievedMessage(&key);
    CHECK(key.message == WM_NULL, "hotkey keydown is swallowed");
    MSG repeat{hwnd, WM_KEYDOWN, 'H', (LPARAM)(1 | (1 << 30)), 0, {0, 0}};
    ProcessRetrievedMessage(&repeat);
    CHECK(repeat.message == WM_NULL, "auto-repeat of a consumed shortcut stays consumed");
    MSG release{hwnd, WM_KEYUP, 'H', 0, 0, {0, 0}};
    ProcessRetrievedMessage(&release);
    CHECK(release.message == WM_NULL, "the release of the consumed shortcut stays consumed");
    MSG other{hwnd, WM_KEYDOWN, 'J', 1, 0, {0, 0}};
    ProcessRetrievedMessage(&other);
    CHECK(other.message == WM_KEYDOWN, "other key passes through");
    Pump(400);
    CHECK(IsFrameless(hwnd), "hotkey hid the title bar");
    RECT cli3 = ClientRectOnScreen(hwnd);
    CHECK(cli3.top == cli1.top, "hotkey: same geometry as before");

    // Unload path: synchronous restore of every tracked window.
    Wh_ModBeforeUninit();
    Pump(200);
    // Uninit is one-way for the mod, but the harness carries on afterwards.
    g_uninitializing = false;
    CHECK(!IsFrameless(hwnd), "BeforeUninit restored the window");
    RECT cli4 = ClientRectOnScreen(hwnd);
    CHECK(EqualRect(&cli4, &cli0), "BeforeUninit: original client rect");
    CHECK(GetWindowLongPtrW(hwnd, GWL_STYLE) == style0,
          "BeforeUninit: original style");

    DestroyWindow(hwnd);
    Pump(100);
}

// A hidden menu bar is drawn over the client area by nothing that paints the
// frame - a repaint, the window turning inactive and active, Alt showing the
// underlines - only while the keyboard is in it; and DWM keeps drawing what is
// left of the frame.
static void TestHiddenMenuBar() {
    printf("\n== hidden menu bar ==\n");
    g_settings.menuBarMode = MenuBarMode::Hide;
    HWND hwnd = CreateTestWindow(L"Hypr test (hidden menu)", true, 160, 160);
    Pump(400);
    RequestFrameless(hwnd, kActionToggle);
    Pump(400);
    CHECK(IsFrameless(hwnd), "window is frameless");

    MENUBARINFO bar{sizeof(bar)};
    GetMenuBarInfo(hwnd, OBJID_MENU, 0, &bar);
    RECT win, button;
    GetWindowRect(hwnd, &win);
    GetWindowRect(GetDlgItem(hwnd, 100), &button);
    printf("  menu bar (%ld,%ld)-(%ld,%ld), window top %ld\n", bar.rcBar.left,
           bar.rcBar.top, bar.rcBar.right, bar.rcBar.bottom, win.top);

    auto framePainted = [&]() {
        BOOL painted = FALSE;
        DwmGetWindowAttribute(hwnd, DWMWA_NCRENDERING_ENABLED, &painted,
                              sizeof(painted));
        return painted != FALSE;
    };
    // How many points across the bar's strip have something else than the
    // window's own background (or the child button that reaches into it).
    auto pointsDrawnOver = [&]() {
        HDC dc = GetWindowDC(hwnd);
        int drawn = 0;
        LONG rows[] = {bar.rcBar.top + 2, (bar.rcBar.top + bar.rcBar.bottom) / 2,
                       bar.rcBar.bottom - 1};
        for (int i = 1; i < 20; i++) {
            LONG x = bar.rcBar.left + (bar.rcBar.right - bar.rcBar.left) * i / 20;
            for (LONG y : rows) {
                POINT pt{x, y};
                if (PtInRect(&button, pt)) {
                    continue;
                }
                drawn += GetPixel(dc, x - win.left, y - win.top) !=
                         RGB(230, 240, 255);
            }
        }
        ReleaseDC(hwnd, dc);
        return drawn;
    };

    CHECK(framePainted(), "DWM still draws the frame");
    CHECK(pointsDrawnOver() == 0, "hidden: nothing over the client (%d)",
          pointsDrawnOver());

    RedrawWindow(hwnd, nullptr, nullptr,
                 RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
    CHECK(pointsDrawnOver() == 0, "frame repainted: nothing over the client (%d)",
          pointsDrawnOver());
    DrawMenuBar(hwnd);
    Pump(100);
    CHECK(pointsDrawnOver() == 0, "DrawMenuBar: nothing over the client (%d)",
          pointsDrawnOver());
    SendMessageW(hwnd, WM_NCACTIVATE, FALSE, 0);
    CHECK(pointsDrawnOver() == 0, "turned inactive: nothing over the client (%d)",
          pointsDrawnOver());
    SendMessageW(hwnd, WM_NCACTIVATE, TRUE, 0);
    CHECK(pointsDrawnOver() == 0, "turned active: nothing over the client (%d)",
          pointsDrawnOver());
    SendMessageW(hwnd, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEACCEL),
                 0);
    Pump(100);
    CHECK(pointsDrawnOver() == 0, "Alt's underlines: nothing over the client (%d)",
          pointsDrawnOver());
    SendMessageW(hwnd, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEACCEL), 0);

    // While the keyboard is in it, it is drawn; once it is done, painted over.
    ShowHiddenMenuBar(hwnd, true);
    CHECK(pointsDrawnOver() > 0, "keyboard in the bar: it is drawn (%d)",
          pointsDrawnOver());
    ShowHiddenMenuBar(hwnd, false);
    Pump(200);
    CHECK(pointsDrawnOver() == 0, "keyboard done: painted over again (%d)",
          pointsDrawnOver());
    CHECK(framePainted(), "DWM still draws the frame after all that");

    RequestFrameless(hwnd, kActionToggle);
    Pump(400);
    CHECK(!IsFrameless(hwnd), "title bar back");
    CHECK(framePainted(), "title bar back: DWM draws the frame");

    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// The WH_GETMESSAGE interception hook

// Pumps without calling ProcessRetrievedMessage, so only the mod's own hook
// can act on the messages.
static void PumpRaw(DWORD ms, UINT extraFlags = 0) {
    DWORD end = GetTickCount() + ms;
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE | extraFlags)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        int left = (int)(end - GetTickCount());
        if (left <= 0) {
            break;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, left, QS_ALLINPUT);
    }
}

static void TestMessageHook() {
    printf("\n== WH_GETMESSAGE interception ==\n");
    RemoveMessageHooks();
    g_messageHookAttempted = false;

    // Messages are intercepted by a hook procedure instead of by hooking the
    // blocking GetMessage, so check the hook really is what does the work:
    // everything here is pumped without calling ProcessRetrievedMessage.
    HWND hwnd = CreateTestWindow(L"Hypr message hook test", false, 300, 300);
    PumpRaw(200);

    g_settings.hotkey = Hotkey{'H', false, false, false, false};

    PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
    PumpRaw(300);
    CHECK(!IsFrameless(hwnd), "nothing happens before the hook is installed");

    InstallMessageHookForThread();
    PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
    PumpRaw(400);
    CHECK(IsFrameless(hwnd), "the hook picked the hotkey up and hid the bar");

    // A pump that filters with the PM_QS_* flags passes them in the hook's
    // wParam alongside PM_REMOVE, which must not stop the interception.
    PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
    PumpRaw(400, PM_QS_POSTMESSAGE);
    CHECK(!IsFrameless(hwnd), "a pump passing PM_QS_* flags is intercepted");

    RemoveMessageHooks();
    PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
    PumpRaw(300);
    CHECK(!IsFrameless(hwnd), "after removal the hotkey is ignored again");

    // A thread only tries once, so it takes a fresh image - which is what a
    // reloaded mod is - to get the hook back.
    g_messageHookAttempted = false;
    InstallMessageHookForThread();
    PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
    PumpRaw(400);
    CHECK(IsFrameless(hwnd), "a reloaded mod hooks the thread again");

    // The sent-message hook starts modifier drags on entry to the move/size
    // loop. It remains in place when border coloring and wheel scaling are off.
    COLORREF wasActive = g_settings.borderActive;
    COLORREF wasInactive = g_settings.borderInactive;
    bool wasWheel = g_settings.wheelScale;
    g_settings.borderActive = g_settings.borderInactive = kColorUntouched;
    g_settings.wheelScale = true;
    InstallMessageHooks();
    auto sentHooked = [] {
        std::lock_guard<std::mutex> lock(g_messageHooksMutex);
        auto it = g_messageHooks.find(GetCurrentThreadId());
        return it != g_messageHooks.end() && it->second.callWndProc;
    };
    CHECK(sentHooked(),
          "with no border color but the wheel on, the hook on sent messages "
          "is in, for the touchpad");
    g_settings.wheelScale = false;
    InstallMessageHooks();
    CHECK(sentHooked(), "the modifier drag still observes entry with both optional effects off");
    g_settings.borderActive = wasActive;
    g_settings.borderInactive = wasInactive;
    g_settings.wheelScale = wasWheel;

    RemoveMessageHooks();
    g_messageHookAttempted = false;
    RequestFrameless(hwnd, kActionShow);
    Pump(200);
    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// "Hide by default"

static void TestAutoHide() {
    printf("\n== automatic title bar hiding ==\n");
    g_settings.topEdgeResize = false;
    const std::wstring program = ThisProgramName();
    WCHAR imagePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, imagePath, ARRAYSIZE(imagePath));
    auto setPolicy = [](bool all, PCWSTR include, PCWSTR exclude) {
        g_testIntSettings[L"titleBar.hideByDefault"] = all;
        g_testStringSettings[L"titleBar.include[0]"] = include;
        g_testStringSettings[L"titleBar.exclude[0]"] = exclude;
    };
    for (bool all : {false, true}) {
        for (bool include : {false, true}) {
            for (bool exclude : {false, true}) {
                setPolicy(all, include ? imagePath : L"", exclude ? program.c_str() : L"");
                LoadSettings();
                CHECK(g_settings.hideByDefault == (!exclude && (all || include)),
                      "auto-hide policy with global=%d include path=%d exclude name=%d",
                      all, include, exclude);
            }
        }
    }
    setPolicy(true, program.c_str(), imagePath);
    LoadSettings();
    CHECK(!g_settings.hideByDefault, "a blacklisted path also wins over a whitelisted name");
    const std::wstring otherCopy = L"Z:\\Another copy\\" + program;
    setPolicy(false, otherCopy.c_str(), L"");
    LoadSettings();
    CHECK(!g_settings.hideByDefault, "a path to another copy does not whitelist the process");
    setPolicy(true, L"", otherCopy.c_str());
    LoadSettings();
    CHECK(g_settings.hideByDefault, "a path to another copy does not blacklist the process");

    setPolicy(false, imagePath, L"");
    Wh_ModSettingsChanged();
    HWND hwnd = CreateWindowExW(0, L"STATIC", L"Hypr delayed auto-hide",
                                WS_OVERLAPPEDWINDOW, 240, 240, 420, 280,
                                nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!hwnd) {
        CHECK(false, "create an invisible fixture with a native title bar");
        return;
    }
    OnWindowCreated(hwnd, WS_OVERLAPPEDWINDOW);
    RequestFrameless(hwnd, kActionAutoHide);
    Pump(120);
    CHECK(!IsWindowVisible(hwnd) && !IsFrameless(hwnd),
          "auto-hide leaves an invisible startup window alone");

    ShowWindow(hwnd, SW_SHOWNORMAL);
    Pump(180);
    CHECK(IsFrameless(hwnd), "whitelisting hides the title bar on the first SW_SHOWNORMAL");
    RequestFrameless(hwnd, kActionShow);
    Pump(120);
    CHECK(!IsFrameless(hwnd), "an explicit command restores the title bar");
    ShowWindow(hwnd, SW_HIDE);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    Wh_ModSettingsChanged();
    Pump(180);
    CHECK(!IsFrameless(hwnd), "reshowing a window or reloading settings keeps its manual override");

    HWND next = CreateWindowExW(0, L"STATIC", L"Hypr next auto-hide",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, 280, 280, 420, 280,
                                nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (next) {
        OnWindowCreated(next, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        Pump(180);
        CHECK(IsFrameless(next), "a different window of the same process still auto-hides");

        setPolicy(false, imagePath, program.c_str());
        Wh_ModSettingsChanged();
        Pump(150);
        CHECK(!IsFrameless(next), "adding the process to the blacklist restores auto-hidden windows");
        RequestFrameless(next, kActionHide);
        Pump(120);
        CHECK(IsFrameless(next), "a blacklist entry still permits manual hiding");
        Wh_ModSettingsChanged();
        Pump(120);
        CHECK(IsFrameless(next), "reloading a blacklist leaves manually hidden windows alone");
        DestroyWindow(next);
    } else {
        CHECK(false, "create a second fixture for the same process");
    }

    RequestFrameless(hwnd, kActionAutoHide);
    Pump(120);
    CHECK(!IsFrameless(hwnd), "an old automatic request checks the live blacklist");
    DestroyWindow(hwnd);
    g_testIntSettings.erase(L"titleBar.hideByDefault");
    g_testStringSettings.erase(L"titleBar.include[0]");
    g_testStringSettings.erase(L"titleBar.exclude[0]");
    Wh_ModSettingsChanged();
}

////////////////////////////////////////////////////////////////////////////////
// Move / resize loop tests (inject mouse input)

// Every press the tests make has to land on a window of the harness. One that
// would land anywhere else - an application on the desktop the harness was
// started on - stops the run instead, with the keys it may hold let go of.
static void StopUnlessPressIsOurs(DWORD flags) {
    if (!(flags & (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_RIGHTDOWN |
                   MOUSEEVENTF_MIDDLEDOWN | MOUSEEVENTF_XDOWN))) {
        return;
    }
    POINT pt;
    GetCursorPos(&pt);
    HWND under = WindowFromPoint(pt);
    DWORD pid = 0;
    GetWindowThreadProcessId(under, &pid);
    if (pid == GetCurrentProcessId()) {
        return;
    }
    WCHAR cls[64] = L"";
    GetClassNameW(under, cls, ARRAYSIZE(cls));
    printf("\nSTOPPED: a press at %ld,%ld would land on [%ls] of process %lu, "
           "not on the harness\n",
           pt.x, pt.y, cls, pid);
    for (WORD vk : {VK_LWIN, VK_MENU, VK_CONTROL, VK_SHIFT}) {
        INPUT up{};
        up.type = INPUT_KEYBOARD;
        up.ki.wVk = vk;
        up.ki.dwFlags = KEYEVENTF_KEYUP |
                        (vk == VK_LWIN ? KEYEVENTF_EXTENDEDKEY : 0);
        SendInput(1, &up, sizeof(up));
    }
    fflush(stdout);
    ExitProcess(3);
}

static void SendMouse(DWORD flags, DWORD data = 0) {
    StopUnlessPressIsOurs(flags);
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = flags;
    in.mi.mouseData = data;
    SendInput(1, &in, sizeof(in));
}

static void MoveCursorGradually(POINT from, POINT to, int steps) {
    for (int i = 1; i <= steps; i++) {
        SetCursorPos(from.x + (to.x - from.x) * i / steps,
                     from.y + (to.y - from.y) * i / steps);
        Sleep(15);
    }
}

// Presses the button, retrieves the button-down message the way the message
// hook does (retrieved but not dispatched), asks the mod for the drag, and
// pumps messages the way an application does - which is where the system's
// move/resize loop is entered from - while another thread drags the mouse and
// releases the button. With cancel=true, Esc is pressed before the button is
// released.
// `notches`: the wheel turned half way through, the way the shell's mouse
// hook asks the window for it - and with `stillAfter`, the button let go of
// right there, without another move.
static void DragWith(bool right, HWND hwnd, POINT start, POINT delta,
                     WPARAM kind, bool cancel = false, int notches = 0,
                     bool stillAfter = false, int rounds = 0) {
    SetCursorPos(start.x, start.y);
    Sleep(50);
    SendMouse(right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN);
    Sleep(50);
    MSG down;
    UINT downMsg = right ? WM_RBUTTONDOWN : WM_LBUTTONDOWN;
    bool gotDown = PeekMessageW(&down, nullptr, downMsg, downMsg, PM_REMOVE);
    CHECK(gotDown, "button-down message retrieved before the drag");
    if (right) {
        // What HandleModifierButtonDown does for the press it consumes.
        g_swallowButtonUp[1] = true;
    }
    RequestDrag(hwnd, kind, start);

    g_fadeSawLayered = false;
    g_fadeMinAlpha = 255;
    std::atomic<bool> sampling{true};
    std::thread sampler([&] {
        while (sampling) {
            if (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED) {
                g_fadeSawLayered = true;
                COLORREF key;
                BYTE alpha;
                DWORD flags;
                if (GetLayeredWindowAttributes(hwnd, &key, &alpha, &flags) &&
                    (flags & LWA_ALPHA) && alpha < g_fadeMinAlpha) {
                    g_fadeMinAlpha = alpha;
                }
            }
            Sleep(5);
        }
    });

    std::thread mover([=] {
        Sleep(200);
        POINT end{start.x + delta.x, start.y + delta.y};
        if (rounds) {
            // Up and down by turns while the mouse keeps moving, the window
            // always a step behind it.
            POINT at = start;
            for (int i = 0; i < 2 * rounds; i++) {
                POINT next{start.x + delta.x * (i + 1) / (2 * rounds),
                           start.y + delta.y * (i + 1) / (2 * rounds)};
                PostMessageW(hwnd, g_msgDrag, kDragScale,
                             (i % 2 ? -notches : notches) * WHEEL_DELTA);
                MoveCursorGradually(at, next, 3);
                at = next;
            }
        } else if (notches) {
            POINT half{start.x + delta.x / 2, start.y + delta.y / 2};
            MoveCursorGradually(start, half, 6);
            Sleep(60);
            PostMessageW(hwnd, g_msgDrag, kDragScale, notches * WHEEL_DELTA);
            Sleep(120);
            if (!stillAfter) {
                MoveCursorGradually(half, end, 6);
            }
        } else {
            MoveCursorGradually(start, end, 12);
        }
        Sleep(120);
        if (cancel) {
            INPUT k[2]{};
            k[0].type = INPUT_KEYBOARD;
            k[0].ki.wVk = VK_ESCAPE;
            k[1] = k[0];
            k[1].ki.dwFlags = KEYEVENTF_KEYUP;
            SendInput(2, k, sizeof(INPUT));
            Sleep(150);
        }
        SendMouse(right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP);
    });

    int enter0 = g_sizeMoveEnter, exit0 = g_sizeMoveExit;
    g_mouseMovesSeen = 0;
    g_clientClicksSeen = 0;
    DWORD t0 = GetTickCount();
    // The loop runs inside DispatchMessage, so this is what blocks in it.
    for (int i = 0; i < 60 && g_sizeMoveExit == exit0; i++) {
        PumpRaw(50);
    }
    DWORD elapsed = GetTickCount() - t0;
    mover.join();
    sampling = false;
    sampler.join();
    printf("  modal loop ran for %lu ms\n", (unsigned long)elapsed);
    CHECK(elapsed >= 150, "the loop blocked until the button was released");
    CHECK(g_sizeMoveEnter == enter0 + 1 && g_sizeMoveExit == exit0 + 1,
          "WM_ENTERSIZEMOVE / WM_EXITSIZEMOVE delivered once");
    // A single move can still slip through as the loop takes the mouse over.
    // What matters is that the drag itself - a dozen of them - does not.
    CHECK(g_mouseMovesSeen <= 1, "app saw no mouse moves during the drag (%d)",
          g_mouseMovesSeen);
    CHECK(g_clientClicksSeen == 0, "app saw no click of its own during it");
    CHECK(GetCapture() == nullptr, "mouse capture released");
    PumpRaw(100);
    if (!cancel) {
        CHECK(!g_swallowButtonUp[0] && !g_swallowButtonUp[1],
              "no button-up left flagged afterwards");
    }
    // A cancelled drag can end with the cursor outside the window, and its
    // release then lands on whatever is there instead.
    g_swallowButtonUp[0] = g_swallowButtonUp[1] = false;
}

// Starts a resize and lets the button go straight away, which is the case
// where the release can beat the loop it is supposed to end. Returns false if
// the loop had to be broken from outside - the loop was still running, with
// no button held, two seconds after the release.
static bool ResizeAndReleaseAtOnce(HWND hwnd, POINT start, DWORD holdMs) {
    // With the window standing in for an application that is busy for a
    // moment before the loop starts - without that, the release is never
    // early enough for the race to happen at all.
    g_sizeCommandDelayMs = 60;
    SetCursorPos(start.x, start.y);
    Sleep(50);
    SendMouse(MOUSEEVENTF_RIGHTDOWN);
    Sleep(20);
    MSG down;
    PeekMessageW(&down, nullptr, WM_RBUTTONDOWN, WM_RBUTTONDOWN, PM_REMOVE);
    g_swallowButtonUp[1] = true;  // what the consumed press leaves behind
    RequestDrag(hwnd, kDragResize, start);

    int enter0 = g_sizeMoveEnter, exit0 = g_sizeMoveExit;
    std::atomic<bool> rescued{false};
    std::thread breaker([&] {
        Sleep(holdMs);
        SendMouse(MOUSEEVENTF_RIGHTUP);
        DWORD deadline = GetTickCount() + 2000;
        while (g_sizeMoveExit == exit0 && (int)(deadline - GetTickCount()) > 0) {
            Sleep(20);
        }
        if (g_sizeMoveExit == exit0 && g_sizeMoveEnter != enter0) {
            // Stuck to the cursor. End it the way a click would, so the rest
            // of the tests can still run.
            rescued = true;
            POINT pt;
            GetCursorPos(&pt);
            PostMessageW(hwnd, WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
        }
    });

    DWORD t0 = GetTickCount();
    for (;;) {
        PumpRaw(50);
        DWORD spent = GetTickCount() - t0;
        bool entered = g_sizeMoveEnter != enter0;
        if (g_sizeMoveExit != exit0 || spent > 4000 ||
            (!entered && spent > 600)) {
            break;
        }
    }
    breaker.join();
    PumpRaw(150);
    g_sizeCommandDelayMs = 0;
    printf("  loop entered=%d, had to be broken=%d\n",
           g_sizeMoveEnter != enter0, (int)rescued);
    g_swallowButtonUp[0] = g_swallowButtonUp[1] = false;
    g_pendingRelease = false;
    return !rescued;
}

// Windows reuses the IDs of threads that have ended. File Explorer opens each
// folder window on a thread of its own and ends it when the window closes, so
// a new window's thread often has the ID of one the mod hooked before - and
// that one's hooks went with it.
static void TestReusedThreadId() {
    printf("\n== a thread with a reused ID ==\n");

    DWORD firstId = 0;
    std::thread([&] {
        firstId = GetCurrentThreadId();
        InstallMessageHookForThread();
    }).join();

    bool reused = false, hooked = false;
    for (int i = 0; i < 5000 && !reused; i++) {
        std::thread([&] {
            if (GetCurrentThreadId() != firstId) {
                return;
            }
            reused = true;
            InstallMessageHookForThread();
            // The hook is what does the work: pumped without calling
            // ProcessRetrievedMessage, the hotkey hides the title bar only
            // if the hook is really there.
            HWND hwnd =
                CreateTestWindow(L"Hypr reused thread test", false, 200, 200);
            PumpRaw(200);
            PostMessageW(hwnd, WM_KEYDOWN, 'H', 1);
            PumpRaw(400);
            hooked = IsFrameless(hwnd);
            RequestFrameless(hwnd, kActionShow);
            PumpRaw(200);
            DestroyWindow(hwnd);
            PumpRaw(100);
        }).join();
    }
    if (!reused) {
        printf("  (no thread got the ID %lu again - nothing to check)\n",
               firstId);
        return;
    }
    CHECK(hooked, "a new thread with an old thread's ID gets a hook too");
}

static void TestMoveResize() {
    printf("\n== move / resize loops ==\n");

    POINT savedCursor;
    GetCursorPos(&savedCursor);

    // With the mod's own hook in place, so that the messages the system's
    // loops pump are seen exactly the way they are in an application.
    g_messageHookAttempted = false;
    InstallMessageHookForThread();

    HWND hwnd = CreateTestWindow(L"Hypr drag test", false, 160, 160);
    PumpRaw(300);
    RequestFrameless(hwnd, kActionHide);
    PumpRaw(300);
    SetForegroundWindow(hwnd);
    PumpRaw(100);

    RECT before;
    GetWindowRect(hwnd, &before);
    POINT center{(before.left + before.right) / 2,
                 (before.top + before.bottom) / 2};

    // The wheel turned in the middle of a move: the window takes the new size
    // there and then, and keeps it through the rest of the drag and after,
    // with the point it is held by still under the cursor.
    {
        bool savedWheel = g_settings.wheelScale;
        g_settings.wheelScale = true;  // the stubs read it as off
        RECT frame = VisibleFrameOf(hwnd);
        POINT grab{frame.left + (frame.right - frame.left) / 4,
                   frame.top + (frame.bottom - frame.top) / 3};
        double atX = (double)(grab.x - frame.left) / (frame.right - frame.left);
        double atY = (double)(grab.y - frame.top) / (frame.bottom - frame.top);
        DragWith(false, hwnd, grab, {100, 60}, kDragMove, false, 2);
        PumpRaw(100);
        RECT scaled = VisibleFrameOf(hwnd);
        int wantW = (int)lround((frame.right - frame.left) * 1.21);
        int wantH = (int)lround((frame.bottom - frame.top) * 1.21);
        POINT end{grab.x + 100, grab.y + 60};
        CHECK(abs((scaled.right - scaled.left) - wantW) <= 2 &&
                  abs((scaled.bottom - scaled.top) - wantH) <= 2,
              "the wheel mid-move scales the window, and it keeps the size "
              "(%ldx%ld, %dx%d expected)",
              scaled.right - scaled.left, scaled.bottom - scaled.top, wantW,
              wantH);
        CHECK(abs(scaled.left + (int)lround(atX * (scaled.right - scaled.left)) -
                  end.x) <= 3 &&
                  abs(scaled.top +
                      (int)lround(atY * (scaled.bottom - scaled.top)) -
                      end.y) <= 3,
              "with the point it is held by under the cursor");
        CHECK(!IsSnapping(hwnd), "and the subclass comes off with the drag");

        // And let go of without another move, the loop's own last rectangle
        // is not the size it started with.
        RECT big = VisibleFrameOf(hwnd);
        POINT hold{big.left + (big.right - big.left) / 2,
                   big.top + (big.bottom - big.top) / 2};
        DragWith(false, hwnd, hold, {60, 40}, kDragMove, false, -2, true);
        PumpRaw(100);
        RECT kept = VisibleFrameOf(hwnd);
        CHECK(abs((kept.right - kept.left) - (frame.right - frame.left)) <= 2 &&
                  abs((kept.bottom - kept.top) - (frame.bottom - frame.top)) <= 2,
              "and let go of without a move after the wheel, it keeps the size "
              "too (%ldx%ld, %ldx%ld expected)",
              kept.right - kept.left, kept.bottom - kept.top,
              frame.right - frame.left, frame.bottom - frame.top);

        // Up and down by turns as the window is moved along, and it ends where
        // it began in size, still held by the same point.
        RECT steady = VisibleFrameOf(hwnd);
        POINT from{steady.left + (steady.right - steady.left) / 5,
                   steady.top + (steady.bottom - steady.top) / 4};
        double fromX = (double)(from.x - steady.left) / (steady.right - steady.left);
        double fromY = (double)(from.y - steady.top) / (steady.bottom - steady.top);
        DragWith(false, hwnd, from, {120, 80}, kDragMove, false, 2, false, 6);
        PumpRaw(100);
        RECT roundTrip = VisibleFrameOf(hwnd);
        POINT to{from.x + 120, from.y + 80};
        CHECK(abs((roundTrip.right - roundTrip.left) - (steady.right - steady.left)) <= 2 &&
                  abs((roundTrip.bottom - roundTrip.top) - (steady.bottom - steady.top)) <= 2,
              "up and down by turns on the move, it ends at its size "
              "(%ldx%ld, %ldx%ld before)",
              roundTrip.right - roundTrip.left, roundTrip.bottom - roundTrip.top,
              steady.right - steady.left, steady.bottom - steady.top);
        int heldX = roundTrip.left + (int)lround(fromX * (roundTrip.right - roundTrip.left));
        int heldY = roundTrip.top + (int)lround(fromY * (roundTrip.bottom - roundTrip.top));
        CHECK(abs(heldX - to.x) <= 3 && abs(heldY - to.y) <= 3,
              "and still held under the cursor by the same point (off by %ld,%ld)",
              heldX - to.x, heldY - to.y);

        // Around the center instead, as the settings may have it.
        g_settings.wheelAnchor = WheelAnchor::Center;
        RECT plain = VisibleFrameOf(hwnd);
        POINT mid{(plain.left + plain.right) / 2 - 40,
                  (plain.top + plain.bottom) / 2 - 20};
        int awayX = mid.x - (plain.left + plain.right) / 2;
        int awayY = mid.y - (plain.top + plain.bottom) / 2;
        DragWith(false, hwnd, mid, {60, 30}, kDragMove, false, 2);
        PumpRaw(100);
        RECT centered = VisibleFrameOf(hwnd);
        POINT endAt{mid.x + 60, mid.y + 30};
        CHECK(abs((centered.left + centered.right) / 2 + awayX - endAt.x) <= 3 &&
                  abs((centered.top + centered.bottom) / 2 + awayY - endAt.y) <= 3 &&
                  (centered.right - centered.left) > (plain.right - plain.left),
              "around its center, the center keeps its place to the cursor");
        g_settings.wheelAnchor = WheelAnchor::CenterOrHold;
        ScaleWindow(hwnd, -2 * WHEEL_DELTA);
        g_settings.wheelScale = savedWheel;
        SetWindowPos(hwnd, nullptr, before.left, before.top, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        PumpRaw(100);
        GetWindowRect(hwnd, &before);
        center = POINT{(before.left + before.right) / 2,
                       (before.top + before.bottom) / 2};
    }

    // Move.
    DragWith(false, hwnd, center, {140, 90}, kDragMove);
    PumpRaw(100);
    RECT after;
    GetWindowRect(hwnd, &after);
    PrintRects("after move", hwnd);
    CHECK(after.left == before.left + 140 && after.top == before.top + 90,
          "window moved by the drag delta (%ld,%ld)", after.left - before.left,
          after.top - before.top);
    CHECK(after.right - after.left == before.right - before.left,
          "size unchanged by move");

    // Translucency while it was being dragged, and the window handed back
    // exactly as it was once the drag is over.
    CHECK(g_fadeSawLayered, "the dragged window was made layered");
    CHECK(g_fadeMinAlpha <= DragAlphaFor(255, g_settings.dragOpacity),
          "and faded to the configured opacity (alpha %d)",
          (int)g_fadeMinAlpha);
    PumpRaw(400);
    CHECK(!(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED),
          "the layered style is gone once the drag ends");
    CHECK(!IsDragFading(hwnd), "and the window is no longer tracked");

    // Resize from the bottom-right quadrant, starting well inside the window.
    RECT r0 = after;
    POINT p{r0.right - 80, r0.bottom - 60};
    DragWith(true, hwnd, p, {100, 70}, kDragResize);
    PumpRaw(100);
    RECT r1;
    GetWindowRect(hwnd, &r1);
    POINT cur;
    GetCursorPos(&cur);
    PrintRects("after resize (BR)", hwnd);
    CHECK(r1.left == r0.left && r1.top == r0.top,
          "bottom-right resize keeps the top-left corner");
    CHECK(r1.right == r0.right + 100 && r1.bottom == r0.bottom + 70,
          "bottom-right resize grew by the drag delta (%ld,%ld)",
          r1.right - r0.right, r1.bottom - r0.bottom);
    CHECK(cur.x == p.x + 100 && cur.y == p.y + 70,
          "cursor was not warped to the corner (%ld,%ld vs %ld,%ld)", cur.x,
          cur.y, p.x + 100, p.y + 70);
    // The loop needed the left button down in this thread's key state; the
    // next message retrieved after it puts the button back.
    MSG next{hwnd, WM_NULL};
    ProcessRetrievedMessage(&next);
    CHECK(GetKeyState(VK_LBUTTON) >= 0,
          "and the left button the resize needed is let go once it is over");

    // Resize from the top-left quadrant.
    RECT r2 = r1;
    POINT q{r2.left + 60, r2.top + 40};
    DragWith(true, hwnd, q, {-50, -30}, kDragResize);
    PumpRaw(100);
    RECT r3;
    GetWindowRect(hwnd, &r3);
    PrintRects("after resize (TL)", hwnd);
    CHECK(r3.right == r2.right && r3.bottom == r2.bottom,
          "top-left resize keeps the bottom-right corner");
    CHECK(r3.left == r2.left - 50 && r3.top == r2.top - 30,
          "top-left resize moved the top-left corner by the delta (%ld,%ld)",
          r3.left - r2.left, r3.top - r2.top);

    // The same with the left button held for it, as a touchpad does: the
    // loop has its button for real and ends on its release, with no release
    // of the mod's and nothing left to swallow.
    POINT l{r3.right - 70, r3.bottom - 50};
    DragWith(false, hwnd, l, {70, 50}, kDragResizeLeft);
    PumpRaw(100);
    RECT rl;
    GetWindowRect(hwnd, &rl);
    PrintRects("after resize with the left button", hwnd);
    CHECK(rl.left == r3.left && rl.top == r3.top,
          "a resize with the left button keeps the far corner");
    CHECK(rl.right == r3.right + 70 && rl.bottom == r3.bottom + 50,
          "and grows by the drag delta (%ld,%ld)", rl.right - r3.right,
          rl.bottom - r3.bottom);
    CHECK(!g_pendingRelease, "with no release of the mod's waiting");
    DragWith(false, hwnd, {rl.right - 40, rl.bottom - 40}, {60, 60},
             kDragResizeLeft, /*cancel=*/true);
    PumpRaw(100);
    RECT rlc;
    GetWindowRect(hwnd, &rlc);
    CHECK(EqualRect(&rlc, &rl), "and Esc puts its size back");
    r3 = rl;

    // Drag a maximized window: it should restore and follow the cursor.
    ShowWindow(hwnd, SW_MAXIMIZE);
    PumpRaw(400);
    RECT rMax;
    GetWindowRect(hwnd, &rMax);
    POINT m{rMax.left + 300, rMax.top + 60};
    DragWith(false, hwnd, m, {80, 120}, kDragMove);
    PumpRaw(200);
    RECT r4;
    GetWindowRect(hwnd, &r4);
    PrintRects("after maximized drag", hwnd);
    CHECK(!IsZoomed(hwnd), "maximized window was restored by the drag");
    POINT endCursor{m.x + 80, m.y + 120};
    CHECK(PtInRect(&r4, endCursor), "restored window is under the cursor");
    CHECK(r4.right - r4.left == r3.right - r3.left,
          "restored window kept its normal size");

    // Esc cancels a drag and puts the window back.
    RECT r5 = r4;
    POINT c{(r5.left + r5.right) / 2, (r5.top + r5.bottom) / 2};
    DragWith(false, hwnd, c, {90, 60}, kDragMove, /*cancel=*/true);
    PumpRaw(100);
    RECT r6;
    GetWindowRect(hwnd, &r6);
    PrintRects("after cancelled move", hwnd);
    CHECK(EqualRect(&r6, &r5), "Esc restored the original position");
    DragWith(true, hwnd, {r5.right - 40, r5.bottom - 40}, {60, 60},
             kDragResize, /*cancel=*/true);
    PumpRaw(100);
    GetWindowRect(hwnd, &r6);
    CHECK(EqualRect(&r6, &r5), "Esc restored the original size");
    PumpRaw(400);
    CHECK(!(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED),
          "a cancelled drag hands the window back too");

    // Let go of the button the instant the resize starts. The release can
    // then be on its way before the loop exists, and a loop that never gets
    // one keeps following the cursor with no button held at all.
    RECT rq;
    GetWindowRect(hwnd, &rq);
    POINT corner{rq.right - 50, rq.bottom - 50};
    for (DWORD holdMs : {(DWORD)0, (DWORD)30, (DWORD)80}) {
        CHECK(ResizeAndReleaseAtOnce(hwnd, corner, holdMs),
              "a resize let go of after %lu ms ends on its own", holdMs);
    }

    // A window dims while the button is held, before it has moved at all: a
    // move loop does not count as a move/size loop until the cursor has gone
    // far enough to be a drag, and the fade cannot wait for that.
    SetCursorPos(rq.left + 140, rq.top + 140);
    PumpRaw(50);
    SendMouse(MOUSEEVENTF_LEFTDOWN);
    PumpRaw(30);
    BeginDragFade(hwnd, kDragMove);
    CHECK(IsDragFading(hwnd), "a move arms the fade");
    BYTE target = DragAlphaFor(255, g_settings.dragOpacity);
    BYTE dimmed = 255;
    bool sawLoop = false;
    for (int i = 0; i < 60 && dimmed > target; i++) {
        PumpRaw(20);
        sawLoop = sawLoop || IsInMoveSizeLoop();
        COLORREF k;
        BYTE a;
        DWORD f;
        if (GetLayeredWindowAttributes(hwnd, &k, &a, &f) && (f & LWA_ALPHA)) {
            dimmed = a;
        }
    }
    CHECK(!sawLoop, "with no move/size loop running at any point");
    CHECK(dimmed <= target, "the window dims on the press alone (alpha %d)",
          (int)dimmed);

    SendMouse(MOUSEEVENTF_LEFTUP);
    for (int i = 0; i < 40 && IsDragFading(hwnd); i++) {
        PumpRaw(50);
    }
    CHECK(!IsDragFading(hwnd), "and comes back when the button is let go of");
    CHECK(!(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED),
          "with the layered style off again");

    // Requests that must not start anything. A move needs the button to
    // still be down (nothing is held here), and a fixed-size window has
    // nothing to resize - in which case no synthetic button may be left held
    // either.
    int enter0 = g_sizeMoveEnter;
    RequestDrag(hwnd, kDragMove, c);
    PumpRaw(300);
    CHECK(g_sizeMoveEnter == enter0,
          "a move request with the button already up starts no loop");
    CHECK(!IsDragFading(hwnd), "and fades nothing");

    LONG_PTR st = GetWindowLongPtrW(hwnd, GWL_STYLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE, st & ~WS_THICKFRAME);
    RequestDrag(hwnd, kDragResize, c);
    PumpRaw(300);
    CHECK(g_sizeMoveEnter == enter0,
          "a resize request for a fixed-size window starts no loop");
    CHECK(!(GetAsyncKeyState(VK_LBUTTON) & 0x8000),
          "and holds no mouse button of its own");
    SetWindowLongPtrW(hwnd, GWL_STYLE, st);

    // A pending (consumed) right button-up is swallowed exactly once.
    g_swallowButtonUp[1] = true;
    MSG ru{hwnd, WM_RBUTTONUP, 0, 0, 0, c};
    ProcessRetrievedMessage(&ru);
    CHECK(ru.message == WM_NULL, "flagged button-up swallowed");
    CHECK(!g_swallowButtonUp[1], "swallow flag cleared");
    MSG ru2{hwnd, WM_RBUTTONUP, 0, 0, 0, c};
    ProcessRetrievedMessage(&ru2);
    CHECK(ru2.message == WM_RBUTTONUP, "next button-up passes through");

    // A flag left over from a press whose release went elsewhere must not
    // swallow the release of the next one.
    g_swallowButtonUp[1] = true;
    MSG rd{hwnd, WM_RBUTTONDOWN, 0, 0, 0, c};
    ProcessRetrievedMessage(&rd);
    CHECK(rd.message == WM_RBUTTONDOWN && !g_swallowButtonUp[1],
          "a fresh press clears a stale swallow flag");

    // Modifier gate: without the modifier held, clicks pass through.
    MSG click{hwnd, WM_LBUTTONDOWN, 0, 0, 0, center};
    ProcessRetrievedMessage(&click);
    CHECK(click.message == WM_LBUTTONDOWN,
          "click without modifier passes through");

    // The magnet, through a real drag. Against the work area rather than
    // another window, because that line is known exactly and no window
    // someone happens to have open can take the pull instead.
    g_settings.snap = SnapMode::Monitor;
    g_settings.snapMonitorGap = 0;
    UINT savedSnapModifier = g_settings.snapModifierVk;
    g_settings.snapModifierVk = 0;  // no key to hold: this is about the magnet
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    RECT winBefore;
    GetWindowRect(hwnd, &winBefore);
    // Through the mod's own idea of the visible frame, which is the window
    // rectangle itself when DWM's numbers are in another coordinate space.
    RECT frameBefore = VisibleFrameOf(hwnd);
    POINT snapGrab{(winBefore.left + winBefore.right) / 2,
                   (winBefore.top + winBefore.bottom) / 2};
    // Aim its visible left edge a few pixels short of the work area's.
    POINT snapDelta{mi.rcWork.left + 6 - frameBefore.left, 0};
    DragWith(false, hwnd, snapGrab, snapDelta, kDragMove);
    PumpRaw(200);
    RECT frameAfter = VisibleFrameOf(hwnd);
    CHECK(frameAfter.left == mi.rcWork.left,
          "a dragged window sticks to the work area edge (%ld vs %ld)",
          frameAfter.left, mi.rcWork.left);
    CHECK(!IsSnapping(hwnd), "and the subclass comes off with the drag");
    g_settings.snap = SnapMode::Off;
    g_settings.snapModifierVk = savedSnapModifier;

    // The double-click gesture through the real message path, seen the way an
    // application sees it. With Alt as the modifier: holding Win here would
    // open the Start menu if anything about the mask went wrong, and that is
    // not what this is checking.
    g_settings.dragModifier = DragModifier::Alt;
    g_settings.doubleClickAction = WindowAction::ToggleMaximize;
    ForgetLastPress();
    RECT rGesture;
    GetWindowRect(hwnd, &rGesture);
    POINT mid{(rGesture.left + rGesture.right) / 2,
              (rGesture.top + rGesture.bottom) / 2};
    SetCursorPos(mid.x, mid.y);
    PumpRaw(50);

    INPUT alt{};
    alt.type = INPUT_KEYBOARD;
    alt.ki.wVk = VK_MENU;
    SendInput(1, &alt, sizeof(alt));
    std::thread clicker([] {
        Sleep(60);
        SendMouse(MOUSEEVENTF_LEFTDOWN);
        Sleep(60);
        SendMouse(MOUSEEVENTF_LEFTUP);
        Sleep(60);
        SendMouse(MOUSEEVENTF_LEFTDOWN);
        Sleep(60);
        SendMouse(MOUSEEVENTF_LEFTUP);
    });
    for (int i = 0; i < 14; i++) {
        PumpRaw(50);
    }
    clicker.join();
    alt.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &alt, sizeof(alt));
    PumpRaw(200);

    CHECK(IsZoomed(hwnd), "a double click with the modifier held maximized it");
    ShowWindow(hwnd, SW_RESTORE);
    PumpRaw(200);

    // Aero Snap takes Alt held during a move for its other layouts, which
    // leave maximizing at the top edge out - so the loop is not to see it,
    // not even as the key repeats. Unless it is let go of and pressed again
    // halfway, which is asking for those layouts.
    // Each press starts from the window where it was, with the cursor on it:
    // the drag before left both up against the top of the screen.
    auto putBack = [&] {
        ShowWindow(hwnd, SW_RESTORE);
        SetWindowPos(hwnd, nullptr, rGesture.left, rGesture.top,
                     rGesture.right - rGesture.left,
                     rGesture.bottom - rGesture.top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        SetCursorPos(mid.x, mid.y);
        PumpRaw(150);
    };
    auto altDragToTop = [&](bool pressAgain) {
        putBack();
        alt.ki.dwFlags = 0;
        SendInput(1, &alt, sizeof(alt));
        std::thread dragger([&] {
            INPUT altUp = alt;
            altUp.ki.dwFlags = KEYEVENTF_KEYUP;
            Sleep(60);
            SendMouse(MOUSEEVENTF_LEFTDOWN);
            for (int i = 1; i <= 40; i++) {
                Sleep(20);
                SetCursorPos(mid.x,
                             mid.y + (mi.rcMonitor.top - mid.y) * i / 40);
                if (pressAgain && i == 15) {
                    SendInput(1, &altUp, sizeof(altUp));
                    Sleep(100);
                }
                if (i % 3 == 0) {
                    SendInput(1, &alt, sizeof(alt));
                }
            }
            Sleep(600);
            SendMouse(MOUSEEVENTF_LEFTUP);
            Sleep(50);
            SendInput(1, &altUp, sizeof(altUp));
        });
        for (int i = 0; i < 38; i++) {
            PumpRaw(50);
        }
        dragger.join();
        PumpRaw(200);
    };

    altDragToTop(false);
    CHECK(IsZoomed(hwnd), "dragged to the top with Alt, it is maximized");
    CHECK(GetKeyState(VK_MENU) >= 0, "and Alt is up again once let go of");
    ShowWindow(hwnd, SW_RESTORE);
    PumpRaw(200);

    altDragToTop(true);
    CHECK(!IsZoomed(hwnd), "with Alt pressed again on the way, it is not");
    CHECK(GetKeyState(VK_MENU) >= 0, "and Alt is up after that too");
    ShowWindow(hwnd, SW_RESTORE);
    PumpRaw(200);

    // A click with the modifier held that goes to the application as long as
    // the mouse doesn't move. The installed copy of the mod is in this
    // process too and takes the presses made with its own modifier - a click
    // handed back included - so this goes by the other one.
    WCHAR installed[16] = L"";
    DWORD size = sizeof(installed);
    RegGetValueW(HKEY_LOCAL_MACHINE,
                 L"SOFTWARE\\Windhawk\\Engine\\Mods\\local@hyprland-windows\\Settings",
                 L"drag.modifier", RRF_RT_REG_SZ, nullptr, installed, &size);
    bool useAlt = _wcsicmp(installed, L"alt") != 0;
    g_settings.dragModifier = useAlt ? DragModifier::Alt : DragModifier::Win;
    auto modifierPress = [&](POINT delta) {
        putBack();
        RECT r;
        GetWindowRect(hwnd, &r);
        POINT at{(r.left + r.right) / 2, (r.top + r.bottom) / 2};
        SetCursorPos(at.x, at.y);
        PumpRaw(50);
        g_clientClicksSeen = 0;
        INPUT key{};
        key.type = INPUT_KEYBOARD;
        key.ki.wVk = useAlt ? VK_MENU : VK_LWIN;
        key.ki.dwFlags = useAlt ? 0 : KEYEVENTF_EXTENDEDKEY;
        SendInput(1, &key, sizeof(key));
        std::thread presser([=] {
            Sleep(60);
            SendMouse(MOUSEEVENTF_LEFTDOWN);
            MoveCursorGradually(at, POINT{at.x + delta.x, at.y + delta.y}, 12);
            Sleep(100);
            SendMouse(MOUSEEVENTF_LEFTUP);
        });
        for (int i = 0; i < 12; i++) {
            PumpRaw(50);
        }
        presser.join();
        key.ki.dwFlags |= KEYEVENTF_KEYUP;
        SendInput(1, &key, sizeof(key));
        PumpRaw(200);
        RECT after;
        GetWindowRect(hwnd, &after);
        return POINT{after.left - r.left, after.top - r.top};
    };

    g_settings.modifierClick = ModifierClick::App;
    POINT moved = modifierPress(POINT{0, 0});
    CHECK(g_clientClicksSeen == 2 && moved.x == 0 && moved.y == 0,
          "set to go to the app, a click does (%d messages)",
          g_clientClicksSeen);
    moved = modifierPress(POINT{120, 60});
    CHECK(g_clientClicksSeen == 0 && moved.x > 100 && moved.y > 50,
          "and a drag still moves the window (%ld,%ld)", moved.x, moved.y);

    g_settings.modifierClick = ModifierClick::Window;
    moved = modifierPress(POINT{0, 0});
    CHECK(g_clientClicksSeen == 0 && moved.x == 0 && moved.y == 0,
          "set to grab the window, the click is the mod's");

    g_settings.modifierClick = ModifierClick::Auto;
    moved = modifierPress(POINT{0, 0});
    CHECK((g_clientClicksSeen == 2) == useAlt,
          "and by default it is the app's with Alt only (%d messages)",
          g_clientClicksSeen);

    // Content drawn by composition alone takes its input past the message
    // queue, so a press on it comes through the shell's mouse hook: taken
    // there, and pressed again through a hole in the content. This content
    // is a plain child that would take a press as a message - which it must
    // not get. The hook runs on a thread of its own, as in the shell, and is
    // installed after the shell's, so that it comes first.
    static int contentClicks;
    WNDCLASSW contentClass{};
    contentClass.lpfnWndProc = [](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) {
            contentClicks++;
        }
        return DefWindowProcW(h, m, w, l);
    };
    contentClass.hInstance = GetModuleHandleW(nullptr);
    contentClass.lpszClassName = L"HyprlandWindowsTestContent";
    RegisterClassW(&contentClass);
    RECT client;
    GetClientRect(hwnd, &client);
    HWND content = CreateWindowExW(
        WS_EX_NOREDIRECTIONBITMAP, contentClass.lpszClassName, nullptr,
        WS_CHILD | WS_VISIBLE, 0, 0, client.right, client.bottom, hwnd,
        nullptr, GetModuleHandleW(nullptr), nullptr);
    std::atomic<DWORD> hookThreadId{0};
    std::atomic<bool> hookIn{false};
    std::thread hookThread([&] {
        MSG m;
        PeekMessageW(&m, nullptr, 0, 0, PM_NOREMOVE);
        HHOOK hook =
            SetWindowsHookExW(WH_MOUSE_LL, LowLevelMouseProc, nullptr, 0);
        hookIn = hook != nullptr;
        hookThreadId = GetCurrentThreadId();
        while (GetMessageW(&m, nullptr, 0, 0) > 0) {
            DispatchMessageW(&m);
        }
        if (hook) {
            UnhookWindowsHookEx(hook);
        }
    });
    while (!hookThreadId) {
        Sleep(10);
    }
    CHECK(hookIn, "the low-level mouse hook goes in");

    g_settings.modifierClick = ModifierClick::Window;
    contentClicks = 0;
    // The press goes in again a frame or two late, waiting for the patch
    // over the hole to be on the screen. A real mouse is held where it is
    // meanwhile; SetCursorPos, which moves this one, is no input to hold.
    moved = modifierPress(POINT{120, 60});
    CHECK(contentClicks == 0 && moved.x > 60 && moved.y > 30,
          "pressed on composition content, a drag moves the window "
          "(%ld,%ld, %d clicks on the content)",
          moved.x, moved.y, contentClicks);
    HRGN region = CreateRectRgn(0, 0, 0, 0);
    CHECK(GetWindowRgn(content, region) == ERROR,
          "and the content has its region back");
    DeleteObject(region);

    // Content on content, as File Explorer's title bar lies on its tabs: the
    // hole goes through both, or the press would only reach the one below.
    HWND bar = CreateWindowExW(
        WS_EX_NOREDIRECTIONBITMAP, contentClass.lpszClassName, nullptr,
        WS_CHILD | WS_VISIBLE, 0, 0, client.right, client.bottom, hwnd,
        nullptr, GetModuleHandleW(nullptr), nullptr);
    putBack();
    RECT barRect;
    GetWindowRect(bar, &barRect);
    SetCursorPos((barRect.left + barRect.right) / 2,
                 (barRect.top + barRect.bottom) / 2);
    UncoverUnderCursor(hwnd);  // the holes alone: nothing is pressed again
    HRGN barHole = CreateRectRgn(0, 0, 0, 0);
    HRGN contentHole = CreateRectRgn(0, 0, 0, 0);
    CHECK(GetWindowRgn(bar, barHole) != ERROR &&
              GetWindowRgn(content, contentHole) != ERROR,
          "with content on content, the hole goes through both");
    RestoreUncovered();
    CHECK(GetWindowRgn(bar, barHole) == ERROR &&
              GetWindowRgn(content, contentHole) == ERROR,
          "and both have their regions back");
    DeleteObject(barHole);
    DeleteObject(contentHole);
    DestroyWindow(bar);

    // The request is a message any process can send, UIPI letting it through
    // for the shell's hook: only a drag's press, with the modifier held, is
    // pressed again - and the press goes in only through a hole, so no hole
    // means nothing pressed.
    CHECK(IsTakenPress(MAKELPARAM(MOUSEEVENTF_LEFTDOWN, 0)) &&
              IsTakenPress(MAKELPARAM(MOUSEEVENTF_RIGHTDOWN, 0)) &&
              !IsTakenPress(MAKELPARAM(MOUSEEVENTF_LEFTUP, 0)) &&
              !IsTakenPress(MAKELPARAM(MOUSEEVENTF_MIDDLEDOWN, 0)) &&
              !IsTakenPress(MAKELPARAM(MOUSEEVENTF_XDOWN, XBUTTON1)) &&
              !IsTakenPress(MAKELPARAM(MOUSEEVENTF_LEFTDOWN, 1)) &&
              !IsTakenPress(MAKELPARAM(MOUSEEVENTF_LEFTDOWN |
                                           MOUSEEVENTF_MOVE |
                                           MOUSEEVENTF_ABSOLUTE,
                                       0)),
          "a request is pressed again only as a left or right button going "
          "down");
    auto requestOpensHole = [&](LPARAM flags, bool modifierHeld) {
        INPUT key{};
        key.type = INPUT_KEYBOARD;
        key.ki.wVk = useAlt ? VK_MENU : VK_LWIN;
        key.ki.dwFlags = useAlt ? 0 : KEYEVENTF_EXTENDEDKEY;
        key.ki.dwExtraInfo = kInjectedMarker;
        if (modifierHeld) {
            SendInput(1, &key, sizeof(key));
            PumpRaw(30);
        }
        MSG request{};
        request.hwnd = hwnd;
        request.lParam = flags;
        request.time = GetTickCount();
        UncoverAndPress(hwnd, &request);
        HRGN rgn = CreateRectRgn(0, 0, 0, 0);
        bool holed = GetWindowRgn(content, rgn) != ERROR;
        DeleteObject(rgn);
        RestoreUncovered();
        if (modifierHeld) {
            // Let go of after a key of no meaning, as the mod's own mask
            // does, so that it is no tap of Alt or Win on its own.
            INPUT mask[3]{};
            for (INPUT& in : mask) {
                in.type = INPUT_KEYBOARD;
                in.ki.dwExtraInfo = kInjectedMarker;
            }
            mask[0].ki.wVk = mask[1].ki.wVk = kMaskVk;
            mask[1].ki.dwFlags = KEYEVENTF_KEYUP;
            mask[2] = key;
            mask[2].ki.dwFlags |= KEYEVENTF_KEYUP;
            SendInput(ARRAYSIZE(mask), mask, sizeof(INPUT));
            PumpRaw(50);
        }
        return holed;
    };
    CHECK(!requestOpensHole(MAKELPARAM(MOUSEEVENTF_LEFTDOWN, 0), false),
          "without the modifier held, a request opens no hole and presses "
          "nothing");
    CHECK(!requestOpensHole(MAKELPARAM(MOUSEEVENTF_LEFTUP, 0), true) &&
              !requestOpensHole(MAKELPARAM(MOUSEEVENTF_LEFTDOWN |
                                               MOUSEEVENTF_MOVE |
                                               MOUSEEVENTF_ABSOLUTE,
                                           0),
                                true),
          "nor with the modifier held, when it is not a drag's press");

    g_settings.modifierClick = ModifierClick::App;
    contentClicks = 0;
    moved = modifierPress(POINT{0, 0});
    CHECK(contentClicks == 2 && moved.x == 0 && moved.y == 0,
          "and a click held for the app goes to the content (%d messages)",
          contentClicks);
    PostThreadMessageW(hookThreadId, WM_QUIT, 0, 0);
    hookThread.join();
    DestroyWindow(content);
    g_settings.modifierClick = ModifierClick::Auto;
    ShowWindow(hwnd, SW_RESTORE);
    PumpRaw(200);
    g_settings.dragModifier = DragModifier::Win;
    g_swallowButtonUp[0] = g_swallowButtonUp[1] = false;

    SetCursorPos(savedCursor.x, savedCursor.y);
    RemoveMessageHooks();
    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// The border color, and the fade between the two of them

// A message sent to a window, the way the hook on sent messages sees it.
static void SendThroughHook(HWND hwnd, UINT message, WPARAM wParam) {
    CWPSTRUCT sent{0, wParam, message, hwnd};
    CallWndProc(HC_ACTION, 0, (LPARAM)&sent);
}

static LRESULT CALLBACK ResetAppBorderOnDeactivate(HWND hwnd, UINT message, WPARAM wParam,
                                                   LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (message == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE) {
        const COLORREF color = DWMWA_COLOR_DEFAULT;
        TestDwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &color, sizeof(color));
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

static void TestBorderAfterAppActivation() {
    printf("\n== application overwrites its border on deactivation ==\n");
    HWND app = CreateTestWindow(L"Hypr app-managed border", false, 220, 220);
    HWND next = CreateTestWindow(L"Hypr next window", false, 420, 220);
    CHECK(app && next, "created the two focus targets");
    if (!app || !next) {
        if (app) DestroyWindow(app);
        if (next) DestroyWindow(next);
        return;
    }
    InstallMessageHookForThread();
    CHECK(SetWindowSubclass(app, ResetAppBorderOnDeactivate, 1, 0),
          "the application can reset its own border");

    const COLORREF active = RGB(0x33, 0xcc, 0xff);
    auto oldActive = g_settings.borderActive.exchange(active);
    auto oldInactive = g_settings.borderInactive.exchange(DWMWA_COLOR_NONE);
    auto oldScope = g_settings.borderFramelessOnly.exchange(false);
    auto oldForeground = std::exchange(g_testForegroundWindow, app);
    TestBorderAttribute border{app};
    g_testBorderAttribute = &border;
    ApplyBorderColor(app, true);
    CHECK(border.color == active, "the application starts with the active color");

    g_testForegroundWindow = next;
    SendMessageW(app, WM_NCACTIVATE, FALSE, -1);
    SendMessageW(app, WM_ACTIVATE, WA_INACTIVE, reinterpret_cast<LPARAM>(next));
    CHECK(border.color == DWMWA_COLOR_DEFAULT, "the application's update restores the system border");
    Pump(50);
    CHECK(border.color == DWMWA_COLOR_NONE, "the configured hidden border wins after deactivation");

    g_testBorderAttribute = nullptr;
    g_testForegroundWindow = oldForeground;
    RestoreBorderColor(app);
    g_settings.borderActive = oldActive;
    g_settings.borderInactive = oldInactive;
    g_settings.borderFramelessOnly = oldScope;
    DestroyWindow(app);
    DestroyWindow(next);
}

static void TestBorderFade() {
    printf("\n== border color fade ==\n");

    const COLORREF kActive = RGB(0x33, 0xcc, 0xff);
    const COLORREF kInactive = RGB(0x20, 0x20, 0x20);
    g_settings.borderActive = kActive;
    g_settings.borderInactive = kInactive;
    g_settings.borderFadeDuration = 300;

    HWND hwnd = CreateTestWindow(L"Hypr border test", false, 220, 220);
    RequestFrameless(hwnd, kActionHide);
    Pump(300);
    CHECK(IsFrameless(hwnd), "the test window has a hidden title bar");
    CHECK(CurrentBorderColor(hwnd) != kColorUntouched,
          "and a border color of ours");
    CHECK(!IsBorderFading(hwnd),
          "taking the frame over sets the color outright");

    // Focus arriving crosses to the other color over time instead of
    // switching, and lands exactly on it.
    ApplyBorderColor(hwnd, false);
    CHECK(CurrentBorderColor(hwnd) == kInactive, "starting from inactive");
    OnWindowActivation(hwnd, true);
    CHECK(IsBorderFading(hwnd), "activation starts a fade");
    Sleep(120);
    COLORREF mid = CurrentBorderColor(hwnd);
    CHECK(mid != kInactive && mid != kActive,
          "which is somewhere in between on the way (0x%06lX)", mid);
    for (int i = 0; i < 40 && IsBorderFading(hwnd); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(hwnd) == kActive,
          "and lands exactly on the active color (0x%06lX)",
          CurrentBorderColor(hwnd));

    // Focus leaving and coming back mid-fade turns the color around from
    // where it is, rather than jumping to the far end first.
    OnWindowActivation(hwnd, false);
    Sleep(100);
    COLORREF turning = CurrentBorderColor(hwnd);
    CHECK(turning != kActive && turning != kInactive,
          "a fade back starts where the color was (0x%06lX)", turning);
    OnWindowActivation(hwnd, true);
    Sleep(40);
    COLORREF returning = CurrentBorderColor(hwnd);
    CHECK(IsBorderFading(hwnd) && returning != kActive,
          "and is turned around again without a jump (0x%06lX)", returning);
    for (int i = 0; i < 40 && IsBorderFading(hwnd); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(hwnd) == kActive,
          "landing on the color the last focus change asked for");

    // Instant when asked for.
    g_settings.borderFadeDuration = 0;
    OnWindowActivation(hwnd, false);
    CHECK(!IsBorderFading(hwnd) && CurrentBorderColor(hwnd) == kInactive,
          "the setting switches the color at once instead");
    g_settings.borderFadeDuration = 300;

    // And instant when there is nothing to fade through: "no border" and the
    // system default are states, not colors.
    ApplyBorderColor(hwnd, true);
    g_settings.borderInactive = DWMWA_COLOR_NONE;
    OnWindowActivation(hwnd, false);
    CHECK(!IsBorderFading(hwnd) &&
              CurrentBorderColor(hwnd) == (COLORREF)DWMWA_COLOR_NONE,
          "no border is not a color to fade to (0x%06lX)",
          CurrentBorderColor(hwnd));
    g_settings.borderInactive = kInactive;

    // An accent border is a real color by the time the fade sees it, so it
    // fades like any other - and it is resolved on the way, not when the
    // settings were read.
    g_settings.borderActive = kColorAccent;
    ApplyBorderColor(hwnd, false);
    // Read once, and compared against that: an accent color picked from the
    // wallpaper moves on its own, and the fade is heading for the one that
    // was there when focus changed.
    COLORREF accentThen = AccentBorderColor();
    OnWindowActivation(hwnd, true);
    CHECK(IsBorderFading(hwnd), "an accent border fades too");
    for (int i = 0; i < 40 && IsBorderFading(hwnd); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(hwnd) == accentThen,
          "and lands on the accent color (0x%06lX, wanted 0x%06lX)",
          CurrentBorderColor(hwnd), accentThen);

    // The accent itself moving re-applies the color at once, without waiting
    // for focus to go anywhere. Both sides are the accent here, so it does
    // not matter which of them this window is entitled to.
    g_settings.borderInactive = kColorAccent;
    WriteBorderColor(hwnd, RGB(1, 2, 3));  // as if the accent had moved
    SendThroughHook(hwnd, WM_DWMCOLORIZATIONCOLORCHANGED, 0);
    CHECK(CurrentBorderColor(hwnd) == AccentBorderColor() &&
              !IsBorderFading(hwnd),
          "an accent change re-applies the border color at once");
    g_settings.borderActive = kActive;
    g_settings.borderInactive = kInactive;

    // A title bar coming back stops the fade: the restore writes the system
    // default, and a color landing after that would stay on the window.
    ApplyBorderColor(hwnd, false);
    OnWindowActivation(hwnd, true);
    CHECK(IsBorderFading(hwnd), "a fade is running");
    RequestFrameless(hwnd, kActionShow);
    Pump(200);
    CHECK(!IsFrameless(hwnd) && !IsBorderFading(hwnd),
          "restoring the title bar stops it");

    // So does the teardown, which waits for it before restoring anything.
    RequestFrameless(hwnd, kActionHide);
    Pump(300);
    ApplyBorderColor(hwnd, false);
    OnWindowActivation(hwnd, true);
    CHECK(IsBorderFading(hwnd), "a fade is running again");
    g_uninitializing = true;
    FinishBorderFades();
    CHECK(!IsBorderFading(hwnd), "and the teardown waits it out");
    g_uninitializing = false;

    RequestFrameless(hwnd, kActionShow);
    Pump(200);
    DestroyWindow(hwnd);
    Pump(100);
    g_settings.borderActive = kColorUntouched;
    g_settings.borderInactive = kColorUntouched;
    g_settings.borderFadeDuration = kDefaultBorderFade;
}

////////////////////////////////////////////////////////////////////////////////
// The Start menu mask, and where it lives
//
// The parts that need no Win key held. What happens at a real release - with
// the thread that armed it busy, or its process gone - is in
// test/mask_busy_probe.cpp, which pops the Start menu when it fails.

static void TestWinMask() {
    printf("\n== Start menu mask ==\n");

    ShutdownKeyboardServer();
    Sleep(100);
    CHECK(!IsShellProcess(), "the harness is not the shell");

    ArmWinMask(false);
    CHECK(!g_winMaskArmed, "a gesture without Win arms nothing");
    ArmWinMask(true);
    Sleep(100);
    CHECK(!g_winMaskArmed,
          "and one whose Win press is already over arms nothing either");

    // The server: a thread of its own with a window any process can find.
    HWND server = StartServer();
    CHECK(server != nullptr, "the mask server starts");
    DWORD pid = 0;
    DWORD serverThread = GetWindowThreadProcessId(server, &pid);
    CHECK(pid == GetCurrentProcessId() &&
              serverThread != GetCurrentThreadId(),
          "on a thread of its own, not the one that asked for it");
    CHECK(StartServer() == server, "and there is only ever one of them");
    bool findable = false;
    for (HWND found = nullptr; (found = FindWindowExW(
                                    HWND_MESSAGE, found, kKeyboardServerClass,
                                    nullptr));) {
        findable = findable || found == server;
    }
    CHECK(findable, "which another process can find by its class");

    // Another mask got to the release first, which is what a Win key-up of
    // our own looks like: stand down with it.
    g_winMaskArmed = g_maskWin = true;
    KBDLLHOOKSTRUCT ours{};
    ours.vkCode = VK_LWIN;
    ours.dwExtraInfo = kInjectedMarker;
    LRESULT passed = LowLevelKeyboardProc(HC_ACTION, WM_KEYUP, (LPARAM)&ours);
    CHECK(passed == 0 && !g_winMaskArmed,
          "a release another mask made stands this one down");

    // With Alt as the modifier, its lone tap is the window's menu, or a XAML
    // app's access keys: the same mask goes in ahead of its release.
    g_winMaskArmed = g_maskAlt = true;
    KBDLLHOOKSTRUCT altUp{};
    altUp.vkCode = VK_LMENU;
    g_testSendInputResult = 3;
    passed = LowLevelKeyboardProc(HC_ACTION, WM_SYSKEYUP, (LPARAM)&altUp);
    g_testSendInputResult = static_cast<UINT>(-1);
    CHECK(passed == 1 && !g_winMaskArmed && !g_maskAlt,
          "an Alt release is masked when the mask is for Alt");
    g_winMaskArmed = g_maskWin = true;
    passed = LowLevelKeyboardProc(HC_ACTION, WM_SYSKEYUP, (LPARAM)&altUp);
    CHECK(passed == 0 && g_winMaskArmed,
          "and left alone when it is for Win");
    g_winMaskArmed = g_maskWin = g_maskAlt = false;

    // Armed on an elevated process's word: the Win press it saw is one this
    // process never sees down, and the mask holds until it is told.
    PostMessageW(server, kMaskArm, kMaskForWin | kMaskOnWord, 0);
    Sleep(150);
    CHECK(g_winMaskArmed && g_maskWin,
          "a mask armed on an elevated process's word holds with Win up here");
    PostMessageW(server, kMaskStandDown, kMaskForWin, 0);
    Sleep(100);
    CHECK(!g_winMaskArmed, "until that process says it had the release");
    PostMessageW(server, kMaskArm, kMaskForWin | kMaskOnWord, 0);
    Sleep(100);
    g_maskOnWordSince = GetTickCount() - kMaskOnWordMaxMs - 1;
    Sleep(150);
    CHECK(!g_winMaskArmed, "or for no longer than a press is ever held");
    PostMessageW(server, kMaskArm, kMaskForWin, 0);
    Sleep(100);
    CHECK(!g_winMaskArmed, "while armed on its own, Win up here arms nothing");

    // A modifier held through a drag repeats into nothing while a move or
    // size loop runs in front - only the ones a drag is done with.
    CHECK(!ForegroundMoveSizeWindow() && !IsModifierRepeatDuringDrag(VK_LWIN),
          "with no loop in front, every repeat goes through");
    UINT savedKeepAspect = g_settings.keepAspectVk;
    UINT savedSnapKey = g_settings.snapModifierVk;
    g_settings.keepAspectVk = VK_SHIFT;
    g_settings.snapModifierVk = VK_CONTROL;
    CHECK(IsDragKey(VK_LWIN) && IsDragKey(VK_RSHIFT) &&
              IsDragKey(VK_LCONTROL) && !IsDragKey(VK_LMENU) &&
              !IsDragKey('A'),
          "the keys a drag is done with: Win, Shift and Ctrl by default");
    g_settings.dragModifier = DragModifier::Alt;
    g_settings.snapModifierVk = 0;
    CHECK(IsDragKey(VK_RMENU) && !IsDragKey(VK_RWIN) &&
              !IsDragKey(VK_RCONTROL),
          "and with Alt as the modifier and no magnet key, Alt and Shift");
    g_settings.dragModifier = DragModifier::Win;
    g_settings.keepAspectVk = savedKeepAspect;
    g_settings.snapModifierVk = savedSnapKey;

    ShutdownKeyboardServer();
    for (int i = 0; i < 40 && IsWindow(server); i++) {
        Sleep(25);
    }
    CHECK(!IsWindow(server), "and the teardown takes the server away");
    {
        std::lock_guard<std::mutex> lock(g_serverMutex);
        CHECK(g_keyboardServer == nullptr && g_serverThreadId == 0,
              "leaving nothing behind for the next one to trip over");
        CHECK(g_keyboardHook == nullptr && g_foregroundHook == nullptr,
              "neither a keyboard hook nor a foreground subscription");
    }
}

////////////////////////////////////////////////////////////////////////////////
// Key bindings seen by the keyboard hook, ahead of Windows' own shortcuts

static std::wstring ForegroundProgram() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    WCHAR path[MAX_PATH] = L"?";
    DWORD len = MAX_PATH;
    if (h) {
        QueryFullProcessImageNameW(h, 0, path, &len);
        CloseHandle(h);
    }
    std::wstring s = path;
    return s.substr(s.find_last_of(L'\\') + 1);
}

static LRESULT KeyThroughHook(UINT vk, bool down) {
    KBDLLHOOKSTRUCT info{};
    info.vkCode = vk;
    return LowLevelKeyboardProc(HC_ACTION, down ? WM_KEYDOWN : WM_KEYUP,
                                (LPARAM)&info);
}

static void SendKey(WORD vk, bool up) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    SendInput(1, &in, sizeof(in));
}

// A key the mod's hooks let by, as they do its own mask: no copy of the mod
// running on this machine takes it.
static void SendMarkedKey(WORD vk, bool up) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
    in.ki.dwExtraInfo = kInjectedMarker;
    SendInput(1, &in, sizeof(in));
}

static void TestKeyBindings(bool noInput) {
    printf("\n== key bindings through the keyboard hook ==\n");

    auto savedShortcuts = SetTestWindowShortcuts({
        {Hotkey{'W', false, false, false, true}, WindowAction::ToggleMaximize},
    });

    HWND hwnd = CreateTestWindow(L"Hypr key binding test", false, 280, 220);
    SetForegroundWindow(hwnd);
    Pump(300);

    CHECK(KeyThroughHook('W', true) == 0 && KeyThroughHook('W', false) == 0,
          "a plain W goes through untouched");

    if (!noInput) {
        // Win held for real, the way the hook sees it held.
        SendKey(VK_LWIN, false);
        Sleep(50);
        CHECK(KeyThroughHook('W', true) == 1, "Win+W is taken");
        CHECK(KeyThroughHook('W', true) == 1, "and so is its auto-repeat");
        CHECK(KeyThroughHook('W', false) == 1, "and its release");
        CHECK(KeyThroughHook('W', false) == 0, "but only that one release");
        SendKey(VK_LWIN, true);
        Pump(800);
        CHECK(IsZoomed(hwnd), "and the window in front did what it is bound to");
        std::wstring fg = ForegroundProgram();
        CHECK(_wcsicmp(fg.c_str(), L"StartMenuExperienceHost.exe") != 0 &&
                  _wcsicmp(fg.c_str(), L"SearchHost.exe") != 0,
              "with Start left shut after Win came up (%ls in front)",
              fg.c_str());
        ShowWindow(hwnd, SW_RESTORE);
        Pump(200);

        // With no window of that kind in front - a frameless popup stands in
        // for the desktop - the binding still keeps Windows' own shortcut
        // away, and does nothing.
        HWND popup = CreateWindowExW(
            0, L"STATIC", L"Hypr popup", WS_POPUP | WS_VISIBLE, 100, 100, 120,
            80, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        SetForegroundWindow(popup);
        Pump(200);
        CHECK(GetForegroundWindow() == popup && !IsFrameWindow(popup),
              "a window with no frame is in front");
        SendKey(VK_LWIN, false);
        Sleep(50);
        CHECK(KeyThroughHook('W', true) == 1 && KeyThroughHook('W', false) == 1,
              "and Win+W is still taken");
        SendKey(VK_LWIN, true);
        Pump(400);
        CHECK(IsWindow(popup) && !IsZoomed(hwnd),
              "with nothing done to any window");
        DestroyWindow(popup);
        SetForegroundWindow(hwnd);
        Pump(200);
    }

    // An elevated process keeps its hook while a window of its own is in
    // front, and only then.
    SetForegroundWindow(hwnd);
    Pump(200);
    FollowForeground(hwnd);
    CHECK(g_keepKeyboardHook && g_keyboardHook != nullptr,
          "a window of this process in front: the hook is in place");
    FollowForeground(FindWindowW(L"Shell_TrayWnd", nullptr));
    CHECK(!g_keepKeyboardHook && g_keyboardHook == nullptr,
          "someone else's window in front: it is gone again");

    SetTestWindowShortcuts(std::move(savedShortcuts));
    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// Win+Tab through the virtual desktops

static GUID RegistryCurrentDesktop() {
    GUID g{};
    HKEY key;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER,
                       L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer"
                       L"\\VirtualDesktops",
                       0, KEY_READ, &key)) {
        DWORD size = sizeof(g);
        RegQueryValueExW(key, L"CurrentVirtualDesktop", nullptr, nullptr,
                         (BYTE*)&g, &size);
        RegCloseKey(key);
    }
    return g;
}

static bool WaitForDesktop(bool changedFrom, GUID desktop, DWORD ms) {
    DWORD end = GetTickCount() + ms;
    while ((int)(end - GetTickCount()) > 0) {
        if ((RegistryCurrentDesktop() != desktop) == changedFrom) {
            return true;
        }
        Sleep(20);
    }
    return false;
}

static int DesktopIndex(GUID desktop) {
    GUID ids[32]{};
    DWORD size = sizeof(ids);
    HKEY key;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER,
                       L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer"
                       L"\\VirtualDesktops",
                       0, KEY_READ, &key)) {
        RegQueryValueExW(key, L"VirtualDesktopIDs", nullptr, nullptr,
                         (BYTE*)ids, &size);
        RegCloseKey(key);
    }
    for (int i = 0; i < (int)(size / sizeof(GUID)); i++) {
        if (ids[i] == desktop) {
            return i + 1;
        }
    }
    return 0;
}

// What the shell's thread gets for Win+Tab: its hotkey's message.
static MSG WinTabHotkey(UINT modifiers = MOD_WIN) {
    MSG msg{};
    msg.message = WM_HOTKEY;
    msg.wParam = 11;
    msg.lParam = MAKELPARAM(modifiers, VK_TAB);
    return msg;
}

// Desktop changes, counted by a thread of their own while presses come.
struct DesktopWatch {
    std::atomic<bool> stop{false};
    std::atomic<int> changes{0};
    std::thread thread;
    void Start() {
        thread = std::thread([this] {
            GUID last = RegistryCurrentDesktop();
            while (!stop) {
                GUID now = RegistryCurrentDesktop();
                if (now != last) {
                    changes++;
                    last = now;
                }
                Sleep(2);
            }
        });
    }
    int Stop() {
        stop = true;
        thread.join();
        return changes;
    }
};

static std::string ForegroundClass() {
    char cls[64] = "";
    GetClassNameA(GetForegroundWindow(), cls, sizeof(cls));
    return GetForegroundWindow() == g_frontHolder ? "the mod's front holder" : cls;
}

static bool WindowOnCurrentDesktopInFront() {
    HWND fg = GetForegroundWindow();
    DWORD cloaked = 0;
    DwmGetWindowAttribute(fg, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    return fg && fg != g_frontHolder && !cloaked &&
           (IsFrameWindow(fg) || fg == GetShellWindow());
}

static bool WaitForFront(bool held, DWORD ms) {
    DWORD end = GetTickCount() + ms;
    while ((int)(end - GetTickCount()) > 0) {
        if ((GetForegroundWindow() == g_frontHolder) == held) {
            return true;
        }
        Sleep(10);
    }
    return false;
}

// A window of the current desktop in front, whoever's holder had it before.
static bool WaitForWindowInFront(DWORD ms) {
    DWORD end = GetTickCount() + ms;
    while ((int)(end - GetTickCount()) > 0) {
        if (WindowOnCurrentDesktopInFront()) {
            return true;
        }
        Sleep(10);
    }
    return false;
}

// An elevated window in front - Windhawk's own, for one - takes no keys from
// the harness: Windows keeps input sent from below away from it. The mod brings
// one forward like any other when it is on top of a desktop.
static bool ElevatedInFront() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) {
        return false;
    }
    bool elevated = true;  // a process whose token is not to be looked at
    HANDLE token = nullptr;
    if (OpenProcessToken(process, TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elevation{};
        DWORD size = 0;
        elevated = GetTokenInformation(token, TokenElevation, &elevation,
                                       sizeof(elevation), &size) &&
                   elevation.TokenIsElevated;
        CloseHandle(token);
    }
    CloseHandle(process);
    return elevated;
}

static void NotCheckedForElevated(const char* what) {
    printf("  (not checked - an elevated window is in front, which takes no "
           "keys from the harness: %s)\n", what);
}

static bool g_makeDesktop;  // --new-desktop

static void TestDesktops(bool noInput) {
    printf("\n== Win+Tab through the virtual desktops ==\n");
    if (noInput) {
        return;
    }
    g_settings.desktopWinTab = true;

    MSG winTab = WinTabHotkey();
    CHECK(!HandleDesktopHotkey(&winTab),
          "with no desktop thread, Win+Tab is left to the shell");
    // With nowhere to go, an empty desktop: the one next to this, or a new
    // one - made here, and taken away again. On a thread of its own, as the
    // desktop thread's, before that thread is up to share the manager with.
    std::thread([] {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (!ConnectDesktopManagers()) {
            printf("  (no desktop manager the mod knows - empty desktops not "
                   "checked)\n");
            CoUninitialize();
            return;
        }
        Desktops desktops;
        int target = -1;
        if (ReadDesktops(&desktops) && desktops.ids.size() > 1) {
            int count = (int)desktops.ids.size();
            int here = (int)(std::find(desktops.ids.begin(), desktops.ids.end(),
                                       desktops.current) -
                             desktops.ids.begin());
            CHECK(FindEmptyTarget(-1, &desktops, &target) &&
                      target == (here + count - 1) % count,
                  "with nowhere to go, it is the desktop next to this one");
        }
        Desktops alone;
        if (!g_makeDesktop) {
            printf("  (making a desktop not checked - --new-desktop does)\n");
        } else if (ReadDesktops(&alone)) {
            // As if this were the only one.
            for (size_t i = 1; i < alone.objects.size(); i++) {
                alone.objects[i]->Release();
            }
            alone.objects.resize(1);
            alone.ids.resize(1);
            size_t before = alone.ids.size();
            Desktops all;
            ReadDesktops(&all);
            size_t had = all.ids.size();
            bool made = FindEmptyTarget(1, &alone, &target);
            Desktops now;
            ReadDesktops(&now);
            CHECK(made && target == (int)before && now.ids.size() == had + 1 &&
                      now.ids.back() == alone.ids.back(),
                  "and with only the one, a new desktop, at the end");
            if (made) {
                // RemoveDesktop, two on from CreateDesktop - one on, in
                // Windows 10's.
                int removeSlot =
                    g_layout->createSlot + (g_layout == &kLayouts[2] ? 1 : 2);
                using Remove =
                    HRESULT(STDMETHODCALLTYPE*)(void*, IUnknown*, IUnknown*);
                IUnknown* current = nullptr;
                for (size_t i = 0; i < now.ids.size(); i++) {
                    if (now.ids[i] == now.current) {
                        current = now.objects[i];
                    }
                }
                Slot<Remove>(g_internalManager, removeSlot)(
                    g_internalManager, alone.objects.back(), current);
                Desktops after;
                ReadDesktops(&after);
                CHECK(after.ids.size() == had, "and it is taken away again");
            }
        }
        ReleaseDesktopManagers();
        CoUninitialize();
    }).join();

    // The harness stands in for the shell: the desktop thread runs here, and
    // the shell's Win+Tab is handed to it the way the shell's thread does.
    StartDesktopThread();
    CHECK(g_desktopThreadId != 0, "the desktop thread is up");
    // With only the one desktop, Win+Tab stays the shell's: Task View.
    GUID ids[32]{};
    DWORD idsSize = sizeof(ids);
    RegGetValueW(HKEY_CURRENT_USER,
                 L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VirtualDesktops",
                 L"VirtualDesktopIDs", RRF_RT_REG_BINARY, nullptr, ids, &idsSize);
    int desktopCount = (int)(idsSize / sizeof(GUID));
    CHECK(SeveralDesktops() == (desktopCount > 1),
          "the desktops are counted where the shell keeps them (%d)", desktopCount);
    MSG other = WinTabHotkey(MOD_WIN | MOD_SHIFT);
    CHECK(!HandleDesktopHotkey(&other), "a hotkey other than Win+Tab is left alone");

    GUID home = RegistryCurrentDesktop();
    CHECK(HandleDesktopHotkey(&winTab), "Win+Tab is taken");
    if (!WaitForDesktop(true, home, 1000)) {
        printf("  (no other desktop with windows on it - switching not "
               "checked)\n");
    } else {
        CHECK(g_layout != nullptr,
              "it goes to another desktop, through the shell's own desktop "
              "manager");
        // A key that is not for switching brings the window on top forward
        // at once, ahead of the key itself; one held for a chord does not.
        Sleep(100);
        if (GetForegroundWindow() == g_frontHolder) {
            BringDesktopForwardForKey(VK_LSHIFT);
            CHECK(GetForegroundWindow() == g_frontHolder,
                  "Shift, which may be for the next switch, leaves the front "
                  "held");
            BringDesktopForwardForKey('A');
            for (int i = 0; i < 50 && !WindowOnCurrentDesktopInFront(); i++) {
                Sleep(10);
            }
            CHECK(WindowOnCurrentDesktopInFront(),
                  "any other key brings the window on top forward at once (%s)",
                  ForegroundClass().c_str());
        } else {
            printf("  (the front was not held here, by a window not the "
                   "shell's - keys not checked)\n");
        }
        WaitForFront(false, 1500);
        Sleep(400);

        // The rest goes through Win+Shift+Tab: a hotkey, the way Win+Tab is
        // one in the shell, and that is what lets the mod hold the front -
        // Windows lets whoever got the last input bring a window forward.
        // The harness holds it, or a copy of the mod in the shell does. Keys
        // stop reaching anything once an elevated window comes forward.
        auto pressTab = [] {
            SendMarkedKey(VK_TAB, false);
            Sleep(40);
            SendMarkedKey(VK_TAB, true);
        };
        bool keysReach = !ElevatedInFront();
        auto checkKeys = [&](bool ok, const char* what) {
            if (!ok && ElevatedInFront()) {
                NotCheckedForElevated(what);
                keysReach = false;
            } else {
                CHECK(ok, "%s", what);
            }
        };
        if (!keysReach) {
            NotCheckedForElevated("Win+Shift+Tab and the presses after it");
        }
        if (keysReach) {
            GUID before = RegistryCurrentDesktop();
            SendMarkedKey(VK_LWIN, false);
            SendMarkedKey(VK_SHIFT, false);
            pressTab();
            bool switched = WaitForDesktop(true, before, 1000);
            Sleep(50);
            // The mod's window holds the front now - unless the shell takes
            // it, which it does from a window that is not its own: the one in
            // the shell is, which test/desktops_in_shell.cpp sees to.
            printf("  in front while Win is down: %s\n", ForegroundClass().c_str());
            SendMarkedKey(VK_SHIFT, true);
            SendMarkedKey(VK_LWIN, true);
            checkKeys(switched, "Win+Shift+Tab goes the other way");
            // Whichever copy of the mod made the switch - this one, or the one
            // in the shell when it holds the hotkey - brings the window
            // forward within a second.
            bool broughtForward = WaitForWindowInFront(1500);
            CHECK(broughtForward,
                  "and the window on top of that desktop brought forward once "
                  "it is up (%s)", ForegroundClass().c_str());
            keysReach = keysReach && !ElevatedInFront();
            Sleep(400);
        }

        if (keysReach) {
            // A burst with Win held: every press switches, at once.
            GUID before = RegistryCurrentDesktop();
            DesktopWatch watch;
            watch.Start();
            constexpr int kPresses = 12;
            SendMarkedKey(VK_LWIN, false);
            SendMarkedKey(VK_SHIFT, false);
            for (int i = 0; i < kPresses; i++) {
                pressTab();
                Sleep(70);
            }
            Sleep(200);
            printf("  in front after a burst, Win still down: %s\n",
                   ForegroundClass().c_str());
            SendMarkedKey(VK_SHIFT, true);
            SendMarkedKey(VK_LWIN, true);
            bool broughtForward = WaitForFront(false, 1500);
            Sleep(1000);  // anything the shell might still do
            int changes = watch.Stop();
            printf("  %d presses from desktop %d: %d desktop changes, ended on %d\n",
                   kPresses, DesktopIndex(before), changes,
                   DesktopIndex(RegistryCurrentDesktop()));
            // Whether the shell undoes any of them is for the shell to say,
            // and the harness is not the shell: that is what
            // test/desktops_in_shell.cpp is for. Here, only what the mod does.
            checkKeys(changes >= kPresses,
                      "a burst of presses with Win held: every press switched");
            CHECK(broughtForward && WindowOnCurrentDesktopInFront(),
                  "and once Win was up, the window on top was brought forward");
            keysReach = keysReach && !ElevatedInFront();
            Sleep(400);
        }

        if (keysReach) {
            // Presses each with a Win of its own, the way one taps
            // Win+Shift+Tab again and again.
            GUID before = RegistryCurrentDesktop();
            DesktopWatch tapWatch;
            tapWatch.Start();
            constexpr int kTaps = 8;
            for (int i = 0; i < kTaps; i++) {
                SendMarkedKey(VK_LWIN, false);
                SendMarkedKey(VK_SHIFT, false);
                pressTab();
                Sleep(40);
                SendMarkedKey(VK_SHIFT, true);
                SendMarkedKey(VK_LWIN, true);
                Sleep(150 + 60 * (i % 4));
            }
            WaitForFront(false, 1500);
            Sleep(1000);
            int changes = tapWatch.Stop();
            printf("  %d taps from desktop %d: %d desktop changes\n", kTaps,
                   DesktopIndex(before), changes);
            checkKeys(changes >= kTaps, "taps one after another: every one switched");
            CHECK(WindowOnCurrentDesktopInFront(),
                  "with the window on top brought forward after the last one");
            Sleep(400);
        }

        // Home again by the shell's Win+Tab, which needs no keys.
        for (int i = 0; i < 6 && RegistryCurrentDesktop() != home; i++) {
            GUID at = RegistryCurrentDesktop();
            HandleDesktopHotkey(&winTab);
            WaitForDesktop(true, at, 1000);
            WaitForFront(false, 1500);
            Sleep(400);
        }
        CHECK(RegistryCurrentDesktop() == home, "back where the harness started");
    }

    // Task View is on Win+Ctrl+Tab, which opens it and closes it again.
    auto pressCtrlWinTab = [] {
        SendMarkedKey(VK_LWIN, false);
        SendMarkedKey(VK_CONTROL, false);
        SendMarkedKey(VK_TAB, false);
        SendMarkedKey(VK_TAB, true);
        SendMarkedKey(VK_CONTROL, true);
        SendMarkedKey(VK_LWIN, true);
    };
    if (ElevatedInFront()) {
        NotCheckedForElevated("Win+Ctrl+Tab");
    } else {
        auto frontClass = [] {
            static WCHAR cls[64];
            cls[0] = 0;
            GetClassNameW(GetForegroundWindow(), cls, ARRAYSIZE(cls));
            return cls;
        };
        printf("  in front before Win+Ctrl+Tab: %ls\n", frontClass());
        pressCtrlWinTab();
        bool opened = false;
        for (int i = 0; i < 150 && !opened; i++) {
            Sleep(10);
            opened = ShellViewUp();
        }
        if (!opened) {
            printf("  and after it: %ls\n", frontClass());
        }
        CHECK(opened, "Win+Ctrl+Tab opens Task View");
        if (opened) {
            Sleep(500);
            CHECK(!HandleDesktopHotkey(&winTab),
                  "while it is up, Win+Tab is left to the shell, which closes it");
            pressCtrlWinTab();
            for (int i = 0; i < 150 && ShellViewUp(); i++) {
                Sleep(10);
            }
            CHECK(!ShellViewUp(), "and Win+Ctrl+Tab again closes it");
            Sleep(300);
        }
    }

    // With one of the shell's views up - a window of Task View's class
    // stands in for it - the desktops are left alone.
    WNDCLASSW viewClass{};
    viewClass.lpfnWndProc = DefWindowProcW;
    viewClass.hInstance = GetModuleHandleW(nullptr);
    viewClass.lpszClassName = L"XamlExplorerHostIslandWindow";
    RegisterClassW(&viewClass);
    HWND view = CreateWindowExW(WS_EX_TOOLWINDOW, L"XamlExplorerHostIslandWindow",
                                L"Task View", WS_POPUP | WS_VISIBLE, 0, 0, 1, 1,
                                nullptr, nullptr, viewClass.hInstance, nullptr);
    Pump(100);
    CHECK(ShellViewUp(), "a shell view is seen to be up");
    CHECK(!HandleDesktopHotkey(&winTab), "and Win+Tab is left to the shell");
    GUID before = RegistryCurrentDesktop();
    PostThreadMessageW(g_desktopThreadId, WM_APP + 2, 1, 0);
    CHECK(!WaitForDesktop(true, before, 800),
          "and a step that comes in all the same switches nothing");
    DestroyWindow(view);
    UnregisterClassW(L"XamlExplorerHostIslandWindow", viewClass.hInstance);
    Pump(100);
    CHECK(!ShellViewUp(), "and once it has gone, the desktops are free again");

    // The real Task View, opened through the shell: its windows are not
    // listed where the harness's own are, and it is in front a moment before
    // it is shown.
    ShellExecuteW(nullptr, L"open",
                  L"shell:::{3080F90E-D7AD-11D9-BD98-0000947B0257}", nullptr,
                  nullptr, SW_SHOWNORMAL);
    bool inFront = false, seenInFront = true, shown = false;
    for (int i = 0; i < 300 && !shown; i++) {
        HWND fg = GetForegroundWindow();
        WCHAR cls[64] = L"";
        if (GetClassNameW(fg, cls, ARRAYSIZE(cls)) &&
            !wcscmp(cls, L"XamlExplorerHostIslandWindow")) {
            inFront = true;
            seenInFront = seenInFront && ShellViewUp();
            shown = IsWindowVisible(fg);
        }
        Sleep(5);
    }
    if (!inFront) {
        printf("  (Task View did not come up - not checked)\n");
    } else {
        CHECK(seenInFront && shown,
              "the real Task View is seen, from the moment it is in front");
        SendKey(VK_ESCAPE, false);
        SendKey(VK_ESCAPE, true);
        for (int i = 0; i < 100 && ShellViewUp(); i++) {
            Sleep(20);
        }
        CHECK(!ShellViewUp(), "and no longer once it has closed");
    }

    auto previousHotkeyFree = [] {
        if (!RegisterHotKey(nullptr, 1, MOD_WIN | MOD_SHIFT | MOD_NOREPEAT,
                            VK_TAB)) {
            return false;
        }
        UnregisterHotKey(nullptr, 1);
        return true;
    };

    // Turned off in the settings, Win+Tab is the shell's again and the
    // mod's two hotkeys are let go of; back on, they are taken again.
    g_settings.desktopWinTab = false;
    DesktopSettingsChanged();
    Sleep(200);
    CHECK(!HandleDesktopHotkey(&winTab), "turned off, Win+Tab is left to the shell");
    bool freeWhenOff = previousHotkeyFree();
    g_settings.desktopWinTab = true;
    DesktopSettingsChanged();
    Sleep(200);
    if (freeWhenOff) {
        CHECK(!previousHotkeyFree(),
              "and Win+Shift+Tab is free while it is off, and taken back after");
    } else {
        printf("  (Win+Shift+Tab is held by a copy of the mod in the shell)\n");
    }

    bool heldBefore = !previousHotkeyFree();
    ShutdownDesktopThread();
    for (int i = 0; i < 40 && g_desktopThreadId; i++) {
        Sleep(25);
    }
    CHECK(!g_desktopThreadId && !g_desktopManager && !g_internalManager &&
              !g_frontHolder,
          "the desktop thread goes, and lets go of the shell and its window");
    if (previousHotkeyFree()) {
        CHECK(heldBefore, "and of the hotkeys it held");
    } else {
        printf("  (Win+Shift+Tab is held by a copy of the mod in the shell)\n");
    }
}

////////////////////////////////////////////////////////////////////////////////
// Which windows the border colors reach

static void TestBorderScope() {
    printf("\n== border color scope ==\n");

    const COLORREF kActive = RGB(0x11, 0x99, 0x44);
    g_settings.borderActive = kActive;
    g_settings.borderInactive = RGB(0x22, 0x22, 0x22);
    g_settings.borderFramelessOnly = false;

    HWND plain = CreateTestWindow(L"Hypr border scope", false, 280, 200);
    CHECK(!IsFrameless(plain), "the window still has its title bar");
    CHECK(IsBorderColorTarget(plain),
          "and the colors apply to it all the same");

    OnWindowActivation(plain, true);
    for (int i = 0; i < 40 && IsBorderFading(plain); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(plain) == kActive,
          "focus paints it the active color (0x%06lX)",
          CurrentBorderColor(plain));

    // Only the windows the mod has taken the title bar from, when asked.
    g_settings.borderFramelessOnly = true;
    CHECK(!IsBorderColorTarget(plain), "the setting takes it back out again");
    RefreshBorderColors();
    CHECK(CurrentBorderColor(plain) == kColorUntouched,
          "and its border goes back to the system's own");
    OnWindowActivation(plain, false);
    CHECK(CurrentBorderColor(plain) == kColorUntouched,
          "with focus no longer painting it either");

    RequestFrameless(plain, kActionHide);
    Pump(300);
    CHECK(IsFrameless(plain) && IsBorderColorTarget(plain),
          "a window with its title bar hidden is still one of them");
    OnWindowActivation(plain, true);
    for (int i = 0; i < 40 && IsBorderFading(plain); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(plain) == kActive, "and is painted again");

    // The title bar coming back takes the color with it, in this mode.
    RequestFrameless(plain, kActionShow);
    Pump(300);
    CHECK(!IsFrameless(plain) && CurrentBorderColor(plain) == kColorUntouched,
          "and loses it when the title bar comes back");

    // The teardown hands every colored window back, wherever it came from.
    g_settings.borderFramelessOnly = false;
    OnWindowActivation(plain, true);
    for (int i = 0; i < 40 && IsBorderFading(plain); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(plain) == kActive, "painted once more");
    CHECK(SnapshotColoredWindows().size() >= 1, "and counted as painted");
    RestoreAllBorderColors();
    CHECK(CurrentBorderColor(plain) == kColorUntouched &&
              SnapshotColoredWindows().empty(),
          "which the teardown undoes for all of them at once");

    // A window that goes away is forgotten about.
    OnWindowActivation(plain, true);
    for (int i = 0; i < 40 && IsBorderFading(plain); i++) {
        Sleep(25);
    }
    CHECK(CurrentBorderColor(plain) != kColorUntouched, "painted again");
    SendThroughHook(plain, WM_NCDESTROY, 0);
    CHECK(CurrentBorderColor(plain) == kColorUntouched,
          "and dropped when the window is destroyed");

    g_settings.borderActive = kColorUntouched;
    g_settings.borderInactive = kColorUntouched;
    CHECK(!BorderColorsWanted(),
          "with no colors set there is nothing to listen for");
    RestoreAllBorderColors();
    DestroyWindow(plain);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// Magnetic edges, and the shape kept while resizing
//
// On a made-up desktop: a neighbour and a work area, with no real windows
// involved, so the rules can be checked exactly rather than against whatever
// happens to be on screen.

static void TestSnapGeometry() {
    printf("\n== magnetic edges ==\n");

    CHECK(ParseSnapMode(L"") == SnapMode::Both, "snap defaults to both");
    CHECK(ParseSnapMode(L"windows") == SnapMode::Windows, "snap windows only");
    CHECK(ParseSnapMode(L"monitor") == SnapMode::Monitor, "snap monitor only");
    CHECK(ParseSnapMode(L"none") == SnapMode::Off, "snap none");
    CHECK(ParseModifierVk(L"", VK_SHIFT) == VK_SHIFT,
          "the shape key defaults to Shift");
    CHECK(ParseModifierVk(L"ctrl", VK_SHIFT) == VK_CONTROL, "shape key ctrl");
    CHECK(ParseModifierVk(L"none", VK_SHIFT) == 0, "shape key off");

    std::vector<int> lines{100, 300};
    CHECK(SnappedEdge(104, lines, 12) == 100, "an edge takes the nearest line");
    CHECK(SnappedEdge(296, lines, 12) == 300, "from either side of it");
    CHECK(SnappedEdge(150, lines, 12) == 150, "and stays put when none is near");

    RECT inset{9, 0, -9, -9};
    RECT window{100, 100, 500, 400};
    RECT frame = WindowToFrame(window, inset);
    CHECK(frame.left == 109 && frame.top == 100 && frame.right == 491 &&
              frame.bottom == 391,
          "the visible frame sits inside the window rectangle");
    RECT back = FrameToWindow(frame, inset);
    CHECK(EqualRect(&back, &window), "and converts back to it exactly");

    SnapMode savedMode = g_settings.snap;
    int savedWindowGap = g_settings.snapWindowGap;
    int savedMonitorGap = g_settings.snapMonitorGap;
    g_settings.snap = SnapMode::Both;
    g_settings.snapWindowGap = 0;
    g_settings.snapMonitorGap = 0;

    SnapState desktop;
    desktop.windows.push_back(RECT{500, 200, 900, 600});
    desktop.monitors.push_back(RECT{0, 0, 1920, 1040});

    RECT moved{294, 300, 494, 500};  // its right edge 6 short of the neighbour
    SnapMovedFrame(desktop, 12, &moved);
    CHECK(moved.right == 500 && moved.left == 300,
          "a moved window lines up with the one beside it (%ld,%ld)", moved.left,
          moved.right);

    g_settings.snapWindowGap = 8;
    RECT gapped{294, 300, 494, 500};
    SnapMovedFrame(desktop, 12, &gapped);
    CHECK(gapped.right == 492, "and leaves the gap it is asked for (%ld)",
          gapped.right);
    g_settings.snapWindowGap = 0;

    RECT apart{294, 30, 494, 120};  // beside it on paper, but nowhere near it
    SnapMovedFrame(desktop, 12, &apart);
    CHECK(apart.right == 494,
          "a window that does not overlap it is left alone (%ld)", apart.right);

    RECT distant{200, 300, 400, 500};
    SnapMovedFrame(desktop, 12, &distant);
    CHECK(distant.right == 400, "and so is one that is simply too far away");

    RECT beside{294, 206, 494, 406};  // put next to it, its top 6 lower
    SnapMovedFrame(desktop, 12, &beside);
    CHECK(beside.right == 500 && beside.top == 200,
          "one put beside it lines up top to top (%ld,%ld)", beside.right,
          beside.top);

    RECT below{506, 606, 706, 806};  // under it, both edges a little off
    SnapMovedFrame(desktop, 12, &below);
    CHECK(below.left == 500 && below.top == 600,
          "and one put under it, left to left (%ld,%ld)", below.left,
          below.top);

    g_settings.snap = SnapMode::Monitor;
    RECT edge{6, 500, 206, 700};
    SnapMovedFrame(desktop, 12, &edge);
    CHECK(edge.left == 0 && edge.right == 200,
          "the edge of the screen pulls it too (%ld)", edge.left);
    RECT neighbourOnly{294, 300, 494, 500};
    SnapMovedFrame(desktop, 12, &neighbourOnly);
    CHECK(neighbourOnly.right == 494,
          "and with windows switched off, another window does not");

    SnapState staggered;
    staggered.monitors = {{0, 0, 1920, 1040}, {400, -900, 2000, 0}};
    RECT onLowerMonitor{394, 200, 594, 450};
    SnapMovedFrame(staggered, 12, &onLowerMonitor);
    CHECK(onLowerMonitor.left == 394,
          "the edge of a different monitor does not snap beyond its span");
    RECT onUpperMonitor{394, -500, 594, -250};
    SnapMovedFrame(staggered, 12, &onUpperMonitor);
    CHECK(onUpperMonitor.left == 400,
          "the same edge still snaps on its own monitor");

    // A resize moves the edges being pulled and no others.
    g_settings.snap = SnapMode::Both;
    RECT sized{100, 300, 494, 500};
    SnapSizedFrame(desktop, WMSZ_RIGHT, 12, &sized);
    CHECK(sized.right == 500 && sized.left == 100,
          "a resize sticks the edge being pulled (%ld,%ld)", sized.left,
          sized.right);
    RECT other{494, 300, 800, 500};
    SnapSizedFrame(desktop, WMSZ_RIGHT, 12, &other);
    CHECK(other.left == 494, "and leaves the one that is not (%ld)", other.left);

    // The shape, when the key for it is held.
    RECT start{0, 0, 400, 200};  // two to one
    RECT corner{0, 0, 600, 260};
    ApplyAspectRatio(WMSZ_BOTTOMRIGHT, start, &corner);
    // The nearest size on the shape's own line to the 600x260 asked for,
    // rather than the one axis or the other taken whole.
    CHECK(corner.right == 584 && corner.bottom == 292,
          "a corner takes the nearest size that keeps the shape (%ldx%ld)",
          corner.right - corner.left, corner.bottom - corner.top);
    CHECK(corner.left == 0 && corner.top == 0,
          "with the corner that is not being held left where it was");

    RECT side{-100, 0, 400, 200};
    ApplyAspectRatio(WMSZ_LEFT, start, &side);
    CHECK(side.left == -100 && side.right == 400 && side.bottom == 250,
          "a side takes the other axis with it (%ldx%ld)",
          side.right - side.left, side.bottom - side.top);

    RECT tall{0, 0, 400, 400};
    ApplyAspectRatio(WMSZ_TOP, start, &tall);
    CHECK(tall.right == 800 && tall.top == 0,
          "and so does the top, from the bottom edge (%ldx%ld)",
          tall.right - tall.left, tall.bottom - tall.top);

    // The size has to move smoothly as the cursor does. Deciding it by
    // whichever axis moved further reads the same most of the time and jumps
    // wherever the two swap places, which is a diagonal line right through
    // the middle of where a corner drag goes.
    int worstJump = 0;
    double worstShape = 2.0;
    RECT previous{};
    for (int step = 0; step <= 40; step++) {
        // A path that crosses that diagonal: mostly downward at first, then
        // mostly rightward.
        RECT proposed{0, 0, 400 + step * 5, 200 + (40 - step) * 5};
        ApplyAspectRatio(WMSZ_BOTTOMRIGHT, start, &proposed);
        double shape = (double)(proposed.right - proposed.left) /
                       (proposed.bottom - proposed.top);
        if (abs(shape - 2.0) > abs(worstShape - 2.0)) {
            worstShape = shape;
        }
        if (step > 0) {
            worstJump = std::max(
                worstJump, (int)abs((proposed.right - proposed.left) -
                                    (previous.right - previous.left)));
        }
        previous = proposed;
    }
    CHECK(worstShape > 1.98 && worstShape < 2.02,
          "the shape is kept at every step of a corner drag (%.3f)",
          worstShape);
    CHECK(worstJump <= 12,
          "and the size follows the cursor without jumping (worst %d px)",
          worstJump);

    // The extra key that decides whether the magnet applies at all.
    UINT savedSnapVk = g_settings.snapModifierVk;
    bool savedHold = g_settings.snapModifierHold;
    CHECK(ParseSnapModifierHold(L""), "the extra key holds by default");
    CHECK(ParseSnapModifierHold(L"hold"), "extra key hold");
    CHECK(!ParseSnapModifierHold(L"suppress"), "extra key suppress");
    g_settings.snap = SnapMode::Both;
    g_settings.snapModifierVk = VK_CONTROL;
    g_settings.snapModifierHold = true;
    CHECK(SnapAllowedWith(true) && !SnapAllowedWith(false),
          "the magnet waits for the extra key when it is set to hold");
    g_settings.snapModifierHold = false;
    CHECK(!SnapAllowedWith(true) && SnapAllowedWith(false),
          "and the key turns it off instead when it is set to suppress");
    g_settings.snapModifierVk = 0;
    CHECK(SnapAllowedWith(false) && SnapAllowedWith(true),
          "with no extra key it is always on");
    g_settings.snap = SnapMode::Off;
    CHECK(!SnapAllowedWith(true), "unless it is switched off altogether");
    g_settings.snapModifierVk = savedSnapVk;
    g_settings.snapModifierHold = savedHold;

    g_settings.snap = savedMode;
    g_settings.snapWindowGap = savedWindowGap;
    g_settings.snapMonitorGap = savedMonitorGap;
}

////////////////////////////////////////////////////////////////////////////////
// Gestures: what a double click is, and what an action does

static RECT FrameOf(HWND hwnd) {
    RECT frame;
    DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &frame,
                          sizeof(frame));
    return frame;
}

static void TestWheelScale() {
    printf("\n== modifier + wheel ==\n");
    int savedStep = g_settings.wheelStep;
    g_settings.wheelStep = 10;
    HWND hwnd = CreateTestWindow(L"Hypr wheel", false, 300, 300);
    RECT before = FrameOf(hwnd);
    int w = before.right - before.left, h = before.bottom - before.top;
    ScaleWindow(hwnd, WHEEL_DELTA);
    RECT up = FrameOf(hwnd);
    int upW = up.right - up.left, upH = up.bottom - up.top;
    CHECK(abs(upW - (int)lround(w * 1.1)) <= 1 && abs(upH - (int)lround(h * 1.1)) <= 1,
          "a notch up makes the window 10%% larger (%dx%d to %dx%d)", w, h, upW,
          upH);
    CHECK(abs((up.left + up.right) - (before.left + before.right)) <= 2 &&
              abs((up.top + up.bottom) - (before.top + before.bottom)) <= 2,
          "around its center");
    ScaleWindow(hwnd, -WHEEL_DELTA);
    RECT back = FrameOf(hwnd);
    CHECK(abs((back.right - back.left) - w) <= 1 &&
              abs((back.bottom - back.top) - h) <= 1,
          "and a notch down takes it back (%ldx%ld)", back.right - back.left,
          back.bottom - back.top);
    for (int i = 0; i < 10; i++) {
        ScaleWindow(hwnd, WHEEL_DELTA);
        ScaleWindow(hwnd, WHEEL_DELTA / 3);
        ScaleWindow(hwnd, -WHEEL_DELTA / 3);
        ScaleWindow(hwnd, -WHEEL_DELTA);
    }
    RECT again = FrameOf(hwnd);
    CHECK(EqualRect(&back, &again),
          "and up and down ten times over, it is where it was, to the pixel "
          "(%ld,%ld %ldx%ld)",
          again.left, again.top, again.right - again.left,
          again.bottom - again.top);

    // Around the cursor instead, as the settings may have it: the point under
    // the cursor stays under it, and the window comes back as it was.
    g_settings.wheelAnchor = WheelAnchor::Cursor;
    const POINT at{again.left + (again.right - again.left) / 4,
                   again.top + (again.bottom - again.top) / 4};
    g_testDragCursor = &at;
    double atX = (double)(at.x - again.left) / (again.right - again.left);
    double atY = (double)(at.y - again.top) / (again.bottom - again.top);
    ScaleWindow(hwnd, 2 * WHEEL_DELTA);
    RECT around = FrameOf(hwnd);
    CHECK(abs(around.left + (int)lround(atX * (around.right - around.left)) - at.x) <= 1 &&
              abs(around.top + (int)lround(atY * (around.bottom - around.top)) - at.y) <= 1 &&
              around.right - around.left > again.right - again.left,
          "around the cursor, the point under it stays there");
    ScaleWindow(hwnd, -2 * WHEEL_DELTA);
    RECT aroundBack = FrameOf(hwnd);
    CHECK(EqualRect(&again, &aroundBack), "and a turn back puts it where it was");
    g_testDragCursor = nullptr;
    g_settings.wheelAnchor = WheelAnchor::CenterOrHold;

    // A turn of the wheel stays with its window, wherever the cursor has got
    // to, until it rests or the modifier comes up.
    {
        RECT away;
        GetWindowRect(hwnd, &away);
        POINT elsewhere{away.right + 200, away.bottom + 200};
        g_wheelRoot = hwnd;
        g_wheelAt = 10000;
        CHECK(WheelTarget(elsewhere, 10000 + 300) == hwnd,
              "a turn goes on with its window, the cursor off it");
        CHECK(WheelTarget(elsewhere, 10000 + kWheelTurnMs + 50) != hwnd,
              "but not once the wheel has rested");
        EndWheelTurn();
        CHECK(WheelTarget(elsewhere, 10000 + 300) != hwnd,
              "nor once the modifier has come up");
    }

    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
    int workW = monitor.rcWork.right - monitor.rcWork.left;
    int workH = monitor.rcWork.bottom - monitor.rcWork.top;
    ScaleWindow(hwnd, 40 * WHEEL_DELTA);
    RECT big = FrameOf(hwnd);
    int bigW = big.right - big.left, bigH = big.bottom - big.top;
    CHECK(bigW <= workW + 1 && bigH <= workH + 1 &&
              (abs(bigW - workW) <= 1 || abs(bigH - workH) <= 1),
          "it grows no larger than the work area (%dx%d in %dx%d)", bigW, bigH,
          workW, workH);
    CHECK(abs(bigW * h - bigH * w) <= std::max(w, h) * 2,
          "and keeps its shape on the way");
    ScaleWindow(hwnd, -60 * WHEEL_DELTA);
    RECT small = FrameOf(hwnd);
    RECT smallWindow;
    GetWindowRect(hwnd, &smallWindow);
    CHECK(small.right - small.left > 0 &&
              (smallWindow.right - smallWindow.left <=
                   GetSystemMetrics(SM_CXMINTRACK) + 1 ||
               smallWindow.bottom - smallWindow.top <=
                   GetSystemMetrics(SM_CYMINTRACK) + 1),
          "and no smaller than it lets itself be sized (%ldx%ld)",
          smallWindow.right - smallWindow.left,
          smallWindow.bottom - smallWindow.top);

    // Notches that came while the window was busy go in one step, to where
    // they would have taken it one by one.
    ScaleWindow(hwnd, -60 * WHEEL_DELTA);
    ScaleWindow(hwnd, 3 * WHEEL_DELTA);
    RECT startFrame = FrameOf(hwnd);
    static int sizes;
    sizes = 0;
    WNDPROC original = (WNDPROC)SetWindowLongPtrW(
        hwnd, GWLP_WNDPROC, (LONG_PTR)(WNDPROC)[](HWND h, UINT m, WPARAM w,
                                                  LPARAM l) -> LRESULT {
            if (m == WM_SIZE) {
                sizes++;
            }
            return CallWindowProcW((WNDPROC)GetPropW(h, L"HyprTestProc"), h, m,
                                   w, l);
        });
    SetPropW(hwnd, L"HyprTestProc", (HANDLE)original);
    InstallMessageHookForThread();
    for (int i = 0; i < 5; i++) {
        PostMessageW(hwnd, g_msgDrag, kDragScale, WHEEL_DELTA);
    }
    Pump(200);
    RECT queued = FrameOf(hwnd);
    int queuedW = queued.right - queued.left;
    int expectW = (int)lround((startFrame.right - startFrame.left) * pow(1.1, 5));
    CHECK(sizes == 1 && abs(queuedW - expectW) <= 1,
          "five notches waiting are one step (%d resizes, %d wide, %d expected)",
          sizes, queuedW, expectW);
    // A touchpad's stream of small turns: the window steps no more often
    // than it can draw, and still ends where the whole stream takes it.
    RECT streamStart = FrameOf(hwnd);
    sizes = 0;
    int total = 0;
    std::atomic<DWORD> lastPost{0};
    std::thread stream([&] {
        DWORD start = GetTickCount();
        while (GetTickCount() - start < 400) {
            PostMessageW(hwnd, g_msgDrag, kDragScale, 12);
            total += 12;
            lastPost = GetTickCount();
            Sleep(5);
        }
    });
    RECT seen = streamStart;
    DWORD lastChange = GetTickCount();
    DWORD until = GetTickCount() + 1000;
    while ((int)(until - GetTickCount()) > 0) {
        Pump(5);
        RECT now = FrameOf(hwnd);
        if (!EqualRect(&now, &seen)) {
            seen = now;
            lastChange = GetTickCount();
        }
    }
    stream.join();
    int streamW = (int)lround((streamStart.right - streamStart.left) *
                              pow(1.1, total / (double)WHEEL_DELTA));
    // The last step may come a step's time after the last turn, and the
    // timer for it, and the clock measuring it, both go by the system tick.
    constexpr long kTickMs = 16;
    CHECK(sizes <= 400 / 40 + 2 &&
              abs((seen.right - seen.left) - streamW) <= 1 &&
              (long)(lastChange - lastPost) <= (long)kScaleStepMs + 2 * kTickMs,
          "a stream of small turns is taken in steps the window can draw "
          "(%d of them), to where the stream takes it (%ld wide, %d expected), "
          "%ld ms after it",
          sizes, seen.right - seen.left, streamW, (long)(lastChange - lastPost));
    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)original);
    RemovePropW(hwnd, L"HyprTestProc");

    ShowWindow(hwnd, SW_MAXIMIZE);
    Pump(100);
    RECT maximized;
    GetWindowRect(hwnd, &maximized);
    ScaleWindow(hwnd, WHEEL_DELTA);
    RECT after;
    GetWindowRect(hwnd, &after);
    CHECK(EqualRect(&maximized, &after), "a maximized window is left alone");
    DestroyWindow(hwnd);
    g_settings.wheelStep = savedStep;
}

static LRESULT CALLBACK IgnoreSystemClose(HWND hwnd, UINT message, WPARAM wParam,
                                          LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (message == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_CLOSE) {
        return 0;
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

static void TestGestures() {
    printf("\n== gestures ==\n");

    CHECK(ParseWindowAction(L"", WindowAction::ToggleMaximize) ==
              WindowAction::ToggleMaximize,
          "the default action is maximize");
    CHECK(ParseWindowAction(L"maximize", WindowAction::ToggleMaximize) ==
              WindowAction::ToggleMaximize,
          "action maximize");
    CHECK(ParseWindowAction(L"titleBar", WindowAction::ToggleMaximize) ==
              WindowAction::ToggleTitleBar,
          "action titleBar");
    CHECK(ParseWindowAction(L"close", WindowAction::ToggleMaximize) ==
              WindowAction::Close, "action close");
    CHECK(ParseWindowAction(L"none", WindowAction::ToggleMaximize) ==
              WindowAction::None, "action none");
    CHECK(ParseWindowAction(L" OFF ", WindowAction::ToggleMaximize) ==
              WindowAction::None, "action off");

    // A binding is a key or a mouse button, with the same parser behind both.
    Hotkey mid = ParseHotkey(L"", kDefaultWindowShortcut);
    CHECK(mid.vk == VK_MBUTTON && mid.win && !mid.ctrl && !mid.alt,
          "an unwritten shortcut means Win+MButton");
    CHECK(ParseHotkey(L"Alt+XButton1", kDefaultWindowShortcut).vk ==
              VK_XBUTTON1,
          "shortcut Alt+XButton1");
    CHECK(ParseHotkey(L"Win+Q", kDefaultWindowShortcut).vk == 'Q',
          "shortcut Win+Q");
    CHECK(ParseHotkey(L"none", kDefaultWindowShortcut).vk == 0,
          "shortcut none turns it off");
    CHECK(IsMouseButtonVk(VK_MBUTTON) && IsMouseButtonVk(VK_XBUTTON2),
          "the mouse buttons are known as buttons");
    CHECK(!IsMouseButtonVk('Q'), "and a key is not one");

    CHECK(ButtonVkForMessage(WM_MBUTTONDOWN, 0) == VK_MBUTTON,
          "a middle press is the middle button");
    CHECK(ButtonVkForMessage(WM_NCMBUTTONUP, HTCAPTION) == VK_MBUTTON,
          "and so is one on the frame");
    CHECK(ButtonVkForMessage(WM_XBUTTONDOWN, MAKEWPARAM(0, XBUTTON2)) ==
              VK_XBUTTON2,
          "the side buttons are told apart");
    CHECK(ButtonVkForMessage(WM_NCXBUTTONDOWN, MAKEWPARAM(HTCLIENT, XBUTTON1)) ==
              VK_XBUTTON1,
          "on the frame as well");
    CHECK(ButtonVkForMessage(WM_MOUSEMOVE, 0) == 0,
          "and a mouse move is no button at all");

    // The whole button path, as an application's message pump sees it. No
    // modifier is held here, so a bare middle click is left alone.
    HWND target = CreateTestWindow(L"Hypr shortcut test", false, 300, 240);
    auto savedShortcuts = SetTestWindowShortcuts({
        {Hotkey{VK_MBUTTON}, WindowAction::ToggleMaximize},
    });

    MSG mdown{target, WM_MBUTTONDOWN, 0, 0, 0, {}};
    ProcessRetrievedMessage(&mdown);
    CHECK(mdown.message == WM_NULL, "a bound middle press is taken");
    MSG mup{target, WM_MBUTTONUP, 0, 0, 0, {}};
    ProcessRetrievedMessage(&mup);
    CHECK(mup.message == WM_NULL, "and so is the release that follows it");
    MSG mup2{target, WM_MBUTTONUP, 0, 0, 0, {}};
    ProcessRetrievedMessage(&mup2);
    CHECK(mup2.message == WM_MBUTTONUP, "but only that one release");
    Pump(400);
    CHECK(IsZoomed(target), "and the action ran on the window under it");

    // And in the low-level hook, which a press reaches whether or not the
    // window under it ever takes it as a message - Task Manager's title bar
    // takes its presses past every queue.
    ShowWindow(target, SW_RESTORE);
    Pump(300);
    RECT targetRect;
    GetWindowRect(target, &targetRect);
    MSLLHOOKSTRUCT ll{};
    ll.pt = {(targetRect.left + targetRect.right) / 2,
             (targetRect.top + targetRect.bottom) / 2};
    ll.time = GetTickCount();
    CHECK(LowLevelMouseProc(HC_ACTION, WM_MBUTTONDOWN, (LPARAM)&ll) == 1,
          "the low-level hook takes a bound middle press itself");
    CHECK(LowLevelMouseProc(HC_ACTION, WM_MBUTTONUP, (LPARAM)&ll) == 1,
          "and the release that follows it");
    CHECK(LowLevelMouseProc(HC_ACTION, WM_MBUTTONUP, (LPARAM)&ll) != 1,
          "but only that one release");
    Pump(400);
    CHECK(IsZoomed(target), "and the action ran on the window under the cursor");
    ShowWindow(target, SW_RESTORE);
    Pump(300);

    SetTestWindowShortcuts({
        {Hotkey{VK_MBUTTON, true}, WindowAction::ToggleMaximize},
    });
    MSG bare{target, WM_MBUTTONDOWN, 0, 0, 0, {}};
    ProcessRetrievedMessage(&bare);
    CHECK(bare.message == WM_MBUTTONDOWN,
          "a press without the modifiers passes through");
    SetTestWindowShortcuts({});
    MSG off{target, WM_MBUTTONDOWN, 0, 0, 0, {}};
    ProcessRetrievedMessage(&off);
    CHECK(off.message == WM_MBUTTONDOWN, "so does one with no action bound");

    SetTestWindowShortcuts(std::move(savedShortcuts));
    DestroyWindow(target);
    Pump(100);

    int savedTime = g_settings.doubleClickTime;
    g_settings.doubleClickTime = 0;
    CHECK(DoubleClickTimeMs() == (int)GetDoubleClickTime(),
          "zero follows the Windows double-click speed (%d ms)",
          DoubleClickTimeMs());
    g_settings.doubleClickTime = 250;
    CHECK(DoubleClickTimeMs() == 250, "a time of its own is used as it is");

    // The recognizer runs on given ticks, so its rules can be checked without
    // waiting out a double-click time for each of them.
    HWND one = (HWND)0x1111, other = (HWND)0x2222;
    POINT pt{500, 500};
    ForgetLastPress();
    CHECK(!IsDoubleClickAt(one, pt, 1000), "one press is not a double click");
    CHECK(IsDoubleClickAt(one, pt, 1200),
          "a second one soon after and in the same place is");
    CHECK(!IsDoubleClickAt(one, pt, 1300),
          "a third click starts over instead of counting again");

    ForgetLastPress();
    IsDoubleClickAt(one, pt, 2000);
    CHECK(!IsDoubleClickAt(one, pt, 2251), "too late is not a double click");

    ForgetLastPress();
    IsDoubleClickAt(one, pt, 3000);
    POINT away{pt.x + GetSystemMetrics(SM_CXDOUBLECLK), pt.y};
    CHECK(!IsDoubleClickAt(one, away, 3100), "and neither is too far away");

    ForgetLastPress();
    IsDoubleClickAt(one, pt, 4000);
    CHECK(!IsDoubleClickAt(other, pt, 4100),
          "nor a click that lands on another window");

    ForgetLastPress();
    IsDoubleClickAt(one, pt, 5000);
    ForgetLastPress();
    CHECK(!IsDoubleClickAt(one, pt, 5100), "a forgotten press counts for none");
    g_settings.doubleClickTime = savedTime;

    // And the actions themselves, asked for the way a gesture asks: posted to
    // the window, carried out on its own thread.
    HWND hwnd = CreateTestWindow(L"Hypr gesture test", false, 260, 260);
    CHECK(!IsZoomed(hwnd), "the window starts out restored");
    RequestWindowAction(hwnd, WindowAction::ToggleMaximize);
    Pump(400);
    CHECK(IsZoomed(hwnd), "the maximize action maximizes it");
    RequestWindowAction(hwnd, WindowAction::ToggleMaximize);
    Pump(400);
    CHECK(!IsZoomed(hwnd), "and the same action restores it again");

    RequestWindowAction(hwnd, ParseWindowAction(L"minimize", WindowAction::None));
    Pump(300);
    CHECK(IsIconic(hwnd), "the minimize action minimizes the window");
    ShowWindow(hwnd, SW_RESTORE);
    Pump(100);

    RequestWindowAction(hwnd, WindowAction::ToggleTitleBar);
    Pump(400);
    CHECK(IsFrameless(hwnd), "the title bar action hides the title bar");
    RequestWindowAction(hwnd, WindowAction::ToggleTitleBar);
    Pump(400);
    CHECK(!IsFrameless(hwnd), "and brings it back");

    CHECK(SetWindowSubclass(hwnd, IgnoreSystemClose, 1, 0),
          "the test window handles the system close command differently");
    SendMessageW(hwnd, WM_SYSCOMMAND, SC_CLOSE, 0);
    CHECK(IsWindow(hwnd), "the system close command leaves the test window open");
    RequestWindowAction(hwnd, WindowAction::Close);
    Pump(400);
    CHECK(!IsWindow(hwnd), "the close action still reaches the window as WM_CLOSE");
    if (IsWindow(hwnd)) {
        DestroyWindow(hwnd);
    }
    Pump(100);

    // Any window Alt+F4 could close closes, frame or not; the rest of the
    // actions still want a frame.
    HWND popup = CreateWindowExW(0, L"HyprlandWindowsTestWnd", L"Hypr popup",
                                 WS_POPUP | WS_VISIBLE, 300, 300, 400, 300,
                                 nullptr, nullptr, GetModuleHandleW(nullptr),
                                 nullptr);
    CHECK(CanTakeAction(popup, WindowAction::Close) &&
              !CanTakeAction(popup, WindowAction::ToggleMaximize),
          "a borderless window may be closed, and only that");
    EnableWindow(popup, FALSE);
    CHECK(!CanTakeAction(popup, WindowAction::Close),
          "but not while disabled, behind a dialog of its own");
    EnableWindow(popup, TRUE);
    CHECK(CanTakeActionUnderCursor(popup, WindowAction::Close),
          "and the mouse may close it too");
    LONG_PTR popupEx = GetWindowLongPtrW(popup, GWL_EXSTYLE);
    SetWindowLongPtrW(popup, GWL_EXSTYLE, popupEx | WS_EX_TOOLWINDOW);
    CHECK(CanTakeAction(popup, WindowAction::Close) &&
              !CanTakeActionUnderCursor(popup, WindowAction::Close) &&
              CanTakeActionUnderCursor(popup, WindowAction::None) ==
                  CanTakeAction(popup, WindowAction::None),
          "but a tool window - a flyout of the shell, say - is the "
          "keyboard's to close, not the mouse's");
    SetWindowLongPtrW(popup, GWL_EXSTYLE, popupEx);
    RequestWindowAction(popup, WindowAction::Close);
    Pump(400);
    CHECK(!IsWindow(popup), "the close action closes the borderless one");

    WNDCLASSW noClose{};
    noClose.style = CS_NOCLOSE;
    noClose.lpfnWndProc = DefWindowProcW;
    noClose.hInstance = GetModuleHandleW(nullptr);
    noClose.lpszClassName = L"HyprlandWindowsNoCloseWnd";
    RegisterClassW(&noClose);
    HWND kept = CreateWindowExW(0, noClose.lpszClassName, L"Hypr no close",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, 300, 300,
                                400, 300, nullptr, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
    CHECK(!CanTakeAction(kept, WindowAction::Close),
          "nor one whose class says CS_NOCLOSE, as Alt+F4 has it");
    DestroyWindow(kept);
    Pump(100);
}

static void TestShortcutConfiguration(bool testFocusedKeyboardHook) {
    printf("\n== shortcut configuration ==\n");
    HWND hwnd = CreateTestWindow(L"Hypr shortcut list test", false, 300, 240);
    auto taken = [hwnd](UINT message, WPARAM wParam = 0, LPARAM lParam = 0) {
        MSG msg{hwnd, message, wParam, lParam, 0, {}};
        ProcessRetrievedMessage(&msg);
        return msg.message == WM_NULL;
    };

    g_testStringSettings = {
        {L"gestures.shortcut", L"MButton"},
        {L"gestures.shortcutAction", L"maximize"},
        {L"gestures.shortcuts[0].shortcut", L"XButton1"},
        {L"gestures.shortcuts[0].action", L"maximize"},
        {L"gestures.shortcuts[1].shortcut", L"XButton1"},
        {L"gestures.shortcuts[1].action", L"titleBar"},
        {L"gestures.shortcuts[2].shortcut", L""},
        {L"gestures.shortcuts[2].action", L"none"},
        {L"gestures.shortcuts[3].shortcut", L"XButton2"},
        {L"gestures.shortcuts[3].action", L"maximize"},
        {L"gestures.shortcuts[4].shortcut", L"F7"},
        {L"gestures.shortcuts[4].action", L"maximize"},
        {L"gestures.shortcuts[5].shortcut", L"F8"},
        {L"gestures.shortcuts[5].action", L"maximize"},
    };
    const WPARAM firstButton = MAKEWPARAM(0, XBUTTON1);
    const WPARAM secondButton = MAKEWPARAM(0, XBUTTON2);
    LoadSettings();
    CHECK(taken(WM_MBUTTONDOWN), "the saved shortcut works before enabling the list");
    CHECK(taken(WM_MBUTTONUP), "the saved mouse shortcut takes its release");
    CHECK(!taken(WM_XBUTTONDOWN, firstButton), "an inactive list does not take input");
    Pump(300);
    CHECK(IsZoomed(hwnd), "the saved assignment ran on the test window");
    ShowWindow(hwnd, SW_RESTORE);
    Pump(200);

    g_testIntSettings[L"gestures.useShortcutList"] = 1;
    LoadSettings();
    CHECK(!taken(WM_MBUTTONDOWN), "enabling the list turns off the previous assignment");
    CHECK(taken(WM_XBUTTONDOWN, firstButton), "the first listed button is active");
    Pump(300);
    CHECK(IsZoomed(hwnd) && !IsFrameless(hwnd), "the first duplicate wins");
    CHECK(taken(WM_XBUTTONDOWN, secondButton), "another button can invoke the same action");
    CHECK(taken(WM_XBUTTONUP, firstButton), "the first button retains its release");
    CHECK(taken(WM_XBUTTONUP, secondButton), "the second button retains its release");
    Pump(300);
    CHECK(!IsZoomed(hwnd), "the other binding runs even after a blank list row");

    CHECK(taken(WM_KEYDOWN, VK_F7), "the same list supplies keyboard bindings");
    CHECK(taken(WM_KEYDOWN, VK_F8), "another shortcut key can be pressed concurrently");
    CHECK(taken(WM_KEYDOWN, VK_F7, 1L << 30), "a taken keyboard repeat stays consumed");
    CHECK(taken(WM_KEYUP, VK_F7), "the first keyboard release is consumed");
    CHECK(taken(WM_KEYUP, VK_F8), "the second keyboard release is consumed");
    Pump(300);
    CHECK(!IsZoomed(hwnd), "only the initial presses perform their actions");

    RECT rect{};
    GetWindowRect(hwnd, &rect);
    MSLLHOOKSTRUCT mouse{};
    mouse.pt = {(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2};
    if (GetAncestor(WindowFromPoint(mouse.pt), GA_ROOT) == hwnd) {
        auto mouseHook = [&mouse](UINT message, WPARAM button) {
            mouse.mouseData = MAKELONG(0, button);
            return LowLevelMouseProc(HC_ACTION, message, (LPARAM)&mouse) == 1;
        };
        CHECK(mouseHook(WM_XBUTTONDOWN, XBUTTON1), "the mouse hook takes the first listed button");
        CHECK(mouseHook(WM_XBUTTONDOWN, XBUTTON2), "the mouse hook takes the other listed button");
        CHECK(mouseHook(WM_XBUTTONUP, XBUTTON1), "the mouse hook takes the first release");
        CHECK(mouseHook(WM_XBUTTONUP, XBUTTON2), "the mouse hook takes the second release");
    } else {
        CHECK(false, "the mouse hook test window is at the test point");
    }
    Pump(300);

    if (testFocusedKeyboardHook) {
        SetForegroundWindow(hwnd);
        if (GetForegroundWindow() == hwnd) {
            CHECK(HandleBindingKey(VK_F7, true), "the keyboard hook takes the first listed key");
            CHECK(HandleBindingKey(VK_F8, true), "the keyboard hook takes the other listed key");
            CHECK(HandleBindingKey(VK_F7, true), "the keyboard hook takes a repeat of the first key");
            CHECK(HandleBindingKey(VK_F8, false), "the keyboard hook takes the second key release");
            CHECK(HandleBindingKey(VK_F7, false), "the keyboard hook takes the first key release");
        } else {
            CHECK(false, "the keyboard hook test window is focused");
        }
    }
    Pump(300);
    CHECK(!IsZoomed(hwnd), "the low-level hook repeats leave the result of the first presses intact");

    g_testStringSettings = {
        {L"gestures.shortcut", L"MButton"},
        {L"gestures.shortcutAction", L"maximize"},
    };
    LoadSettings();
    CHECK(!taken(WM_MBUTTONDOWN), "an empty active list keeps the old shortcut off");
    CHECK(!taken(WM_XBUTTONDOWN, firstButton), "removed list entries stop taking input");

    g_testIntSettings.clear();
    g_testStringSettings.clear();
    LoadSettings();
    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// The release that ends a resize

struct TestDragCommands {
    int moves = 0;
    int resizes = 0;
};

static LRESULT CALLBACK DeclineTestDrag(HWND hwnd, UINT message, WPARAM wp, LPARAM lp,
                                       UINT_PTR, DWORD_PTR data) {
    if (message == WM_SYSCOMMAND) {
        auto& commands = *reinterpret_cast<TestDragCommands*>(data);
        if ((wp & 0xFFF0) == SC_SIZE) {
            ++commands.resizes;
            return 0;
        }
        if ((wp & 0xFFF0) == SC_MOVE) {
            ++commands.moves;
            return 0;
        }
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static void TestResizeRelease() {
    printf("\n== resize release ==\n");

    HWND hwnd = CreateTestWindow(L"Hypr release test", false, 260, 200);
    TestDragCommands commands{};
    if (!hwnd || !SetWindowSubclass(hwnd, DeclineTestDrag, 1,
                                    reinterpret_cast<DWORD_PTR>(&commands))) {
        CHECK(false, "create a window that handles the resize request itself");
        if (hwnd) DestroyWindow(hwnd);
        return;
    }

    InstallMessageHooks();
    const SnapMode previousSnap = g_settings.snap.exchange(SnapMode::Both);
    const POINT pt{300, 240};
    g_testDragCursor = &pt;
    g_testSnapKey = PhysicalButtonVk(true);
    g_testSnapKeyDown = true;
    const int refs0 = g_modRefCount;
    const SHORT leftState = GetKeyState(VK_LBUTTON);
    g_pendingRelease = false;
    const LPARAM position = MAKELPARAM(pt.x, pt.y);
    MSG resize{};
    const bool received = PostMessageW(hwnd, g_msgDrag, kDragResize, position) &&
                          PeekMessageW(&resize, hwnd, g_msgDrag, g_msgDrag, PM_REMOVE);

    CHECK(received && resize.message == g_msgDrag,
          "the application's queue only receives a private request before dispatch");
    CHECK(!g_pendingRelease && g_modRefCount == refs0 && !IsSnapping(hwnd) &&
              !IsDragFading(hwnd) && GetKeyState(VK_LBUTTON) == leftState,
          "no watcher, effects or synthetic button before dispatch");
    if (received) DispatchMessageW(&resize);
    MSG up{};
    CHECK(!PeekMessageW(&up, hwnd, WM_LBUTTONUP, WM_LBUTTONUP, PM_REMOVE),
          "no mouse release is posted before a modal resize loop starts");
    Pump(50);
    CHECK(commands.resizes == 1 && !g_pendingRelease && g_modRefCount == refs0 &&
              !IsSnapping(hwnd) && !IsDragFading(hwnd) && GetKeyState(VK_LBUTTON) == leftState,
          "a declined resize leaves no watcher, pending release, effects or synthetic button");

    MSG delayed{};
    const bool receivedDelayed = PostMessageW(hwnd, g_msgDrag, kDragResize, position) &&
                                 PeekMessageW(&delayed, hwnd, g_msgDrag, g_msgDrag, PM_REMOVE);
    g_testSnapKeyDown = false;
    if (receivedDelayed) DispatchMessageW(&delayed);
    CHECK(receivedDelayed && commands.resizes == 1,
          "a resize dispatched after the right button is released is harmless");

    // Older builds posted action 10 to expire a drag. A queue can retain the
    // marker across an update while the physical primary button is held.
    g_testSnapKey = PhysicalButtonVk(false);
    g_testSnapKeyDown = true;
    MSG oldMarker{};
    const bool receivedMarker = PostMessageW(hwnd, g_msgDrag, 10, 1) &&
                                PeekMessageW(&oldMarker, hwnd, g_msgDrag, g_msgDrag, PM_REMOVE);
    if (receivedMarker) DispatchMessageW(&oldMarker);
    CHECK(receivedMarker && commands.moves == 0,
          "an old expiration marker cannot turn into a move");

    g_testSnapKey = PhysicalButtonVk(true);
    const bool oldRequestPosted = PostMessageW(hwnd, g_msgDrag, kDragResize, position);
    const DWORD oldTick = GetTickCount();
    while (GetTickCount() == oldTick) Sleep(1);
    g_testSnapKeyDown = false;
    MSG rightUp{};
    const bool released = PostMessageW(hwnd, WM_RBUTTONUP, 0, position) &&
                          PeekMessageW(&rightUp, hwnd, WM_RBUTTONUP, WM_RBUTTONUP, PM_REMOVE);
    g_testSnapKeyDown = true;
    MSG rightDown{};
    const bool pressed = PostMessageW(hwnd, WM_RBUTTONDOWN, MK_RBUTTON, position) &&
                         PeekMessageW(&rightDown, hwnd, WM_RBUTTONDOWN, WM_RBUTTONDOWN, PM_REMOVE) &&
                         rightDown.message == WM_RBUTTONDOWN;
    MSG oldRequest{};
    const bool oldRequestRemoved = oldRequestPosted &&
                                   PeekMessageW(&oldRequest, hwnd, g_msgDrag, g_msgDrag, PM_REMOVE);
    if (oldRequestRemoved) DispatchMessageW(&oldRequest);
    CHECK(released && pressed && oldRequestRemoved && commands.resizes == 1,
          "a request still in the queue at release cannot use a later ordinary press");

    while (GetTickCount() == rightUp.time) Sleep(1);
    MSG freshRequest{};
    const bool freshRequestRemoved = PostMessageW(hwnd, g_msgDrag, kDragResize, position) &&
                                     PeekMessageW(&freshRequest, hwnd, g_msgDrag, g_msgDrag, PM_REMOVE);
    if (freshRequestRemoved) DispatchMessageW(&freshRequest);
    CHECK(freshRequestRemoved && commands.resizes == 2,
          "a new resize request queued after the observed release still reaches the window");

    g_testDragCursor = nullptr;
    g_testSnapKeyDown = false;
    g_settings.snap = previousSnap;

    // A flag left over from a resize whose loop never started must not eat
    // the release of the next click.
    g_pendingRelease = true;
    MSG down{hwnd, WM_LBUTTONDOWN, 0, 0, 0, pt};
    ProcessRetrievedMessage(&down);
    CHECK(!g_pendingRelease, "a fresh press clears a stale pending release");
    MSG release{hwnd, WM_LBUTTONUP, 0, 0, 0, pt};
    ProcessRetrievedMessage(&release);
    CHECK(release.message == WM_LBUTTONUP, "so the release passes through");

    DestroyWindow(hwnd);
    Pump(100);
}

////////////////////////////////////////////////////////////////////////////////
// Translucency while dragging, without a drag: what the fade does to a window
// on its own, including the windows it has to leave alone.

// Makes a window composite itself per pixel, the way an app that draws its
// own transparency does, so the fade has something real to stay out of.
static void PaintPerPixel(HWND hwnd) {
    const int side = 8;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = side;
    bi.bmiHeader.biHeight = side;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp =
        CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    memset(bits, 0x80, side * side * 4);  // premultiplied, half transparent
    HGDIOBJ old = SelectObject(mem, bmp);
    POINT src{0, 0};
    SIZE size{side, side};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    CHECK(UpdateLayeredWindow(hwnd, screen, nullptr, &size, mem, &src, 0,
                              &blend, ULW_ALPHA),
          "the window paints its own per-pixel transparency");
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

static void TestDragFade() {
    printf("\n== drag translucency ==\n");

    COLORREF key = 0;
    BYTE alpha = 0;
    DWORD flags = 0;

    HWND hwnd = CreateTestWindow(L"Hypr fade test", false, 200, 200);
    LONG_PTR ex0 = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    BeginDragFade(hwnd, kDragMove);
    CHECK(IsDragFading(hwnd), "a drag arms the fade");
    CHECK(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_LAYERED,
          "and makes the window layered");
    CHECK(GetLayeredWindowAttributes(hwnd, &key, &alpha, &flags) &&
              (flags & LWA_ALPHA),
          "with an alpha of its own to animate (0x%lX)", flags);

    // No button is held here, so the drag is over before it began and the
    // window's thread - this one - is asked to take the style back off.
    for (int i = 0; i < 20 && IsDragFading(hwnd); i++) {
        Pump(100);
    }
    CHECK(!IsDragFading(hwnd), "a drag with no button held ends the fade");
    CHECK(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) == ex0,
          "and leaves the window's styles as they were");
    DestroyWindow(hwnd);
    Pump(100);

    // A window that is already translucent keeps its own alpha and its own
    // layered style; the fade is relative to what it had.
    HWND translucent = CreateTestWindow(L"Hypr fade test 2", false, 240, 240);
    SetWindowLongPtrW(
        translucent, GWL_EXSTYLE,
        GetWindowLongPtrW(translucent, GWL_EXSTYLE) | WS_EX_LAYERED);
    SetLayeredWindowAttributes(translucent, 0, 180, LWA_ALPHA);
    Pump(100);
    BeginDragFade(translucent, kDragMove);
    CHECK(IsDragFading(translucent), "an already translucent window fades too");
    CHECK(DragAlphaFor(180, g_settings.dragOpacity) < 180,
          "to less than it was");
    for (int i = 0; i < 20 && IsDragFading(translucent); i++) {
        Pump(100);
    }
    CHECK(GetLayeredWindowAttributes(translucent, &key, &alpha, &flags) &&
              alpha == 180,
          "and gets its own alpha back afterwards (%d)", (int)alpha);
    CHECK(GetWindowLongPtrW(translucent, GWL_EXSTYLE) & WS_EX_LAYERED,
          "with the layered style it brought itself left alone");
    DestroyWindow(translucent);
    Pump(100);

    // A window that paints its own transparency is not touched at all: a flat
    // alpha replaces what it drew, and makes its next UpdateLayeredWindow
    // fail on top of that.
    HWND perPixel = CreateTestWindow(L"Hypr fade test 3", false, 280, 280);
    SetWindowLongPtrW(perPixel, GWL_EXSTYLE,
                      GetWindowLongPtrW(perPixel, GWL_EXSTYLE) | WS_EX_LAYERED);
    CHECK(GetLayeredWindowAttributes(perPixel, &key, &alpha, &flags) && !flags,
          "a freshly layered window reports no attributes set (0x%lX)", flags);
    BeginDragFade(perPixel, kDragMove);
    CHECK(!IsDragFading(perPixel),
          "which the fade stays out of - the app may be about to paint it");
    PaintPerPixel(perPixel);
    CHECK(!GetLayeredWindowAttributes(perPixel, &key, &alpha, &flags),
          "and once it has, there is nothing to read at all");
    BeginDragFade(perPixel, kDragMove);
    CHECK(!IsDragFading(perPixel), "which the fade stays out of as well");
    DestroyWindow(perPixel);
    Pump(100);

    HWND modes = CreateTestWindow(L"Hypr fade test 4", false, 320, 320);
    g_settings.dragTranslucency = DragTranslucency::Off;
    BeginDragFade(modes, kDragMove);
    CHECK(!IsDragFading(modes), "the setting turns the fade off");

    g_settings.dragTranslucency = DragTranslucency::MoveOnly;
    BeginDragFade(modes, kDragResize);
    CHECK(!IsDragFading(modes), "move-only leaves a resize opaque");

    g_settings.dragTranslucency = DragTranslucency::Both;
    g_settings.dragOpacity = 100;
    BeginDragFade(modes, kDragMove);
    CHECK(!IsDragFading(modes), "and so does an opacity of 100%%");
    CHECK(!(GetWindowLongPtrW(modes, GWL_EXSTYLE) & WS_EX_LAYERED),
          "none of them touches the window");

    // Move-only still fades a move, which is the point of it.
    g_settings.dragOpacity = kDefaultDragOpacity;
    g_settings.dragTranslucency = DragTranslucency::MoveOnly;
    BeginDragFade(modes, kDragMove);
    CHECK(IsDragFading(modes), "move-only still fades a move");
    for (int i = 0; i < 20 && IsDragFading(modes); i++) {
        Pump(100);
    }
    g_settings.dragTranslucency = DragTranslucency::Both;
    DestroyWindow(modes);
    Pump(100);
}

// A drag still going when the mod unloads. The window is on a thread of its
// own with the real message hook on it, since the teardown waits for that
// thread to put the window back, and the button is held for real, since that
// is what keeps the fade going.
static void TestDragFadeAtUnload() {
    printf("\n== drag translucency at unload ==\n");

    HWND dragged = nullptr;
    HANDLE created = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE pressed = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE fading = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::atomic<bool> stop{false};
    std::thread owner([&] {
        dragged = CreateTestWindow(L"Hypr fade at unload", false, 360, 360);
        SetEvent(created);
        WaitForSingleObject(pressed, 5000);
        BeginDragFade(dragged, kDragMove);
        SetEvent(fading);
        while (!stop) {
            PumpRaw(20);
        }
        DestroyWindow(dragged);
        PumpRaw(50);
    });
    WaitForSingleObject(created, 5000);
    InstallMessageHooks();

    RECT wr{};
    GetWindowRect(dragged, &wr);
    SetCursorPos((wr.left + wr.right) / 2, (wr.top + wr.bottom) / 2);
    Sleep(50);
    SendMouse(MOUSEEVENTF_LEFTDOWN);
    SetEvent(pressed);
    WaitForSingleObject(fading, 5000);
    Sleep(300);
    CHECK(IsDragFading(dragged) &&
              (GetWindowLongPtrW(dragged, GWL_EXSTYLE) & WS_EX_LAYERED),
          "a window being dragged when the mod unloads is layered");

    Wh_ModBeforeUninit();
    bool styleBack = !(GetWindowLongPtrW(dragged, GWL_EXSTYLE) & WS_EX_LAYERED);
    bool untracked = !IsDragFading(dragged);
    SendMouse(MOUSEEVENTF_LEFTUP);
    // Uninit is one-way for the mod, but the harness carries on afterwards.
    g_uninitializing = false;
    CHECK(styleBack && untracked,
          "and its own thread takes the style back off before the hook goes");

    stop = true;
    owner.join();
    CloseHandle(created);
    CloseHandle(pressed);
    CloseHandle(fading);
}

////////////////////////////////////////////////////////////////////////////////

struct TeardownTestEvents {
    HANDLE ready;
    HANDLE resume;
};

static constexpr UINT kTestBlockWindowMessage = WM_APP + 0x419;

static LRESULT CALLBACK BlockInsideWindowHandler(HWND hwnd, UINT message, WPARAM wp, LPARAM lp,
                                                UINT_PTR, DWORD_PTR data) {
    if (message == kTestBlockWindowMessage) {
        auto& events = *reinterpret_cast<TeardownTestEvents*>(data);
        SetEvent(events.ready);
        WaitForSingleObject(events.resume, INFINITE);
        return 0;
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

enum class ShutdownTestMode { Busy, InsideCallback, Responsive, Windowless, LateWindow, MouseReplay };

static void TestMouseReplayAtShutdown() {
    printf("\n== pending mouse releases at teardown ==\n");
    HWND hwnd = CreateTestWindow(L"Hypr mouse replay teardown", false, 120, 120);
    if (!hwnd) {
        CHECK(false, "create the mouse replay test window");
        return;
    }

    for (bool freshPress : {true, false}) {
        g_uninitializing = false;
        MSLLHOOKSTRUCT mouse{};
        mouse.dwExtraInfo = kReplayMarker;
        const LPARAM input = reinterpret_cast<LPARAM>(&mouse);
        g_taken[0] = {true, true, GetTickCount(), hwnd};
        g_taken[1] = {true, true, GetTickCount(), hwnd};
        const bool left = LowLevelMouseProc(HC_ACTION, WM_LBUTTONDOWN, input) == 0;
        const bool right = LowLevelMouseProc(HC_ACTION, WM_RBUTTONDOWN, input) == 0;
        CHECK(left && right, "two forwarded replays owe their respective releases");

        g_uninitializing = true;
        if (freshPress) {
            mouse.dwExtraInfo = 0;
            CHECK(LowLevelMouseProc(HC_ACTION, WM_LBUTTONDOWN, input) == 0,
                  "shutdown forwards a new physical press");
        }
        TestMouseInjection release{};
        g_testMouseInjection = &release;
        FlushLateMouseReleases();
        g_testMouseInjection = nullptr;
        const DWORD expected = freshPress ? MOUSEEVENTF_RIGHTUP
                                          : (MOUSEEVENTF_LEFTUP | MOUSEEVENTF_RIGHTUP);
        CHECK(release.flags == expected,
              "teardown releases only the buttons with pending ups (flags=%lu)", release.flags);
        CHECK(release.calls == 1,
              "teardown submits all pending ups in one input batch (calls=%u)", release.calls);
    }

    DestroyWindow(hwnd);
}

static void TestWindowlessTeardown() {
    printf("\n== teardown after the owner's last window closes ==\n");
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE pump = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready || !pump) {
        CHECK(false, "create the windowless teardown synchronization events");
        if (ready) CloseHandle(ready);
        if (pump) CloseHandle(pump);
        return;
    }

    DWORD ownerId = 0;
    UINT_PTR timer = 0;
    unsigned escapedTimers = 0;
    std::atomic<bool> runLoop{};
    std::thread owner([&] {
        HWND hwnd = CreateTestWindow(L"Hypr windowless teardown test", false, 120, 120);
        if (hwnd) {
            ownerId = GetCurrentThreadId();
            InstallMessageHookForThread();
            g_lastScaleStep = GetTickCount();
            MSG scale{hwnd, g_msgDrag, kDragScale, WHEEL_DELTA};
            HandleDragRequest(&scale);
            timer = g_pendingScale.timer;
            DestroyWindow(hwnd);
        }
        SetEvent(ready);
        WaitForSingleObject(pump, INFINITE);
        if (runLoop) {
            MSG message{};
            while (GetMessageW(&message, nullptr, 0, 0) > 0) {
                if (!message.hwnd && message.message == WM_TIMER && message.wParam == timer) {
                    ++escapedTimers;
                }
                DispatchMessageW(&message);
            }
        }
    });

    const bool readyInTime = WaitForSingleObject(ready, 4000) == WAIT_OBJECT_0;
    CHECK(readyInTime && timer, "the owner scheduled a wheel timer before closing its last window");
    if (readyInTime && timer) {
        Wh_ModBeforeUninit();
        runLoop = true;
        SetEvent(pump);
        Wh_ModUninit();
        CHECK(!g_deferredTeardown, "a responsive windowless owner can acknowledge teardown");
        Sleep(120);
    }
    SetEvent(pump);
    if (runLoop) PostThreadMessageW(ownerId, WM_QUIT, 0, 0);
    owner.join();
    CHECK(escapedTimers == 0, "the wheel timer leaves no messages after teardown");
    CloseHandle(pump);
    CloseHandle(ready);
}

static void TestStalledCallbackOwnerTeardown() {
    printf("\n== teardown with a stalled windowless callback owner ==\n");
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE resume = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE finished = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready || !resume || !finished) {
        CHECK(false, "create the stalled owner synchronization events");
        if (ready) CloseHandle(ready);
        if (resume) CloseHandle(resume);
        if (finished) CloseHandle(finished);
        return;
    }

    bool registered = false;
    std::thread owner([&] {
        registered = RecordModCallbackThread();
        SetEvent(ready);
        WaitForSingleObject(resume, INFINITE);
    });
    const bool readyInTime = WaitForSingleObject(ready, 4000) == WAIT_OBJECT_0;
    CHECK(readyInTime && registered, "register a live thread that cannot service a cleanup request");
    if (readyInTime && registered) {
        Wh_ModBeforeUninit();
        std::thread worker([&] {
            DeferredWindowTeardownThread(nullptr);
            SetEvent(finished);
        });
        CHECK(WaitForSingleObject(finished, 2500) == WAIT_OBJECT_0,
              "the deferred worker stops while the windowless owner is still alive");
        SetEvent(resume);
        owner.join();
        worker.join();
    } else {
        SetEvent(resume);
        owner.join();
    }
    CloseHandle(finished);
    CloseHandle(resume);
    CloseHandle(ready);
}

static void TestWindowTeardown(ShutdownTestMode mode) {
    printf("\n== teardown with a busy window thread ==\n");
    const bool insideCallback = mode == ShutdownTestMode::InsideCallback;
    const bool responsive = mode == ShutdownTestMode::Responsive;
    const bool lateWindow = mode == ShutdownTestMode::LateWindow;
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE resume = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ready || !resume) {
        CHECK(false, "create the teardown test synchronization events");
        if (ready) CloseHandle(ready);
        if (resume) CloseHandle(resume);
        return;
    }

    TeardownTestEvents events{ready, resume};
    std::atomic<HWND> window{};
    std::atomic<bool> restored{};
    std::thread owner([&] {
        HWND hwnd = CreateTestWindow(L"Hypr busy teardown test", false, 120, 120);
        const bool blockHandlerInstalled = !insideCallback ||
            (hwnd && SetWindowSubclass(hwnd, BlockInsideWindowHandler, 22,
                                       reinterpret_cast<DWORD_PTR>(&events)));
        if (hwnd && blockHandlerInstalled && MakeFrameless(hwnd, false)) window = hwnd;
        if (window) {
            if (insideCallback) {
                SendMessageW(hwnd, kTestBlockWindowMessage, 0, 0);
            } else {
                SetEvent(ready);
                if (!responsive) WaitForSingleObject(resume, INFINITE);
            }
            if (responsive) {
                while (WaitForSingleObject(resume, 0) == WAIT_TIMEOUT) Pump(20);
            }
            for (int attempt = 0; IsFrameless(hwnd) && attempt < 20; ++attempt) {
                Pump(50);
            }
            restored = !IsFrameless(hwnd);
        } else {
            SetEvent(ready);
        }
        if (hwnd) DestroyWindow(hwnd);
    });

    const bool created = WaitForSingleObject(ready, 4000) == WAIT_OBJECT_0 && window;
    CHECK(created, "a frameless window is published before its UI thread blocks");
    if (created) {
        std::atomic<bool> teardownReturned{};
        std::thread unload([&] {
            Wh_ModBeforeUninit();
            Wh_ModUninit();
            teardownReturned = true;
        });
        for (int attempt = 0; !teardownReturned && attempt < 160; ++attempt) Sleep(10);
        CHECK(teardownReturned, "teardown returns without waiting for the owner's test event");
        if (responsive) {
            CHECK(teardownReturned && !g_deferredTeardown && !IsFrameless(window),
                  "a responsive owner acknowledges cleanup without retaining the module");
        } else if (lateWindow) {
            bool workerStopped = false;
            const auto deadline = GetTickCount64() + 2500;
            while (GetTickCount64() < deadline) {
                {
                    std::lock_guard lock(g_messageHooksMutex);
                    workerStopped = g_teardownProofAbandoned;
                }
                if (workerStopped) {
                    break;
                }
                Sleep(20);
            }
            CHECK(workerStopped && IsFrameless(window),
                  "the worker stops without changing a window on a stalled owner");
        } else if (teardownReturned) {
            HWND late = CreateTestWindow(L"Hypr late registration test", false, 160, 160);
            g_settings.snap = SnapMode::Both;
            if (late) BeginDragSnap(late, kDragMove, {170, 170});
            CHECK(late && !MakeFrameless(late, false) && !IsFrameless(late) && !IsSnapping(late),
                  "late attempts cannot publish a frame or snap subclass after shutdown");
            if (late) DestroyWindow(late);
        }
        SetEvent(resume);
        unload.join();
    } else {
        SetEvent(resume);
    }
    owner.join();
    CHECK(restored, "the owner thread restores its title bar");
    CloseHandle(resume);
    CloseHandle(ready);
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    printf("harness start\n");
    bool dpiUnaware = false, noInput = false, onlyDesktops = false;
    bool onlyGestures = false, onlyTopEdge = false, onlyTitleBarFade = false;
    bool onlyCaptionPanel = false, onlyAutoHide = false, onlyReview = false, onlyBorder = false;
    bool onlyShutdown = false, onlyStalledShutdown = false;
    ShutdownTestMode shutdownMode = ShutdownTestMode::Busy;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--dpi-unaware")) dpiUnaware = true;
        if (!strcmp(argv[i], "--no-input")) noInput = true;
        if (!strcmp(argv[i], "--desktops")) onlyDesktops = true;
        if (!strcmp(argv[i], "--gestures")) onlyGestures = true;
        if (!strcmp(argv[i], "--top-edge")) onlyTopEdge = true;
        if (!strcmp(argv[i], "--title-bar-fade")) onlyTitleBarFade = true;
        if (!strcmp(argv[i], "--caption-panel")) onlyCaptionPanel = true;
        if (!strcmp(argv[i], "--auto-hide")) onlyAutoHide = true;
        if (!strcmp(argv[i], "--review")) onlyReview = true;
        if (!strcmp(argv[i], "--border")) onlyBorder = true;
        if (!strcmp(argv[i], "--shutdown")) onlyShutdown = true;
        if (!strcmp(argv[i], "--shutdown-active")) {
            onlyShutdown = true;
            shutdownMode = ShutdownTestMode::InsideCallback;
        }
        if (!strcmp(argv[i], "--shutdown-responsive")) {
            onlyShutdown = true;
            shutdownMode = ShutdownTestMode::Responsive;
        }
        if (!strcmp(argv[i], "--shutdown-windowless")) {
            onlyShutdown = true;
            shutdownMode = ShutdownTestMode::Windowless;
        }
        if (!strcmp(argv[i], "--shutdown-stalled")) {
            onlyStalledShutdown = true;
        }
        if (!strcmp(argv[i], "--shutdown-late-window")) {
            onlyShutdown = true;
            shutdownMode = ShutdownTestMode::LateWindow;
        }
        if (!strcmp(argv[i], "--shutdown-mouse")) {
            onlyShutdown = true;
            shutdownMode = ShutdownTestMode::MouseReplay;
        }
        if (!strcmp(argv[i], "--new-desktop")) g_makeDesktop = true;
    }
    if (!dpiUnaware) {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
    g_outDir = OutDirNextToExe();
    CreateDirectoryA(g_outDir.c_str(), nullptr);
    if (dpiUnaware) {
        g_outDir += "unaware_";
    }

    if (RealModLoaded()) {
        printf("note: the real hyprland-windows mod is injected into this "
               "process; test windows ask it to restore their title bars\n");
    }

    Wh_ModInit();  // registers the message, settings come from stubs
    if (onlyStalledShutdown) {
        TestStalledCallbackOwnerTeardown();
        printf("\n%d passed, %d failed\n", g_passes, g_failures);
        return g_failures ? 1 : 0;
    }
    g_settings.topEdgeResize = true;
    g_settings.dragModifier = DragModifier::Win;
    // Off for the tests that check where a drag put a window: whatever else
    // is on this desktop would otherwise have a say in it.
    g_settings.snap = SnapMode::Off;

    if (onlyDesktops || onlyGestures || onlyTopEdge || onlyTitleBarFade ||
        onlyCaptionPanel || onlyAutoHide || onlyReview || onlyBorder || onlyShutdown) {
        if (onlyShutdown && shutdownMode == ShutdownTestMode::MouseReplay) {
            TestMouseReplayAtShutdown();
        } else if (onlyShutdown && shutdownMode == ShutdownTestMode::Windowless) {
            TestWindowlessTeardown();
        } else if (onlyShutdown) {
            TestWindowTeardown(shutdownMode);
        } else if (onlyReview) {
            TestInputHostWindowProtection();
            TestReviewedWindowBehavior();
            TestReviewedWindowOwnership();
            TestSnapGeometry();
        } else if (onlyBorder) {
            TestBorderAfterAppActivation();
            TestBorderFade();
            TestBorderScope();
        } else if (onlyAutoHide) {
            TestProgramListMatching();
            TestAutoHide();
        } else if (onlyCaptionPanel) {
            TestCaptionPanel();
        } else if (onlyTitleBarFade) {
            TestTitleBarDragFade();
        } else if (onlyTopEdge) {
            TestTopEdgeDrag();
            TestChildInTopEdge();
            TestForeignThreadClient();
        } else if (onlyGestures) {
            TestGestures();
            TestShortcutConfiguration(!noInput);
        } else {
            TestDesktops(noInput);
        }
        printf("\n%d passed, %d failed\n", g_passes, g_failures);
        return g_failures ? 1 : 0;
    }
    TestParsers();
    TestInputHostWindowProtection();
    TestFramelessGeometry(false, MenuBarMode::Hide);
    TestFramelessGeometry(true, MenuBarMode::Hide);
    TestFramelessGeometry(true, MenuBarMode::KeepMenu);
    TestTopEdgeDrag();
    TestChildInTopEdge();
    TestForeignThreadClient();
    g_settings.topEdgeResize = true;
    g_settings.snap = SnapMode::Off;
    TestHiddenMenuBar();
    TestMessageHook();
    TestReusedThreadId();
    TestAutoHide();
    TestBorderAfterAppActivation();
    TestBorderFade();
    TestBorderScope();
    TestReviewedWindowOwnership();
    TestWinMask();
    TestKeyBindings(noInput);
    TestDesktops(noInput);
    TestSnapGeometry();
    TestGestures();
    TestWheelScale();
    TestResizeRelease();
    TestDragFade();
    if (!noInput) {
        TestMoveResize();
        TestDragFadeAtUnload();
    }
    TestShortcutConfiguration(!noInput);
    TestTitleBarDragFade();
    TestReviewedWindowBehavior();
    TestCaptionPanel();

    printf("\n%d passed, %d failed\n", g_passes, g_failures);
    return g_failures ? 1 : 0;
}
