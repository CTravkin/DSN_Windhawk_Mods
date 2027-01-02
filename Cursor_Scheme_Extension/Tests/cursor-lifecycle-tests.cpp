#include <windhawk_api.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <future>
#include <memory>
#include <new>
#include <string>

HCURSOR WINAPI ObservedSetCursor(HCURSOR cursor);
HWND HostLookupReentry();
unsigned ownModuleReferences;
unsigned threadHookRegistrations;
unsigned backgroundThreadStarts;
unsigned helperWindowCreates;
bool simulateHostLookup;
bool reenterHostLookup;
unsigned fullWindowScans;
ULONGLONG simulatedTime = 1000;
HWND simulatedWindowAtPointer;
HWND observedHostRoot;
HWND simulatedPointerOwner;
HWND observerFixture;
unsigned observerLookups;
unsigned observerPositions;
UINT observerTestMessage;
unsigned observerFrames;
bool simulateSystemSelector;
bool rejectSystemSelector;
HCURSOR simulatedSystemSelector;
std::wstring simulatedSystemSelectorPath;
std::wstring systemSelectorLoadTrigger;
HCURSOR pendingSystemSelector;
unsigned systemSelectorWrites;
unsigned systemSelectorReads;
unsigned systemSelectorFileLoads;
bool throwOnPersonSelectorRead;

BYTE simulatedAccent;
LSTATUS WINAPI TestRegGetValue(HKEY key, PCWSTR subkey, PCWSTR value, DWORD flags,
                               LPDWORD type, PVOID buffer, LPDWORD bytes) {
    if (simulatedAccent && value && std::wstring_view(value) == L"AccentPalette" &&
        buffer && bytes && *bytes >= 16) {
        std::memset(buffer, 0, 16);
        static_cast<BYTE*>(buffer)[12] = simulatedAccent;
        *bytes = 16;
        return ERROR_SUCCESS;
    }
    if (simulateSystemSelector && throwOnPersonSelectorRead && value && std::wstring_view(value) == L"Person") {
        throwOnPersonSelectorRead = false;
        throw std::bad_alloc();
    }
    if (!simulateSystemSelector || key != HKEY_CURRENT_USER || !subkey || !value ||
        std::wstring_view(subkey) != L"Control Panel\\Cursors" ||
        std::wstring_view(value) != L"Pin") {
        return RegGetValueW(key, subkey, value, flags, type, buffer, bytes);
    }
    const DWORD required = DWORD((simulatedSystemSelectorPath.size() + 1) * sizeof(wchar_t));
    const auto available = *bytes;
    *bytes = required;
    if (available < required) {
        return ERROR_MORE_DATA;
    }
    std::memcpy(buffer, simulatedSystemSelectorPath.c_str(), required);
    return ERROR_SUCCESS;
}

unsigned cursorGroupScans;
BOOL WINAPI TestResourceNames(HMODULE module, LPCWSTR type, ENUMRESNAMEPROCW fn, LONG_PTR data) {
    if (type == RT_GROUP_CURSOR) ++cursorGroupScans;
    return EnumResourceNamesW(module, type, fn, data);
}

unsigned cursorResourceLoads;
HANDLE WINAPI TestLoadImage(HINSTANCE module, LPCWSTR name, UINT type, int width,
                            int height, UINT flags) {
    if (module && type == IMAGE_CURSOR && !flags) ++cursorResourceLoads;
    if (simulateSystemSelector && (flags & LR_LOADFROMFILE)) ++systemSelectorFileLoads;
    if (pendingSystemSelector && (flags & LR_LOADFROMFILE) && name == systemSelectorLoadTrigger) {
        if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
        simulatedSystemSelector = pendingSystemSelector;
        pendingSystemSelector = nullptr;
        systemSelectorLoadTrigger.clear();
    }
    return LoadImageW(module, name, type, width, height, flags);
}

BOOL WINAPI TestSetSystemCursor(HCURSOR cursor, DWORD) {
    if (rejectSystemSelector || !simulateSystemSelector) {
        SetLastError(ERROR_NOT_SUPPORTED);
        return FALSE;
    }
    if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
    simulatedSystemSelector = cursor;
    ++systemSelectorWrites;
    return TRUE;
}

bool simulateScheme;
HCURSOR schemeCursor;
unsigned schemeBitmapReads;
HCURSOR monitoredFrame;
unsigned frameReads;
HCURSOR transparencyTestCursor;
DWORD transparencyTestHotspot;
decltype(&DefWindowProcW) defaultWindowProc = DefWindowProcW;
unsigned nativeDefaultCursorCalls;
PCWSTR simulatedCommandLine;
int selectionArrowsSetting = 1;
int transparencyPercentSetting;
int transparencyIdlePercentSetting;
unsigned cursorVisibilityChecks;
unsigned cursorOwnerChecks;
unsigned cursorResourceChecks;

LPWSTR WINAPI TestCommandLine() {
    return simulatedCommandLine ? const_cast<LPWSTR>(simulatedCommandLine) : GetCommandLineW();
}

HCURSOR WINAPI TestLoadCursor(HINSTANCE module, LPCWSTR name) {
    if (simulateSystemSelector && !module && name == MAKEINTRESOURCEW(32671)) {
        ++systemSelectorReads;
        return simulatedSystemSelector;
    }
    if (simulateScheme && !module && name == IDC_IBEAM) return schemeCursor;
    return LoadCursorW(module, name);
}

BOOL WINAPI TestIconInfo(HICON cursor, PICONINFO info) {
    if (simulateScheme && cursor == schemeCursor) ++schemeBitmapReads;
    if (monitoredFrame && cursor == monitoredFrame) ++frameReads;
    const BOOL found = GetIconInfo(cursor, info);
    if (found && cursor == transparencyTestCursor) info->xHotspot = transparencyTestHotspot;
    return found;
}

// Lifecycle fixtures exercise a rotated text pointer with a simulated
// named provider. Recognition tests also send the same raster anonymously.
std::atomic<HCURSOR> namedFixtures[512]{};
std::atomic<unsigned> fixtureCount;

BOOL WINAPI TestIconInfoEx(HICON cursor, PICONINFOEXW info) {
    ++cursorResourceChecks;
    if (!GetIconInfoExW(cursor, info)) return FALSE;
    if (!*info->szModName && info->xHotspot == 4 && info->yHotspot == 6) {
        for (const auto& handle : namedFixtures) {
            if (handle.load() == cursor) {
                wcscpy_s(info->szModName, L"fixture/riched20.dll");
                info->wResID = 129;
                break;
            }
        }
    }
    return TRUE;
}

int TestIntSetting(PCWSTR name, ...) {
    const std::wstring_view setting(name);
    if (setting == L"transparencyEnabled" || setting == L"transparency.pointerTypes.normal") {
        return transparencyPercentSetting != 0 || transparencyIdlePercentSetting != 0;
    }
    if (setting == L"transparency.idlePercent" && transparencyIdlePercentSetting) return transparencyIdlePercentSetting;
    if (setting == L"transparency.activePercent" || setting == L"transparency.idlePercent") {
        return transparencyPercentSetting;
    }
    if (setting.starts_with(L"transparency")) return 0;
    return wcscmp(name, L"cursors.input.selectionArrows") == 0 ? selectionArrowsSetting : 1;
}

PCWSTR TestStringSetting(PCWSTR, ...) { return L""; }
void TestFreeStringSetting(PCWSTR) {}

LRESULT WINAPI ObservedDefaultWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_SETCURSOR) ++nativeDefaultCursorCalls;
    return DefWindowProcW(window, message, wParam, lParam);
}

BOOL TestSetFunctionHook(void* target, void* replacement, void** original) {
    if (original) *original = target;
    if (target == reinterpret_cast<void*>(DefWindowProcW)) {
        defaultWindowProc = reinterpret_cast<decltype(defaultWindowProc)>(replacement);
        if (original) *original = reinterpret_cast<void*>(ObservedDefaultWindowProc);
    }
    return TRUE;
}

HWND WINAPI TestGetAncestor(HWND window, UINT flags) {
    if (simulateHostLookup) observedHostRoot = window;
    return GetAncestor(window, flags);
}

HWND WINAPI TestWindowFromPoint(POINT point) {
    if (observerFixture) {
        ++observerLookups;
        return observerFixture;
    }
    return simulateHostLookup ? HostLookupReentry() : WindowFromPoint(point);
}

HWND WINAPI TestShellWindow() {
    return observerFixture ? observerFixture : GetShellWindow();
}

BOOL WINAPI TestPostMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (observerFixture && window == observerFixture && message == observerTestMessage && wParam < 256) {
        ++observerFrames;
    }
    return PostMessageW(window, message, wParam, lParam);
}

BOOL WINAPI TestCursorPosition(LPPOINT point) {
    if (observerFixture) ++observerPositions;
    if (!simulateHostLookup && !observerFixture) return GetCursorPos(point);
    *point = {};
    return TRUE;
}

BOOL WINAPI TestGuiThreadInfo(DWORD thread, PGUITHREADINFO info) {
    if (!thread && simulatedPointerOwner) {
        ++cursorOwnerChecks;
        *info = {sizeof(*info)};
        info->hwndCapture = simulatedPointerOwner;
        return TRUE;
    }
    if (!simulateHostLookup && !observerFixture) return GetGUIThreadInfo(thread, info);
    *info = {sizeof(*info)};
    return TRUE;
}

BOOL WINAPI TestCursorInfo(PCURSORINFO info) {
    if (!simulatedPointerOwner) return GetCursorInfo(info);
    ++cursorVisibilityChecks;
    info->flags = CURSOR_SHOWING;
    info->hCursor = GetCursor();
    return TRUE;
}

BOOL WINAPI TestEnumThreadWindows(DWORD thread, WNDENUMPROC callback, LPARAM parameter) {
    return simulateHostLookup ? TRUE : EnumThreadWindows(thread, callback, parameter);
}

BOOL WINAPI TestEnumWindows(WNDENUMPROC callback, LPARAM parameter) {
    if (!simulateHostLookup) return EnumWindows(callback, parameter);
    ++fullWindowScans;
    return TRUE;
}

ULONGLONG WINAPI TestTickCount() {
    return simulateHostLookup || simulateScheme ? simulatedTime : GetTickCount64();
}

BOOL WINAPI TestModuleHandle(DWORD flags, LPCWSTR address, HMODULE* module) {
    if ((flags & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS) &&
        !(flags & GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT)) {
        ++ownModuleReferences;
    }
    if (!flags && address && !wcscmp(address, L"fixture/riched20.dll"))
        return GetModuleHandleExW(0, nullptr, module);
    return GetModuleHandleExW(flags, address, module);
}

HHOOK WINAPI TestWindowsHook(int type, HOOKPROC procedure, HINSTANCE module, DWORD thread) {
    ++threadHookRegistrations;
    if (observerFixture && type == WH_MOUSE_LL) return reinterpret_cast<HHOOK>(1);
    return SetWindowsHookExW(type, procedure, module, thread);
}

BOOL WINAPI TestUnhookWindowsHook(HHOOK hook) {
    if (observerFixture && hook == reinterpret_cast<HHOOK>(1)) return TRUE;
    return UnhookWindowsHookEx(hook);
}

HANDLE WINAPI TestCreateThread(LPSECURITY_ATTRIBUTES attributes, SIZE_T stackSize,
                               LPTHREAD_START_ROUTINE procedure, LPVOID parameter,
                               DWORD flags, LPDWORD thread) {
    ++backgroundThreadStarts;
    return CreateThread(attributes, stackSize, procedure, parameter, flags, thread);
}

HWND WINAPI TestCreateWindow(DWORD extended, LPCWSTR className, LPCWSTR title, DWORD style,
                             int x, int y, int width, int height, HWND parent, HMENU menu,
                             HINSTANCE module, LPVOID parameter) {
    ++helperWindowCreates;
    return CreateWindowExW(extended, className, title, style, x, y, width, height,
                           parent, menu, module, parameter);
}

struct AnimationStats {
    size_t allocations;
    size_t allocated;
    DWORD written;
};
thread_local AnimationStats animation;

template <typename T>
struct AnimationAllocator {
    using value_type = T;
    AnimationAllocator() = default;
    template <typename U>
    AnimationAllocator(const AnimationAllocator<U>&) noexcept {}

    T* allocate(size_t count) {
        ++animation.allocations;
        animation.allocated += count * sizeof(T);
        return std::allocator<T>{}.allocate(count);
    }
    void deallocate(T* data, size_t count) noexcept {
        std::allocator<T>{}.deallocate(data, count);
    }
    bool operator==(const AnimationAllocator&) const = default;
};

HICON WINAPI TestCreateIconFromResourceEx(PBYTE data, DWORD size, BOOL icon, DWORD version,
                                         int width, int height, UINT flags) {
    animation.written = size;
    return CreateIconFromResourceEx(data, size, icon, version, width, height, flags);
}

#define CreateIconFromResourceEx TestCreateIconFromResourceEx
#define GetModuleHandleExW TestModuleHandle
#define SetWindowsHookExW TestWindowsHook
#define UnhookWindowsHookEx TestUnhookWindowsHook
#define CreateThread TestCreateThread
#define CreateWindowExW TestCreateWindow
#define WindowFromPoint TestWindowFromPoint
#define GetShellWindow TestShellWindow
#define PostMessageW TestPostMessage
#define GetCursorPos TestCursorPosition
#define GetGUIThreadInfo TestGuiThreadInfo
#define GetCursorInfo TestCursorInfo
#define EnumThreadWindows TestEnumThreadWindows
#define EnumWindows TestEnumWindows
#define GetTickCount64 TestTickCount
#define GetAncestor TestGetAncestor
#define GetCommandLineW TestCommandLine
#define LoadCursorW TestLoadCursor
#define EnumResourceNamesW TestResourceNames
#define LoadImageW TestLoadImage
#define RegGetValueW TestRegGetValue
#define SetSystemCursor TestSetSystemCursor
#define GetIconInfo TestIconInfo
#define GetIconInfoExW TestIconInfoEx
#define Wh_GetIntSetting TestIntSetting
#define Wh_GetStringSetting TestStringSetting
#define Wh_FreeStringSetting TestFreeStringSetting
#define Wh_SetFunctionHook TestSetFunctionHook
#define CSE_TEST_RIFF_ALLOCATOR AnimationAllocator<BYTE>
#include "../Mod/cursor-scheme-extension.wh.cpp"
#undef CSE_TEST_RIFF_ALLOCATOR
#undef CreateIconFromResourceEx
#undef Wh_SetFunctionHook
#undef Wh_FreeStringSetting
#undef Wh_GetStringSetting
#undef Wh_GetIntSetting
#undef GetIconInfo
#undef GetIconInfoExW
#undef LoadCursorW
#undef LoadImageW
#undef EnumResourceNamesW
#undef RegGetValueW
#undef SetSystemCursor
#undef GetCommandLineW
#undef GetAncestor
#undef GetTickCount64
#undef EnumWindows
#undef EnumThreadWindows
#undef GetGUIThreadInfo
#undef GetCursorInfo
#undef WindowFromPoint
#undef GetShellWindow
#undef PostMessageW
#undef GetCursorPos
#undef CreateWindowExW
#undef CreateThread
#undef SetWindowsHookExW
#undef UnhookWindowsHookEx
#undef GetModuleHandleExW

namespace {
int failures;
void Check(bool value, const char* name);
HWND AppWindow();

std::optional<std::array<uint32_t, 4>> DrawTestCursor(HCURSOR cursor) {
    constexpr uint32_t background = 0xFF909090;
    MemoryDc dc;
    auto dib = ColorBitmapInfo(2, 2);
    IconBitmaps bitmap;
    void* pixels = nullptr;
    bitmap.hbmColor = dc.value
        ? CreateDIBSection(dc.value, &dib, DIB_RGB_COLORS, &pixels, nullptr, 0)
        : nullptr;
    if (!bitmap.hbmColor || !pixels) return std::nullopt;
    const auto previous = SelectObject(dc.value, bitmap.hbmColor);
    if (!previous || previous == HGDI_ERROR) return std::nullopt;
    std::array<uint32_t, 4> result;
    result.fill(background);
    std::memcpy(pixels, result.data(), sizeof(result));
    const bool drawn = DrawIconEx(dc.value, 0, 0, cursor, 2, 2, 0, nullptr, DI_NORMAL | DI_NOMIRROR);
    GdiFlush();
    std::memcpy(result.data(), pixels, sizeof(result));
    SelectObject(dc.value, previous);
    return drawn ? std::optional(result) : std::nullopt;
}

void AnimationBuffer() {
    CursorImage image;
    image.width = 33;
    image.height = 26;
    image.hotX = 5;
    image.hotY = 10;
    image.colorHasAlpha = true;
    image.mask.resize(image.width * image.height);
    image.color.assign(image.mask.size(), 0xFF348AF0);
    image.smoothPixels = image.color;
    CursorSource source{.frames = {{image, 3}, {image, 7}}};
    source.frames[1].image.color[0] = 0xFF223344;
    auto checkBuffer = [&](auto create, size_t expected, const char* scenario) {
        animation = {};
        const HCURSOR cursor = create();
        Check(cursor && animation.written == expected, scenario);
        Check(animation.allocations == 1 && animation.allocated == animation.written,
              "allocate the entire ANI buffer exactly once");
        if (cursor) DestroyCursor(cursor);
    };
    for (unsigned turns = 0; turns < 8; ++turns) {
        for (bool smooth : {false, true}) {
            const CursorMapping mapping{0, Role::Up, CursorType::SelectionArrows, turns};
            checkBuffer([&] { return MakeReplacement(source, mapping, smooth); },
                        AnimationBytes(source, turns, smooth),
                        "ANI reservation matches rotated frames and DWORD-aligned masks");
        }
    }
    const CursorMapping mirror{0, Role::Up, CursorType::SelectionArrows, 1, true};
    checkBuffer([&] { return MakeReplacement(source, mirror, true); },
                AnimationBytes(source, 0, false), "mirrored ANI keeps original dimensions");
    checkBuffer([&] {
        return MakeCursorSequence(source, [](const CursorImage& frame) {
            return MakeTransparentImage(frame, TransparencyStepForPercent(50));
        });
    }, AnimationBytes(source, 0, false), "transparent ANI keeps original dimensions");
    source.frames[1].image.smoothPixels.clear();
    const CursorMapping mapping{0, Role::Up, CursorType::SelectionArrows, 1};
    RiffBuffer frames;
    for (const auto& frame : source.frames) {
        AppendCursorFrame(frames, TransformCursor(frame.image, mapping, true));
    }
    Check(AnimationBytes(source, 1, true) == 76 + 2 * sizeof(DWORD) + frames.bytes.size(),
          "ANI sizing respects per-frame smoothing availability");
    source.frames[0].image.width = 256;
    source.frames[0].image.height = 256;
    Check(!AnimationBytes(source, 1, false), "reject oversize rotated frames before allocation");
    animation = {};
    const HCURSOR rejected = MakeReplacement(source, mapping, false);
    Check(!rejected && !animation.allocations && !animation.written,
          "oversize animation never allocates a RIFF buffer");
    if (rejected) DestroyCursor(rejected);
}

void SystemSelectorRepair() {
    simulateSystemSelector = true;
    wchar_t windows[MAX_PATH];
    if (!GetWindowsDirectoryW(windows, MAX_PATH)) {
        Check(false, "Windows cursor directory is present");
        return;
    }
    const std::wstring directory = std::wstring(windows) + L"\\Cursors\\";
    const auto stockPath = directory + L"aero_pin.cur";
    const auto configuredPath = directory + L"aero_link.cur";
    const auto alternatePath = directory + L"aero_helpsel.cur";
    const auto foreignPath = directory + L"aero_arrow.cur";
    auto simulateLive = [&](const std::wstring& path) {
        if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
        simulatedSystemSelector = LoadSystemSelectorFile(path, 32, 32);
        Check(simulatedSystemSelector != nullptr, "load simulated system cursor");
    };
    auto liveMatches = [&](const std::wstring& path) {
        const LoadedSelectorCursor expected{LoadSystemSelectorFile(path, 32, 32)};
        return expected.value &&
               ReadCursor(simulatedSystemSelector, false) == ReadCursor(expected.value, false);
    };
    SystemSelector selector{.id = 32671, .value = L"Pin", .stockFile = L"aero_pin.cur"};
    simulatedSystemSelectorPath = directory + L"AERO_PIN.CUR";
    const auto reads = systemSelectorReads;
    const auto fileLoads = systemSelectorFileLoads;
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorReads == reads && systemSelectorFileLoads == fileLoads && systemSelectorWrites == 0,
          "an Aero assignment needs no cursor inspection or file load");

    simulatedSystemSelectorPath = configuredPath;
    simulateLive(foreignPath);
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 0 && liveMatches(foreignPath), "keep a working system cursor");

    simulateLive(stockPath);
    rejectSystemSelector = true;
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 0 && liveMatches(stockPath), "unsupported replacement leaves Aero");
    rejectSystemSelector = false;
    selector.nextAttempt = 0;
    RepairSystemSelector(selector, directory, false);
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 1 && liveMatches(configuredPath), "replace Aero once");

    simulateLive(stockPath);
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 2 && liveMatches(configuredPath), "repair a silent Windows reload");

    simulatedSystemSelectorPath = alternatePath;
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 3 && liveMatches(alternatePath), "follow the active scheme");
    RepairSystemSelector(selector, directory, true);
    Check(systemSelectorWrites == 4 && liveMatches(stockPath), "disable restores only our cursor");

    RepairSystemSelector(selector, directory, false);
    simulateLive(foreignPath);
    RepairSystemSelector(selector, directory, true);
    Check(systemSelectorWrites == 5 && liveMatches(foreignPath), "disable preserves another override");

    simulateLive(stockPath);
    simulatedSystemSelectorPath = directory + L"cursor-scheme-extension-test-missing.cur";
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 5 && liveMatches(stockPath), "missing file leaves Aero");

    simulatedSystemSelectorPath = configuredPath;
    simulateLive(stockPath);
    SystemSelector raced{.id = 32671, .value = L"Pin", .stockFile = L"aero_pin.cur"};
    auto replaceWhileLoading = [&](const std::wstring& trigger) {
        pendingSystemSelector = LoadSystemSelectorFile(foreignPath, 32, 32);
        Check(pendingSystemSelector != nullptr, "load a competing system cursor");
        systemSelectorLoadTrigger = trigger;
    };
    replaceWhileLoading(configuredPath);
    RepairSystemSelector(raced, directory, false);
    Check(systemSelectorWrites == 5 && !pendingSystemSelector && liveMatches(foreignPath),
          "repair preserves another override applied while loading the replacement");

    // An empty baseline cache at a known size is possible after a transient read failure.
    raced.stock.reset();
    raced.nextStockAttempt = 0;
    simulateLive(stockPath);
    RepairSystemSelector(raced, directory, false);
    Check(systemSelectorWrites == 6 && liveMatches(configuredPath), "retry a missing Aero baseline");

    replaceWhileLoading(stockPath);
    RepairSystemSelector(raced, directory, true);
    Check(systemSelectorWrites == 6 && !pendingSystemSelector && liveMatches(foreignPath),
          "disable preserves another override applied while loading Aero");

    const auto second = ReadCursor(simulatedSystemSelector, false);
    Check(raced.stock && second, "read frames for an animation with an Aero first frame");
    if (raced.stock && second) {
        const CursorSource animation{.frames = {{*raced.stock, 4}, {*second, 4}}};
        const HCURSOR foreignAnimation = MakeCursorSequence(animation, [](const CursorImage& image) {
            return image;
        });
        if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
        simulatedSystemSelector = foreignAnimation;
        const auto frames = SystemSelectorFrames(foreignAnimation);
        Check(ReadCursor(foreignAnimation, false) == raced.stock && frames.size() == 2 &&
                  frames[1].image != frames[0].image,
              "foreign animation starts with an exact Aero frame");
        RepairSystemSelector(raced, directory, false);
        Check(systemSelectorWrites == 6 && simulatedSystemSelector == foreignAnimation,
              "keep a foreign animation whose first frame resembles Aero");
    }
    if (pendingSystemSelector) DestroyCursor(pendingSystemSelector);
    if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
    simulatedSystemSelector = nullptr;
    simulateSystemSelector = false;
}

void SystemSelectorAeroReturn() {
    simulateSystemSelector = true;
    wchar_t windows[MAX_PATH];
    if (!GetWindowsDirectoryW(windows, MAX_PATH)) {
        Check(false, "Windows cursor directory is present");
        return;
    }
    const std::wstring directory = std::wstring(windows) + L"\\Cursors\\";
    const auto stockPath = directory + L"aero_pin.cur";
    const auto customPath = directory + L"aero_link.cur";
    SystemSelector selector{.id = 32671, .value = L"Pin", .stockFile = L"aero_pin.cur"};

    simulatedSystemSelectorPath = customPath;
    simulatedSystemSelector = LoadSystemSelectorFile(stockPath, 32, 32);
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 1 && !selector.applied.empty(), "repair the custom scheme");

    // Windows returned to Aero on its own, with no change to the mod setting.
    simulatedSystemSelectorPath = directory + L"AERO_PIN.CUR";
    if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
    simulatedSystemSelector = LoadSystemSelectorFile(stockPath, 32, 32);
    Check(simulatedSystemSelector != nullptr, "load the Aero cursor");
    const auto fileLoads = systemSelectorFileLoads;
    RepairSystemSelector(selector, directory, false);
    const auto systemReads = systemSelectorReads;
    RepairSystemSelector(selector, directory, false);
    Check(selector.applied.empty() && systemSelectorReads == systemReads &&
              systemSelectorFileLoads == fileLoads && systemSelectorWrites == 1,
          "returning to Aero drops ownership and stops unnecessary cursor reads");

    simulatedSystemSelectorPath = customPath;
    RepairSystemSelector(selector, directory, false);
    Check(systemSelectorWrites == 2 && !selector.applied.empty(), "repair the custom scheme again");

    if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
    simulatedSystemSelector = nullptr;
    simulateSystemSelector = false;
}

void SystemSelectorWorkerCleanup() {
    simulateSystemSelector = true;
    wchar_t windows[MAX_PATH];
    if (!GetWindowsDirectoryW(windows, MAX_PATH)) {
        Check(false, "Windows cursor directory is present");
        return;
    }
    const std::wstring directory = std::wstring(windows) + L"\\Cursors\\";
    const auto stockPath = directory + L"aero_pin.cur";
    const LoadedSelectorCursor expected{LoadSystemSelectorFile(stockPath, 32, 32)};
    simulatedSystemSelector = LoadSystemSelectorFile(stockPath, 32, 32);
    simulatedSystemSelectorPath = directory + L"aero_link.cur";
    observerFixture = AppWindow();
    g_systemSelectorStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    Check(expected.value && simulatedSystemSelector && observerFixture && g_systemSelectorStop,
          "prepare system selector worker fixture");
    if (expected.value && simulatedSystemSelector && observerFixture && g_systemSelectorStop) {
        throwOnPersonSelectorRead = true;
        RunSystemSelectorRepair(nullptr);
        Check(!throwOnPersonSelectorRead && systemSelectorWrites == 2 &&
                  ReadCursor(simulatedSystemSelector, false) == ReadCursor(expected.value, false),
              "worker restores a changed cursor when a later role throws");
    }
    if (g_systemSelectorStop) CloseHandle(g_systemSelectorStop);
    g_systemSelectorStop = nullptr;
    if (observerFixture) DestroyWindow(observerFixture);
    observerFixture = nullptr;
    if (simulatedSystemSelector) DestroyCursor(simulatedSystemSelector);
    simulatedSystemSelector = nullptr;
    simulateSystemSelector = false;
}

void PointerTransparencyColor() {
    CursorImage image;
    image.width = 2;
    image.height = 2;
    image.hotX = 1;
    image.hotY = 1;
    image.color = {0xFFF0B040, 0xFF202020, 0x8070D0F0, 0};
    image.mask = {0, 0, 0, 0xffffff};
    const auto raw = MakeCursor(image);
    const auto faded = raw ? TransparentCursorFor(raw, TransparencyStepForPercent(40)) : nullptr;
    const auto snapshot = ReadCursor(faded, false);
    Check(snapshot && snapshot->color == std::vector<uint32_t>{0x99F0B040, 0x99202020, 0x4D70D0F0, 0} &&
          snapshot->hotX == 1 && snapshot->hotY == 1,
          "40% transparency preserves native RGB and scales only alpha, including antialiased edges");
    const auto before = DrawTestCursor(raw);
    const auto after = DrawTestCursor(faded);
    bool blended = before && after;
    if (blended) {
        for (size_t pixel = 0; pixel < before->size(); ++pixel) {
            for (unsigned shift = 0; shift < 24; shift += 8) {
                const int full = ((*before)[pixel] >> shift) & 0xFF;
                const int dimmed = ((*after)[pixel] >> shift) & 0xFF;
                const auto expected = std::lround(144 + (full - 144) * 0.6);
                blended &= std::abs(dimmed - expected) <= 2;
            }
        }
    }
    Check(blended, "Win32 rendering retains 60% of the original contrast on gray");
    Wh_ModUninit();
    if (faded && faded != raw) DestroyCursor(faded);
    if (raw) DestroyCursor(raw);
}

void PointerTransparency() {
    Check(PointerGroupForSystemId(32512) == PointerGroup::Normal, "standard arrow group");
    Check(PointerGroupForSystemId(32516) == PointerGroup::InputAndSelection, "alternate select group");
    Check(PointerGroupForSystemId(32671) == PointerGroup::LinksAndButtons, "location select group");
    Check(PointerGroupForSystemId(32643) == PointerGroup::MoveAndResize, "diagonal resize group");
    Check(PointerGroupForSystemId(32662) == PointerGroup::Autoscroll, "autoscroll overrides geometry");
    Check(PointerGroupForSystemId(32514) == PointerGroup::BusyAndUnavailable, "busy group");
    Check(PointerGroupForSystemId(0) == PointerGroup::Unknown, "unknown cursor remains untouched");

    TransparencyRamp ramp;
    ramp.SetTarget(kTransparencySteps, 600, 1000);
    Check(ramp.ValueAt(1000) == 0, "hide starts at current visibility");
    Check(ramp.ValueAt(1300) == 128, "hide midpoint");
    ramp.SetTarget(0, 200, 1300);
    Check(ramp.ValueAt(1400) == 64, "restore reverses the in-progress hide");
    Check(ramp.ValueAt(1500) == 0, "restore completes");
    ramp.SetTarget(kTransparencySteps, 0, 1600);
    ramp.SetTarget(0, 0, 1601);
    Check(ramp.ValueAt(1601) == 0, "zero duration restores immediately");

    CursorImage image;
    image.width = 2;
    image.height = 1;
    image.hotX = 1;
    image.mask = {0, 0x00FFFFFF};
    image.smoothPixels = {0xFF804020, 0};
    const auto faded = MakeTransparentImage(image, TransparencyStepForPercent(50));
    Check(faded.hotX == 1 && faded.color == std::vector<uint32_t>{0x80804020, 0} &&
        faded.mask == image.mask, "alpha transform preserves hotspot and transparent pixels");
    image.smoothPixels.clear();
    image.color = {0, 0x00FFFFFF};
    Check(MakeTransparentImage(image, kTransparencySteps / 4) == image, "inverted cursor remains visible above threshold");
    const auto hidden = MakeTransparentImage(image, kTransparencySteps);
    Check(hidden.color.empty() && hidden.mask == std::vector<uint32_t>{0x00FFFFFF, 0x00FFFFFF, 0, 0},
        "inverted cursor can be fully hidden without inverting the background");
}
HCURSOR expectedInObserver;
HCURSOR nestedInput;
HCURSOR nestedPrevious;
bool observing;
bool insideObserver;
unsigned nativeCreates;
HCURSOR hostNestedSource;
HCURSOR hostNestedPrevious;
HCURSOR hostNestedDisplayed;

void Check(bool value, const char* name) {
    if (!value) {
        ++failures;
        std::printf("FAIL %s\n", name);
    }
}

HCURSOR Fixture(uint32_t color, bool named = true) {
    const auto& shape = kOfficeShapes[2].second;
    CursorImage image;
    image.width = shape.width;
    image.height = shape.height;
    image.hotX = shape.width / 2;
    image.hotY = shape.height / 2;
    image.mask.resize(size_t(shape.width) * shape.height, 0xffffff);
    image.color.resize(image.mask.size());
    for (int y = 0; y < shape.height; ++y) {
        for (int x = 0; x < shape.width; ++x) {
            if (shape.rows[y] & (1u << x)) {
                const size_t index = size_t(y) * shape.width + x;
                image.mask[index] = 0;
                image.color[index] = color;
            }
        }
    }
    ++nativeCreates;
    auto cursor = MakeCursor(image);
    if (named) namedFixtures[fixtureCount++ % ARRAYSIZE(namedFixtures)] = cursor;
    return cursor;
}

HWND AppWindow() {
    return CreateWindowExW(WS_EX_NOACTIVATE, L"STATIC", L"CSE test", WS_POPUP,
                           0, 0, 40, 40, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void PointerTransparencyRefresh() {
    simulateScheme = true;
    const auto source = Fixture(0xff123456);
    const auto other = Fixture(0xff789abc);
    transparencyTestCursor = schemeCursor = source;
    transparencyTestHotspot = 1;
    const auto half = TransparencyStepForPercent(50);
    const auto first = TransparentCursorFor(source, half);
    Check(first && first != source, "creates a transparent variant");
    const auto firstReads = schemeBitmapReads;

    transparencyTestHotspot = 2;
    simulatedTime += 999;
    Check(TransparentCursorFor(source, half) == first && schemeBitmapReads == firstReads,
          "reuses an active variant without reading its pixels between probes");
    simulatedTime += 2;
    const auto refreshed = TransparentCursorFor(source, half);
    Check(refreshed && refreshed != first && refreshed != source && schemeBitmapReads == firstReads + 1,
          "updates a changed cursor with the same handle and no registry notification");
    IconBitmaps info;
    Check(GetIconInfo(refreshed, &info) && info.xHotspot == 2, "variant uses the updated hotspot");

    const auto otherVariant = TransparentCursorFor(other, half);
    Check(otherVariant && otherVariant != other, "second cursor has a cached variant");
    const auto alternatingReads = schemeBitmapReads;
    for (unsigned i = 0; i < 100; ++i) {
        Check(TransparentCursorFor(source, half) == refreshed &&
                  TransparentCursorFor(other, half) == otherVariant,
              "cursor changes reuse matching image variants");
    }
    Check(schemeBitmapReads == alternatingReads, "alternating cached cursors do not reread their bitmaps");

    transparencyTestHotspot = 3;
    ++g_schemeRevision;
    const auto afterScheme = TransparentCursorFor(source, half);
    Check(afterScheme && afterScheme != refreshed && schemeBitmapReads == alternatingReads + 1,
          "a scheme change refreshes a cached cursor immediately");
    Check(TransparentCursorFor(other, half) == otherVariant, "an unchanged cursor retains its variant after scheme refresh");
    simulatedTime += 1001;
    Check(TransparentCursorFor(source, half) == afterScheme, "a probe of unchanged content reuses the variant");
    transparencyTestHotspot = 1;
    simulatedTime += 1001;
    Check(TransparentCursorFor(source, half) == first, "returning to previous content reuses its variant");

    Wh_ModUninit();
    transparencyTestCursor = schemeCursor = nullptr;
    simulateScheme = false;
    DestroyCursor(source);
    DestroyCursor(other);
}

void PointerTransparencyDelivery() {
    const HWND window = AppWindow();
    const auto arrow = LoadCursorW(nullptr, IDC_ARROW);
    Check(window && arrow, "dialog and standard pointer available");
    if (!window || !arrow) return;
    const auto text = LoadCursorW(nullptr, IDC_IBEAM);
    const auto arrowGroup = PointerGroupForCursor(arrow, {});
    const auto textGroup = PointerGroupForCursor(text, {});
    const auto classificationReads = cursorResourceChecks;
    for (unsigned i = 0; i < 100; ++i) {
        Check(PointerGroupForCursor(arrow, {}) == arrowGroup && PointerGroupForCursor(text, {}) == textGroup,
              "alternating native cursor roles keep their classification");
    }
    Check(cursorResourceChecks == classificationReads, "alternating known native cursors skip resource reads");
    ++g_schemeRevision;
    Check(PointerGroupForCursor(arrow, {}) == arrowGroup && cursorResourceChecks == classificationReads + 1,
          "a new scheme invalidates native cursor classification");
    const TransparencyDelivery lastFrame{window, 42, 1000};
    Check(!lastFrame.NeedsFrame(window, 42, 1010), "an unchanged level is skipped between syncs");
    Check(lastFrame.NeedsFrame(window, 43, 1010), "a different transparency level is delivered");
    Check(lastFrame.NeedsFrame(window, 0, 1010), "restoring to the original level is delivered");
    Check(lastFrame.NeedsFrame(GetDesktopWindow(), 42, 1010),
          "the new target window receives the current level");
    Check(lastFrame.NeedsFrame(window, 42, 1125), "long holds still synchronize the target");
    transparencyPercentSetting = 40;
    UpdateSettings();
    std::unique_lock cursorLock(g_mutex);
    auto observerSettings = std::async(std::launch::async, CurrentPointerTransparencySettings);
    const bool observerCanRead = observerSettings.wait_for(std::chrono::seconds(1)) == std::future_status::ready;
    cursorLock.unlock();
    const auto observed = observerSettings.get();
    Check(observerCanRead && observed.HasEffect() && observed.activePercent == 40 && observed.idlePercent == 40,
          "the mouse observer reads published settings while the cursor lock is held");

    simulatedPointerOwner = window;
    g_transparencyMessage = RegisterWindowMessageW(L"CSE.Test.PointerTransparency");
    const auto disabledCursor = Fixture(0xFF204060);
    const auto disabledMatch = IdentifyCursor(disabledCursor);
    Check(disabledMatch.slot != kUnknownSlot &&
              PointerGroupForCursor(disabledCursor, disabledMatch) == PointerGroup::InputAndSelection,
          "test cursor belongs to a recognized disabled category");
    const auto ownerChecks = cursorOwnerChecks;
    SetCursorForMatch(disabledCursor, disabledMatch);
    Check(cursorOwnerChecks == ownerChecks, "disabled known categories skip the transparency owner lookup");
    SetCursor(arrow);
    DestroyCursor(disabledCursor);

    transparencyPercentSetting = 0;
    UpdateSettings();
    Check(!CurrentPointerTransparencySettings().HasEffect(), "disabling transparency updates the observer snapshot");
    const auto resourceChecks = cursorResourceChecks;
    g_enabledTypes = 0;
    SetCursorHook(LoadCursorW(nullptr, IDC_WAIT));
    Check(cursorResourceChecks == resourceChecks, "when replacement and transparency are off SetCursor skips classification");
    UpdateSettings();
    SetCursor(arrow);
    g_pointerTransparency.enabled = true;
    g_pointerTransparency.idlePercent = 80;
    g_pointerTransparency.groups = GroupBit(PointerGroup::Normal) | GroupBit(PointerGroup::InputAndSelection);
    g_transparencyGroups = g_pointerTransparency.groups;
    const auto deliver = [window](unsigned step) {
        Check(PostTransparency(window, step), "post to the owner window");
        MSG message{};
        if (!PeekMessageW(&message, window, g_transparencyMessage, g_transparencyMessage, PM_REMOVE)) {
            Check(false, "owner dequeues the transparency message");
            return;
        }
        DispatchMessageWHook(&message);
    };
    deliver(TransparencyStepForPercent(60));
    const auto faded = GetCursor();
    Check(faded != arrow && faded && GetCursorHook() == arrow, "standard pointer hides with original logical handle");
    const auto visibilityChecks = cursorVisibilityChecks;
    deliver(TransparencyStepForPercent(60));
    Check(GetCursor() == faded, "same opacity reuses its native cursor");
    Check(cursorVisibilityChecks == visibilityChecks, "steady synchronization keeps the applied cursor without rechecking its visibility");
    ++g_schemeRevision;
    deliver(TransparencyStepForPercent(60));
    Check(cursorVisibilityChecks > visibilityChecks, "a scheme revision invalidates steady synchronization");
    g_processExcluded.store(true);
    deliver(TransparencyStepForPercent(70));
    Check(GetCursor() == arrow, "an exclusion restores visibility");
    g_processExcluded.store(false);
    deliver(0);

    const auto original = Fixture(0xFF204060);
    SetCursorHook(original);
    const auto replacement = GetCursor();
    Check(replacement != original && replacement, "recognized application pointer is replaced");
    deliver(TransparencyStepForPercent(80));
    Check(GetCursor() != replacement && GetCursorHook() == original, "mod-created pointer keeps its logical identity");
    deliver(0);
    Check(GetCursor() == replacement, "restoring selects the mod-created base cursor");
    deliver(kTransparencySteps);
    Wh_ModBeforeUninit();
    Check(GetCursor() == replacement, "unload on the cursor owner restores full visibility");
    Wh_ModUninit();
    simulatedPointerOwner = nullptr;
    SetCursor(arrow);
    DestroyCursor(original);
    DestroyWindow(window);
}

void PointerTransparencyObserverLoad(bool opaqueWhileActive) {
    observerFixture = AppWindow();
    g_observerStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_observerWake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_transparencyMessage = observerTestMessage = RegisterWindowMessageW(L"CSE.Test.ObserverLoad");
    Check(observerFixture && g_observerStop && g_observerWake && observerTestMessage,
          "observer stress fixtures are available");
    if (!observerFixture || !g_observerStop || !g_observerWake || !observerTestMessage) return;

    transparencyPercentSetting = opaqueWhileActive ? 0 : 40;
    transparencyIdlePercentSetting = opaqueWhileActive ? 90 : 40;
    UpdateSettings();
    const auto hookCount = threadHookRegistrations;
    const auto threadId = GetCurrentThreadId();
    const HANDLE stop = g_observerStop;
    const auto started = std::chrono::steady_clock::now();
    auto sender = std::async(std::launch::async, [=] {
        constexpr unsigned wakeups = 2000;
        auto next = std::chrono::steady_clock::now();
        unsigned posted = 0;
        for (unsigned i = 0; i < wakeups; ++i) {
            while (std::chrono::steady_clock::now() < next) {
                Sleep(0);
            }
            posted += PostThreadMessageW(threadId, WM_APP, 0, 0) != FALSE;
            next += std::chrono::microseconds(125);
        }
        SetEvent(stop);
        return posted;
    });
    RunPointerTransparencyObserver(nullptr);
    const auto posted = sender.get();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started).count();
    std::printf("observer input: %u wakes, %u owner lookups, %u position reads, %u level posts in %lld ms\n",
                posted, observerLookups, observerPositions, observerFrames, static_cast<long long>(elapsed));
    Check(posted == 2000, "all synthetic input wakeups are enqueued");
    Check(observerLookups > 0 && observerLookups <= elapsed / 10 + 3,
          "frequent queue wakeups do not exceed the observer frame rate");
    Check(observerPositions == observerLookups, "observer updates use one cursor position per owner lookup");
    if (opaqueWhileActive) {
        Check(observerLookups <= elapsed / 125 + 2 && observerFrames == 0,
              "fully visible active cursor needs only periodic owner checks");
        Check(threadHookRegistrations == hookCount + 1, "idle transparency still observes mouse activity");
    } else {
        Check(observerFrames > 0 && observerFrames <= elapsed / 125 + 2,
              "the constant level follows the periodic synchronization cadence");
        Check(threadHookRegistrations == hookCount, "constant transparency needs no low-level mouse hook");
    }
    CloseHandle(g_observerWake);
    CloseHandle(g_observerStop);
    DestroyWindow(observerFixture);
    g_observerStop = g_observerWake = nullptr;
    observerFixture = nullptr;
}

unsigned parentCursorRequests;
bool parentOverridesCursor = true;

LRESULT CALLBACK TransparencyParentWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_SETCURSOR) {
        ++parentCursorRequests;
        if (!parentOverridesCursor) {
            return defaultWindowProc(window, message, wParam, lParam);
        }
        SetCursorHook(LoadCursorW(nullptr, IDC_IBEAM));
        return TRUE;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

void PointerTransparencyReconfigure() {
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    PointerTransparencySettings previous;
    previous.activePercent = 17;
    previous.idlePercent = 83;
    previous.idleTransitionMs = previous.restoreMs = 1000;
    for (const bool idle : {false, true}) {
        const auto startingPercent = idle ? previous.activePercent : previous.idlePercent;
        const auto targetPercent = idle ? previous.idlePercent : previous.activePercent;
        for (const ULONGLONG changeTime : {1300ULL, 2100ULL}) {
            for (const unsigned equalPercent : {40u, targetPercent}) {
                TransparencyRamp ramp;
                ramp.SetTarget(TransparencyStepForPercent(startingPercent), 0, 1000);
                PointerTransparencyStep(ramp, previous, idle, 1000);
                auto settings = previous;
                settings.activePercent = settings.idlePercent = equalPercent;
                const auto expected = TransparencyStepForPercent(equalPercent);
                Check(PointerTransparencyStep(ramp, settings, idle, changeTime) == expected &&
                          !ramp.InProgress(changeTime) &&
                          PointerTransparencyStep(ramp, settings, !idle, changeTime + 10) == expected,
                      "equal levels immediately replace the old transition in either direction");
            }
        }
        for (const bool shiftedUp : {false, true}) {
            TransparencyRamp ramp;
            ramp.SetTarget(TransparencyStepForPercent(startingPercent), 0, 1000);
            PointerTransparencyStep(ramp, previous, idle, 1000);
            auto settings = previous;
            settings.activePercent = shiftedUp ? 70 : 2;
            settings.idlePercent = shiftedUp ? 95 : 25;
            const auto low = TransparencyStepForPercent(settings.activePercent);
            const auto high = TransparencyStepForPercent(settings.idlePercent);
            const auto first = PointerTransparencyStep(ramp, settings, idle, 1300);
            Check(first == (shiftedUp ? low : high), "a shifted range starts at its closest endpoint");
            for (ULONGLONG now = 1400; now <= 2200; now += 100) {
                const auto step = PointerTransparencyStep(ramp, settings, idle, now);
                Check(step >= low && step <= high, "every retargeted frame stays in the new range");
            }
            Check(PointerTransparencyStep(ramp, settings, idle, 2300) == (idle ? high : low),
                  "a shifted range reaches the new target on time");
        }
    }
}

void PointerTransparencyLevels() {
    PointerTransparencySettings settings;
    settings.enabled = true;
    settings.activePercent = 17;
    settings.idlePercent = 83;
    settings.idleTransitionMs = 400;
    settings.restoreMs = 200;
    settings.groups = GroupBit(PointerGroup::Normal) | GroupBit(PointerGroup::InputAndSelection);
    const auto active = TransparencyStepForPercent(17);
    const auto idle = TransparencyStepForPercent(83);
    TransparencyRamp ramp;
    ramp.SetTarget(active, 0, 1000);
    Check(PointerTransparencyStep(ramp, settings, false, 1000) == active, "active endpoint is exact");
    Check(PointerTransparencyStep(ramp, settings, true, 1100) == active, "idle transition starts at the active level");
    Check(PointerTransparencyStep(ramp, settings, true, 1104) >= active,
          "intermediate frame never drops below active level");
    Check(PointerTransparencyStep(ramp, settings, true, 1500) == idle, "idle endpoint is exact");
    Check(PointerTransparencyStep(ramp, settings, false, 1510) == idle, "activity reverses from idle level");
    Check(PointerTransparencyStep(ramp, settings, false, 1710) == active,
          "restoration ends at active transparency");
    settings.idlePercent = 17;
    Check(PointerTransparencyStep(ramp, settings, true, 2000) == active && !ramp.InProgress(2000),
          "equal levels remain constant");

    PointerTransparencySettings narrow = settings;
    narrow.activePercent = 90;
    narrow.idlePercent = 100;
    narrow.idleTransitionMs = 1000;
    narrow.restoreMs = 1000;
    TransparencyRamp narrowRamp;
    const auto narrowActive = TransparencyStepForPercent(narrow.activePercent);
    narrowRamp.SetTarget(narrowActive, 0, 1000);
    for (const bool toIdle : {true, false}) {
        std::vector<unsigned> fineSteps;
        const ULONGLONG start = toIdle ? 1000 : 2100;
        for (ULONGLONG now = start; now <= start + 1000; now += 10) {
            const auto step = PointerTransparencyStep(narrowRamp, narrow, toIdle, now);
            if (fineSteps.empty() || fineSteps.back() != step) fineSteps.push_back(step);
        }
        if (!toIdle) std::reverse(fineSteps.begin(), fineSteps.end());
        Check(fineSteps.size() == kTransparencySteps - narrowActive + 1 &&
                  fineSteps.front() == narrowActive && fineSteps.back() == kTransparencySteps &&
                  std::is_sorted(fineSteps.begin(), fineSteps.end()),
              "a one-second 90%-100% transition uses native alpha precision in each direction");
    }

    const auto window = AppWindow();
    const auto arrow = LoadCursorW(nullptr, IDC_ARROW);
    const auto text = LoadCursorW(nullptr, IDC_IBEAM);
    Check(window && arrow && text, "native pointer fixtures available");
    if (!window || !arrow || !text) return;
    Check(Wh_ModInit(), "cursor hooks initialize");
    simulatedPointerOwner = window;
    g_transparencyMessage = RegisterWindowMessageW(L"CSE.Test.PointerTransparencyLevels");
    g_pointerTransparency = settings;
    g_pointerTransparency.idlePercent = 83;
    g_activeTransparencyStep = active;
    g_transparencyGroups = settings.groups;
    const auto isVariant = [](HCURSOR original, unsigned step) {
        const auto* variant = FindTransparencyVariant(GetCursor());
        return variant && variant->original == original && variant->step == step && GetCursorHook() == original;
    };
    SetCursorHook(arrow);
    Check(isVariant(arrow, active), "first active pointer is faded by SetCursor without waiting for the observer");
    SetCursorHook(text);
    Check(isVariant(text, active), "a different pointer type immediately receives the active transparency");
    SetCursor(text);
    const auto handled = defaultWindowProc(window, WM_SETCURSOR, reinterpret_cast<WPARAM>(window),
                                           MAKELPARAM(HTCAPTION, WM_MOUSEMOVE));
    Check(isVariant(arrow, active), "native default cursor updates preserve active transparency");
    Check(handled == TRUE, "a transformed default cursor stops further WM_SETCURSOR processing");
    Check(nativeDefaultCursorCalls == 0, "the native opaque arrow is never selected during the update");

    constexpr wchar_t parentClass[] = L"CSE.Test.TransparencyParent";
    constexpr wchar_t childClass[] = L"CSE.Test.TransparencyChild";
    const HINSTANCE module = GetModuleHandleW(nullptr);
    WNDCLASSW definition{};
    definition.lpfnWndProc = TransparencyParentWindowProc;
    definition.hInstance = module;
    definition.lpszClassName = parentClass;
    definition.hCursor = text;
    Check(RegisterClassW(&definition) != 0, "parent cursor fixture registers");
    definition.lpfnWndProc = DefWindowProcW;
    definition.lpszClassName = childClass;
    definition.hCursor = arrow;
    Check(RegisterClassW(&definition) != 0, "child cursor fixture registers");
    const HWND parent = CreateWindowExW(0, parentClass, L"", WS_OVERLAPPEDWINDOW, 0, 0, 40, 40,
                                        nullptr, nullptr, module, nullptr);
    const HWND child = parent ? CreateWindowExW(0, childClass, L"", WS_CHILD, 0, 0, 20, 20,
                                               parent, nullptr, module, nullptr) : nullptr;
    Check(child != nullptr, "parent cursor fixture creates a child window");
    if (child) {
        simulatedPointerOwner = child;
        const auto childHandled = defaultWindowProc(child, WM_SETCURSOR, reinterpret_cast<WPARAM>(child),
                                                    MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        Check(childHandled == TRUE && parentCursorRequests == 1 && isVariant(text, active) &&
                  nativeDefaultCursorCalls == 0,
              "the parent keeps its choice and receives only one cursor message");

        parentOverridesCursor = false;
        SetClassLongPtrW(parent, GCLP_HCURSOR, reinterpret_cast<LONG_PTR>(arrow));
        SetClassLongPtrW(child, GCLP_HCURSOR, reinterpret_cast<LONG_PTR>(text));
        const auto updateChildCursor = [child] {
            return defaultWindowProc(child, WM_SETCURSOR, reinterpret_cast<WPARAM>(child),
                                     MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        };

        g_activeTransparencyStep = 0;
        SetCursor(arrow);
        parentCursorRequests = 0;
        updateChildCursor();
        Check(parentCursorRequests == 1 && GetCursor() == text,
              "Windows selects the child I-beam when the arrow parent forwards to DefWindowProc");

        g_activeTransparencyStep = active;
        SetCursor(arrow);
        parentCursorRequests = 0;
        nativeDefaultCursorCalls = 0;
        const auto forwarded = updateChildCursor();
        Check(!isVariant(arrow, active), "a forwarded default cursor must not use the parent's arrow");
        Check(forwarded == TRUE && parentCursorRequests == 1 && isVariant(text, active) &&
                  nativeDefaultCursorCalls == 0,
              "the forwarded child I-beam keeps transparency without an opaque intermediate cursor");
        SetClassLongPtrW(parent, GCLP_HCURSOR, reinterpret_cast<LONG_PTR>(text));
        parentOverridesCursor = true;
    }
    if (parent) {
        simulatedPointerOwner = parent;
        const auto setDefault = [parent](WORD hit) {
            return defaultWindowProc(parent, WM_SETCURSOR, reinterpret_cast<WPARAM>(parent),
                                     MAKELPARAM(hit, hit == HTCLIENT ? WM_MOUSEMOVE : WM_NCMOUSEMOVE));
        };
        Check(setDefault(HTCLIENT) == TRUE && isVariant(text, active) && nativeDefaultCursorCalls == 0,
              "a recognized non-arrow class cursor is displayed without an opaque intermediate cursor");
        const auto resize = LoadCursorW(nullptr, IDC_SIZENWSE);
        setDefault(HTTOPLEFT);
        Check(GetCursor() == resize && nativeDefaultCursorCalls == 1,
              "disabled resize cursors retain the native default");
        g_pointerTransparency.groups |= GroupBit(PointerGroup::MoveAndResize);
        Check(setDefault(HTTOPLEFT) == TRUE && isVariant(resize, active) && nativeDefaultCursorCalls == 1,
              "a recognized resize cursor is displayed without an opaque intermediate cursor");

        SetWindowLongPtrW(parent, GWL_STYLE, WS_POPUP);
        g_pointerTransparency.groups &= ~GroupBit(PointerGroup::MoveAndResize);
        SetCursor(text);
        DefWindowProcW(parent, WM_SETCURSOR, reinterpret_cast<WPARAM>(parent),
                       MAKELPARAM(HTTOPLEFT, WM_NCMOUSEMOVE));
        Check(GetCursor() == resize, "Windows selects the diagonal resize cursor for the borderless fixture");
        SetCursor(text);
        setDefault(HTTOPLEFT);
        Check(GetCursor() == resize, "a borderless window retains the native resize cursor with the category off");
        g_pointerTransparency.groups |= GroupBit(PointerGroup::MoveAndResize);
        Check(setDefault(HTTOPLEFT) == TRUE && isVariant(resize, active),
              "a borderless window keeps its resize cursor with the category on");
        if (child) {
            SetWindowLongPtrW(child, GWL_STYLE, GetWindowLongPtrW(child, GWL_STYLE) | WS_THICKFRAME);
            simulatedPointerOwner = child;
            parentCursorRequests = 0;
            const auto result = defaultWindowProc(child, WM_SETCURSOR, reinterpret_cast<WPARAM>(child),
                                                  MAKELPARAM(HTTOPLEFT, WM_NCMOUSEMOVE));
            Check(result == TRUE && isVariant(resize, active) && parentCursorRequests == 0,
                  "the child resize cursor stays transparent without dispatching to the parent");
        }
    }
    simulatedPointerOwner = window;
    if (parent) DestroyWindow(parent);
    UnregisterClassW(parentClass, module);
    UnregisterClassW(childClass, module);

    constexpr wchar_t noCursorClass[] = L"CSE.Test.NoDefaultCursor";
    definition.lpszClassName = noCursorClass;
    definition.hCursor = nullptr;
    Check(RegisterClassW(&definition) != 0, "no-cursor fixture registers");
    const HWND noCursor = CreateWindowExW(0, noCursorClass, L"", WS_POPUP, 0, 0, 40, 40,
                                         nullptr, nullptr, module, nullptr);
    const auto hand = LoadCursorW(nullptr, IDC_HAND);
    Check(noCursor && hand, "application cursor fallback fixture is available");
    if (noCursor && hand) {
        simulatedPointerOwner = noCursor;
        g_pointerTransparency.groups |= GroupBit(PointerGroup::LinksAndButtons);
        g_transparencyGroups = g_pointerTransparency.groups;
        SetCursorHook(arrow);
        const auto result = defaultWindowProc(noCursor, WM_SETCURSOR, reinterpret_cast<WPARAM>(noCursor),
                                              MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        if (!result) SetCursorHook(hand);
        Check(result == FALSE && isVariant(hand, active),
              "native FALSE allows the application to select its own cursor");
        simulatedPointerOwner = window;
    }
    if (noCursor) DestroyWindow(noCursor);
    UnregisterClassW(noCursorClass, module);

    const auto deliver = [window](unsigned step) {
        Check(PostTransparency(window, step), "post a transparency step");
        MSG message{};
        if (PeekMessageW(&message, window, g_transparencyMessage, g_transparencyMessage, PM_REMOVE)) {
            DispatchMessageWHook(&message);
        }
    };
    deliver(TransparencyStepForPercent(80));
    SetCursorHook(arrow);
    Check(isVariant(arrow, TransparencyStepForPercent(80)), "a new pointer inherits the current observed level");
    deliver(0);
    SetCursorHook(text);
    Check(GetCursor() == text, "observed zero overrides nonzero active transparency");
    deliver(kResetTransparencyStep);
    SetCursorHook(arrow);
    Check(isVariant(arrow, active), "clearing the previous owner request restores the active fallback");
    g_processExcluded.store(true);
    SetCursorHook(text);
    Check(GetCursor() == text, "excluded processes skip immediate active transparency");
    g_processExcluded.store(false);
    SetCursorHook(arrow);
    Wh_ModBeforeUninit();
    Check(GetCursor() == arrow, "unload restores a pointer first faded by SetCursor");
    Wh_ModUninit();
    simulatedPointerOwner = nullptr;
    SetCursor(arrow);
    DestroyWindow(window);
}

void Start() {
    g_stopping = false;
    g_watchStarted = false;
    g_setCursorOriginal = ObservedSetCursor;
    g_getCursorOriginal = GetCursor;
    g_enabledTypes = UINT32_MAX;
    g_enabledTargets = UINT32_MAX;
    g_isOffice = true;
    g_smoothingTypes = TypeBit(CursorType::VerticalText);
    g_needsRefresh.fill(true);
    g_nextSourceProbe.fill(0);
}

void Finish() {
    observing = false;
    Wh_ModBeforeUninit();
    Wh_ModUninit();
}

bool Readable(HCURSOR cursor) {
    IconBitmaps bitmap;
    return cursor && GetIconInfo(cursor, &bitmap);
}

void UnloadContract() {
    HWND window = AppWindow();
    HCURSOR original = Fixture(0xff456789);
    SetCursorHook(original);
    HCURSOR displayed = GetCursor();
    Check(window && displayed && displayed != original, "themed unload fixture");
    Finish();
    Check(ownModuleReferences == 0,
          "unload never retains the mod image");
    Check(threadHookRegistrations == 0, "no thread hooks survive mod removal");
    Check(backgroundThreadStarts == 0, "unload starts no background callback");
    Check(helperWindowCreates == 0, "no mod-owned window procedure survives removal");
    Check(Readable(displayed), "published Win32 handle survives module cleanup");
    SetCursor(original);
    Check(GetCursor() == original, "next native SetCursor restores application pointer");
    SetCursor(nullptr);
    if (Readable(displayed)) DestroyCursor(displayed);
    DestroyCursor(original);
    DestroyWindow(window);
}

void Reentrant() {
    HWND window = AppWindow();
    HCURSOR a = Fixture(0xff234567), b = Fixture(0xff345678);
    Check(window && a && b, "fixture");
    expectedInObserver = a;
    observing = true;
    SetCursorHook(a);
    Check(GetCursorHook() == a, "same-thread logical read");
    nestedInput = b;
    SetCursorHook(a);
    Check(nestedPrevious == a, "nested SetCursor returns old logical source");
    Check(GetCursorHook() == b, "nested SetCursor wins");
    Check(g_activeCalls == 0, "all transactions unpinned");
    observing = false;
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(a);
    DestroyCursor(b);
    DestroyWindow(window);
}

struct SharedTest {
    HANDLE ready;
    HANDLE next;
    HANDLE done;
    HCURSOR first;
    HCURSOR second;
    HCURSOR read = nullptr;
    HCURSOR previous = nullptr;
    HCURSOR saved = nullptr;
    bool recovered = false;
    HANDLE exit = nullptr;
};

DWORD WINAPI SharedReader(void* argument) {
    auto& test = *static_cast<SharedTest*>(argument);
    HWND window = AppWindow();
    SetEvent(test.ready);
    if (WaitForSingleObject(test.next, 5000) == WAIT_OBJECT_0) {
        test.read = GetCursorHook();
        test.previous = SetCursorHook(test.second);
        test.saved = GetCursorHook();
        SetEvent(test.done);
    }
    if (WaitForSingleObject(test.next, 5000) == WAIT_OBJECT_0) {
        const bool readable = Readable(test.saved);
        const HCURSOR before = GetCursorHook();
        const HCURSOR previous = SetCursorHook(test.saved);
        const HCURSOR after = GetCursorHook();
        test.recovered = readable && previous == before && after == test.saved;
        if (!test.recovered) {
            std::printf("saved=%p valid=%d before=%p previous=%p after=%p\n",
                        test.saved, readable, before, previous, after);
        }
        SetEvent(test.done);
    }
    WaitForSingleObject(test.exit, 5000);
    if (window) DestroyWindow(window);
    return 0;
}

void SharedQueues() {
    HWND window = AppWindow();
    HCURSOR a = Fixture(0xff234567), b = Fixture(0xff345678);
    SharedTest test{CreateEventW(nullptr, FALSE, FALSE, nullptr),
                    CreateEventW(nullptr, FALSE, FALSE, nullptr),
                    CreateEventW(nullptr, FALSE, FALSE, nullptr), a, b};
    test.exit = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    DWORD id = 0;
    HANDLE reader = CreateThread(nullptr, 0, SharedReader, &test, 0, &id);
    Check(reader && WaitForSingleObject(test.ready, 5000) == WAIT_OBJECT_0, "reader ready");
    Check(AttachThreadInput(GetCurrentThreadId(), id, TRUE), "queues joined");
    SetCursorHook(a);
    const HCURSOR firstDisplay = GetCursor();
    SetEvent(test.next);
    Check(WaitForSingleObject(test.done, 5000) == WAIT_OBJECT_0, "reader completed");
    Check(test.read == a && test.previous == a && test.saved == b,
          "attached thread reads and returns exact source");
    Check(GetCursorHook() == b, "origin thread observes second source");
    const HCURSOR sharedDisplay = GetCursor();
    {
        std::lock_guard lock(g_mutex);
        g_smoothingTypes = 0;
        g_needsRefresh.fill(true);
    }
    Check(AttachThreadInput(GetCurrentThreadId(), id, FALSE), "queues detached");
    SetEvent(test.next);
    Check(WaitForSingleObject(test.done, 5000) == WAIT_OBJECT_0 && test.recovered,
          "saved logical cursor survives generation change and detach");
    const HCURSOR actualDisplay = GetCursor();
    const HCURSOR expectedQuiet = actualDisplay == firstDisplay ? a
        : actualDisplay == sharedDisplay ? b : actualDisplay;
    Check(Readable(sharedDisplay) && Readable(actualDisplay) &&
              GetCursorHook() == expectedQuiet,
          "detached quiet queue keeps its current instance and logical identity");
    SetEvent(test.exit);
    Check(WaitForSingleObject(reader, 5000) == WAIT_OBJECT_0, "reader exited");
    CloseHandle(reader);
    CloseHandle(test.ready);
    CloseHandle(test.next);
    CloseHandle(test.done);
    CloseHandle(test.exit);
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(a);
    DestroyCursor(b);
    DestroyWindow(window);
}

void Alternating() {
    HWND window = AppWindow();
    HCURSOR a = Fixture(0xff234567), b = Fixture(0xff345678);
    SetCursorHook(a);
    HCURSOR outputA = GetCursor();
    SetCursorHook(b);
    HCURSOR outputB = GetCursor();
    Check(outputA && outputB && outputA != outputB, "each source has unambiguous identity");
    const auto count = g_instances.size();
    const uint64_t generation = g_nextGeneration;
    for (unsigned i = 0; i < 5000; ++i) {
        HCURSOR source = i % 2 ? b : a;
        SetCursorHook(source);
        if (GetCursorHook() != source) {
            Check(false, "alternating logical cursor");
            break;
        }
    }
    Check(g_instances.size() == count && g_nextGeneration == generation,
          "5000 alternating calls reuse existing handles and image");
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(a);
    DestroyCursor(b);
    DestroyWindow(window);
}

struct QuietThread {
    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE resume = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE checked = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HANDLE exit = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HCURSOR original;
    HCURSOR displayed = nullptr;
    bool inherited = false;
    bool survived = false;
    bool restored = false;

    ~QuietThread() {
        for (HANDLE event : {ready, resume, checked, exit}) CloseHandle(event);
    }
};

DWORD WINAPI QuietOwner(void* argument) {
    auto& test = *static_cast<QuietThread*>(argument);
    HWND window = AppWindow();
    if (!test.inherited) {
        SetCursorHook(test.original);
        test.displayed = GetCursor();
    }
    SetEvent(test.ready);
    WaitForSingleObject(test.resume, 5000);
    const bool readable = Readable(test.displayed);
    if (test.inherited && readable) {
        // Detaching input queues can select a different cursor. A borrowed
        // native handle must still be safe for the application to reuse later.
        SetCursor(test.displayed);
    }
    test.survived = readable && GetCursor() == test.displayed;
    // The application, rather than any retained mod callback, selects its pointer.
    SetCursor(test.original);
    test.restored = GetCursor() == test.original;
    SetEvent(test.checked);
    WaitForSingleObject(test.exit, 5000);
    SetCursor(nullptr);
    DestroyWindow(window);
    return 0;
}

void QuietUnload(bool inherited, bool reload) {
    HCURSOR original = Fixture(0xff456789);
    QuietThread test;
    test.original = original;
    test.inherited = inherited;
    DWORD threadId = 0;
    HANDLE owner = CreateThread(nullptr, 0, QuietOwner, &test, 0, &threadId);
    Check(owner && WaitForSingleObject(test.ready, 5000) == WAIT_OBJECT_0, "quiet owner ready");
    HWND window = AppWindow();
    if (inherited) {
        Check(AttachThreadInput(GetCurrentThreadId(), threadId, TRUE), "queues joined");
        SetCursorHook(original);
        test.displayed = GetCursor();
        Check(test.displayed != original, "quiet queue inherits themed handle");
        Check(AttachThreadInput(GetCurrentThreadId(), threadId, FALSE), "queues detached");
        SetCursorHook(nullptr);
    }
    const auto before = GetTickCount64();
    Finish();
    Check(GetTickCount64() - before < 1000, "unload does not wait for another GUI thread");
    Check(Readable(test.displayed), "unresponsive queue retains valid native cursor");

    HCURSOR next = nullptr, displayed = nullptr;
    if (reload) {
        Start();
        next = Fixture(0xff56789a);
        SetCursorHook(next);
        displayed = GetCursor();
        Check(displayed != next && GetCursorHook() == next, "new load replaces its own cursor");
    }
    SetEvent(test.resume);
    Check(WaitForSingleObject(test.checked, 5000) == WAIT_OBJECT_0 &&
              test.survived && test.restored,
          "old queue survives unload and resumes with native SetCursor");
    if (reload) {
        Check(Readable(displayed) && GetCursorHook() == next, "old queue does not affect new load");
        SetCursorHook(nullptr);
        Finish();
    }
    SetEvent(test.exit);
    Check(WaitForSingleObject(owner, 5000) == WAIT_OBJECT_0, "quiet owner exited");
    CloseHandle(owner);
    SetCursor(nullptr);
    DestroyCursor(original);
    if (next) DestroyCursor(next);
    DestroyWindow(window);
}

void StoppingPassthrough() {
    HCURSOR original = Fixture(0xff6789ab);
    SetCursorHook(original);
    const HCURSOR displayed = GetCursor();
    const size_t instances = g_instances.size();
    Wh_ModBeforeUninit();
    Check(SetCursorHook(original) == original && GetCursor() == original,
          "stopping hook returns logical previous cursor and passes native source");
    Check(g_instances.size() == instances, "stopping creates no replacement");
    Wh_ModUninit();
    Check(Readable(displayed), "native published handle survives stopped hook");
    SetCursor(nullptr);
    DestroyCursor(original);
}

void InstanceLimit() {
    std::vector<HCURSOR> originals;
    for (unsigned i = 0; i < 129; ++i) {
        HCURSOR original = Fixture(0xff000001 + i);
        Check(original != nullptr, "instance-limit fixture");
        originals.push_back(original);
        SetCursorHook(original);
        Check(GetCursorHook() == original, "instance-limit logical identity");
        if (i == 128) {
            Check(GetCursor() == original, "instance cap falls back to application cursor");
        }
    }
    Check(g_instances.size() == 128, "instance cap bounds native handles per load");
    SetCursorHook(nullptr);
    Finish();
    for (HCURSOR original : originals) DestroyCursor(original);
}

void ReuseInstances() {
    HCURSOR original = Fixture(0xff234567);
    SetCursorHook(original);
    const HCURSOR smooth = GetCursor();
    g_smoothingTypes = 0;
    g_needsRefresh.fill(true);
    SetCursorHook(original);
    const HCURSOR sharp = GetCursor();
    Check(smooth != original && sharp != original && smooth != sharp,
          "both smoothing variants have native instances");
    for (unsigned i = 0; i < 150; ++i) {
        g_smoothingTypes = i % 2 ? 0 : TypeBit(CursorType::VerticalText);
        g_needsRefresh.fill(true);
        SetCursorHook(original);
        Check(GetCursor() == (i % 2 ? sharp : smooth),
              "returning to a prior appearance reuses its published instance");
        Check(GetCursorHook() == original, "reused instance keeps logical identity");
    }
    Check(g_instances.size() == 2, "smoothing cycles do not consume the instance budget");
    Check(Readable(smooth) && Readable(sharp), "both published variants remain valid");
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(original);
}

void LookupAndCompositeCache() {
    simulateScheme = true;
    simulatedTime = 100;
    // Private handles from the same former hash bucket must not evict one
    // another. Old Windows handle values are not stable after destruction.
    std::vector<HCURSOR> all;
    std::array<std::vector<HCURSOR>, 32> buckets;
    for (unsigned i = 0; i < 65; ++i) {
        auto h = Fixture(0xff124000 + i);
        all.push_back(h);
        const auto k = reinterpret_cast<uintptr_t>(h);
        buckets[(k ^ (k >> 16)) % 32].push_back(h);
    }
    const auto group = std::find_if(buckets.begin(), buckets.end(),
                                    [](const auto& b) { return b.size() >= 3; });
    Check(group != buckets.end(), "have three colliding inputs");
    for (int i = 0; i < 3; ++i)
        Check(IdentifyCursor((*group)[i]).original == (*group)[i], "cached input identity");
    const auto reads = cursorResourceChecks;
    for (int i = 0; i < 150; ++i) IdentifyCursor((*group)[i % 3]);
    Check(cursorResourceChecks == reads, "three colliding inputs remain warm");
    simulatedTime += kCursorSourceProbeIntervalMs;
    IdentifyCursor((*group)[0]);
    Check(cursorResourceChecks == reads + 1, "expired handle is reclassified");

    // The synthetic provider lacks a clean resource. Its fallback must obey
    // the same cache boundaries as a native Word or Excel base.
    g_watchStarted = true;
    g_enabledTypes = ~TypeBit(CursorType::Cell);
    const auto slot = MappingSlot(Role::CellBrush, CursorType::Brush);
    const auto role = size_t(Role::CellBrush);
    const CursorMatch match{slot, Target::Office};
    const auto set = [&](int i) {
        SetCursorForMatch(all[i], match);
        Check(GetCursorHook() == all[i], "published composite keeps its original");
        return GetCursor();
    };
    const auto first = set(0);
    const auto deadline = g_nextSourceProbe[role];
    simulatedTime += 250;
    const auto second = set(1);
    Check(first != second && first != all[0] && second != all[1], "private composites");
    const auto before = cursorResourceChecks;
    for (int i = 0; i < 100; ++i)
        Check(set(i % 2) == (i % 2 ? second : first), "alternate cached bases");
    Check(cursorResourceChecks == before, "no new reads for alternating inputs");
    simulatedTime = deadline;
    set(0);
    Check(cursorResourceChecks > before, "first deadline independent from second");
    const auto after = cursorResourceChecks;
    set(1);
    Check(cursorResourceChecks == after, "second deadline preserved");
    g_needsRefresh[role] = true;
    set(0);
    const auto refreshed = cursorResourceChecks;
    set(1);
    Check(cursorResourceChecks > refreshed, "refresh invalidates both inputs");
    g_enabledTypes = ~0u;
    g_needsRefresh[role] = true;
    set(0);
    const auto schemeDeadline = g_nextSourceProbe[role];
    simulatedTime += 10;
    set(1);
    Check(!g_compositeInputs[role] && g_nextSourceProbe[role] == schemeDeadline,
          "scheme base does not depend on the original");
    SetCursorHook(nullptr);
    Finish();
    for (auto h : all) DestroyCursor(h);
}

void SourceRefresh() {
    simulateScheme = true;
    g_watchStarted = true;  // Exercise the fallback with no registry subscription.
    HCURSOR original = Fixture(0xff123456);
    HCURSOR firstSource = Fixture(0xff456789);
    HCURSOR secondSource = Fixture(0xff789abc);
    schemeCursor = firstSource;
    SetCursorHook(original);
    const HCURSOR first = GetCursor();
    const unsigned initialReads = schemeBitmapReads;
    for (unsigned i = 0; i < 1000; ++i) {
        SetCursorHook(LoadCursorW(nullptr, IDC_ARROW));
        SetCursorHook(original);
    }
    Check(schemeBitmapReads == initialReads,
          "ordinary cursor transitions do not reread scheme bitmaps");
    schemeCursor = secondSource;
    simulatedTime += 1001;
    SetCursorHook(original);
    Check(GetCursor() != first && GetCursor() != original,
          "unnotified scheme change is discovered while the same role stays active");
    g_changeEvent = CreateEventW(nullptr, FALSE, TRUE, nullptr);
    schemeCursor = firstSource;
    SetCursorHook(original);
    Check(GetCursor() == first, "registry notification refreshes immediately and reuses old scheme");
    SetCursorHook(nullptr);
    Finish();
    simulateScheme = false;
    DestroyCursor(original);
    DestroyCursor(firstSource);
    DestroyCursor(secondSource);
}

void ChromiumCommandLines() {
    const std::pair<PCWSTR, bool> cases[] = {
        {L"app.exe --type=renderer --field-trial-handle=123", true},
        {L"\"C:\\Program Files\\app.exe\"\t\"--type=gpu-process\" --mojo-platform-channel-handle=456", true},
        {L"app.exe --type=utility --field-trial-handle=123", true},
        {L"app.exe --type=renderer", false},
        {L"app.exe --type=browser --field-trial-handle=123", false},
        {L"app.exe \"document --type=renderer --field-trial-handle=123\"", false},
        {L"app.exe --type=renderer-extra --field-trial-handle=123", false},
        {L"app.exe --type=renderer --other=--field-trial-handle=123", false},
        {L"app.exe --type=renderer \"--field-trial-handle=123\"", true},
        {L"app.exe --type=ren\"derer\" --field-trial-handle=123", true},
    };
    for (const auto& [line, expected] : cases) {
        simulatedCommandLine = line;
        Check(IsChromiumChildProcess() == expected, "Chromium switches respect argument boundaries and quotes");
    }
    simulatedCommandLine = nullptr;
    Finish();
}

void IndicatorColors() {
    CursorImage image;
    image.width = image.height = 32;
    image.colorHasAlpha = true;
    image.color.assign(32*32, 0);
    image.mask.assign(32*32, 0xffffff);
    constexpr uint32_t body = 0xf8f8f8, edge = 0x0c1e35;
    for (int y = 3; y <= 22; ++y) {
        for (int x = 3; x <= 22; ++x) {
            const int offset = std::min({x-3, 22-x, y-3, 22-y});
            image.color[y*32+x] = offset == 0 ? 0x55ff0000 :
                (0xff000000 | (offset == 1 ? edge : body));
        }
    }
    Check(PointerOutline(image, body) == edge, "ignore translucent shadows when sampling edges");
    const auto sample = ParseIndicatorColor(L" OuTLine ");
    const IndicatorColor light{ColorMode::Custom, body}, dark{ColorMode::Custom, edge};
    Check(sample.mode == ColorMode::Outline && ParseIndicatorColor(L"outlines").mode == ColorMode::Auto,
          "recognize outline as a complete preset");
    const auto mainColor = ParseIndicatorColor(L" CURSOR ");
    const auto accent = ParseIndicatorColor(L" cursorAccent ");
    Check(mainColor.mode == ColorMode::Cursor && accent.mode == ColorMode::CursorAccent &&
          ParseIndicatorColor(L"cursoraccent").mode == ColorMode::CursorAccent &&
          ParseIndicatorColor(L"cursorAccents").mode == ColorMode::Auto &&
          ParseIndicatorColor(L"accent").mode == ColorMode::Accent, "distinct pointer and Windows presets");
    auto colored = image;
    constexpr uint32_t blue = 0x0064a0;
    for (int y = 12; y < 18; ++y)
        for (int x = 12; x < 18; ++x) colored.color[y*32+x] = 0xff000000 | blue;
    for (auto shape : {IndicatorShape::Circle}) {
        const auto swapped = ResolveIndicator(colored, {shape, mainColor, accent, accent});
        Check(swapped.icon == body && swapped.background == blue && swapped.border == blue,
              "use main color for the icon and pointer accent for fill and fixed frame");
        const auto regular = ResolveIndicator(colored, {shape, accent, mainColor, mainColor});
        Check(regular.icon == blue && regular.background == body && regular.border == body,
              "use pointer accent for the icon and main color for fill and fixed frame");
        const auto low = ResolveIndicator(colored, {shape, mainColor, mainColor, accent});
        Check(low.icon == body && low.background == 0x181818 && low.border == blue,
              "only the low-contrast background changes for fixed presets");
    }
    const auto noFill = ResolveIndicator(colored, {IndicatorShape::None, mainColor, {}, accent});
    Check(noFill.icon == body && noFill.border == blue, "pointer presets work without a background");
    const auto same = ResolveIndicator(colored, {IndicatorShape::None, accent, {}, accent});
    Check(same.icon == blue && same.border == ContrastPaper(blue),
          "protect unbacked icons even with explicit pointer colors");
    const auto plain = ResolveIndicator(image, {IndicatorShape::None, {}, {}, {}});
    const auto fixedAccent = ResolveIndicator(image, {IndicatorShape::Circle, light, {}, accent});
    Check(plain.icon == fixedAccent.border, "fallback accent is shared by all fields");
    for (auto shape : {IndicatorShape::None, IndicatorShape::Circle}) {
        const bool backed = shape != IndicatorShape::None;
        const auto automatic = ResolveIndicator(image, {shape, light, dark, {}});
        Check(automatic.border == (backed ? 0xffffff : edge),
              "auto compares the edge with the visible adjacent color");
        const auto sampled = ResolveIndicator(image, {shape, sample, light, {}});
        Check(sampled.icon == edge && sampled.border == (backed ? edge : 0xffffff),
              "outline preset for the icon and automatic contrast");
        const auto explicitEdge = ResolveIndicator(image, {shape, dark, sample, sample});
        Check(explicitEdge.icon == edge && (!backed || explicitEdge.background == 0xffffff) &&
              explicitEdge.border == (backed ? edge : 0xffffff),
              "preserve the icon and correct low-contrast backgrounds");
        const auto fixed = ResolveIndicator(image, {shape, light, sample, sample});
        Check((!backed || fixed.background == edge) && fixed.border == edge,
              "preserve explicitly sampled frame on an identical background");
        const auto manual = ResolveIndicator(image, {shape, dark, light, backed ? light : dark});
        Check(manual.border == (backed ? body : 0xffffff),
              "custom frame is preserved, standalone outline is protected");
        const auto corrected = ResolveIndicator(image, {shape, dark, dark, {}});
        Check(corrected.border == (backed ? edge : 0xffffff),
              "check automatic frame against the corrected background");
        if (backed) {
            for (const auto preset : {ColorMode::Accent, ColorMode::Highlight}) {
                const IndicatorColor color{preset};
                const auto frame = ResolveIndicator(image, {shape, dark, light, color});
                const auto icon = ResolveIndicator(image, {shape, color, light, {}});
                Check(frame.border == icon.icon, "system color presets also work for the frame");
            }
        }
    }
    auto flat = image;
    std::fill(flat.color.begin(), flat.color.end(), 0xff000000 | body);
    Check(!PointerOutline(flat, body), "solid fill is not an outline");
    const auto fallback = ResolveIndicator(flat, {IndicatorShape::Circle, dark, sample, sample});
    Check(fallback.background == body && fallback.border == 0x181818,
          "missing outline uses the field default and shared dark fallback");
    image.colorHasAlpha = false;
    Check(!PointerOutline(image, body), "an inverted pointer cannot supply a fixed outline");
}

void ActionIndicators() {
    IndicatorColors();
    Check(!ParseIndicatorColor(L"wrong").rgb && ParseIndicatorColor(L"").mode == ColorMode::Auto &&
          ParseIndicatorColor(L" #fF7900 ").rgb == 0xff7900 &&
          ParseIndicatorColor(L"ACCENT").mode == ColorMode::Accent &&
          ParseIndicatorColor(L"highlight").mode == ColorMode::Highlight, "indicator color syntax");
    Check(OleSlot(0) == kUnknownSlot && OleSlot(8) == kUnknownSlot &&
          kMappings[OleSlot(1)].role == Role::Unavailable &&
          kMappings[OleSlot(2)].type == CursorType::DragMove &&
          kMappings[OleSlot(3)].type == CursorType::DragCopy &&
          kMappings[OleSlot(4)].type == CursorType::DragLink &&
          OleSlot(5) == OleSlot(2) && OleSlot(6) == OleSlot(3) && OleSlot(7) == OleSlot(4),
          "OLE action identities including scroll variants");
    for (WORD id = 2; id <= 7; ++id) {
        Check(PointerGroupForType(kMappings[OleSlot(id)].type) == PointerGroup::MoveAndResize,
              "drag actions use move and resize transparency");
    }
    for (int n : {32, 40, 48, 64, 96, 128}) {
        CursorImage base;
        base.width = base.height = n;
        base.colorHasAlpha = true;
        base.color.resize(n*n);
        base.mask.assign(n*n, 0xffffff);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n/2; ++x) base.color[y*n+x] = 0xff00bada;
        for (auto shape : {IndicatorShape::None, IndicatorShape::Circle}) {
            CursorSource src;
            src.frames.push_back({base, 0});
            src.indicator = {shape, 0xff8800, 0xffffff, 0x181818};
            int w = 0, h = 0;
            for (auto action : {CursorType::DragCopy, CursorType::DragMove, CursorType::DragLink}) {
                const auto result = ComposeIndicator(src, action, BaseLayout::Arrow);
                Check(result.frames.size() == 1, "compose static arrow");
                const auto& out = result.frames[0].image;
                if (!w) { w = out.width; h = out.height; }
                Check(w == out.width && h == out.height && w >= n && (shape == IndicatorShape::None || w > n) &&
                      !out.hotX && !out.hotY,
                      "common drag placement with right padding");
                for (int y = 0; y <= n*3/32; ++y)
                    for (int x = 0; x <= n*3/32; ++x)
                        Check(out.color[y*w+x] == base.color[y*n+x], "no fringe on click");
                int edge = w;
                for (int y = 0; y < n; ++y)
                    Check(std::equal(base.color.begin()+y*n, base.color.begin()+y*n+n/2,
                                     out.color.begin()+y*w), "preserve visible base");
                for (int j = 0; j < w*h; ++j) {
                    if (out.color[j] != 0xff00bada && out.color[j] >> 24 >= 96)
                        edge = std::min(edge, j%w);
                }
                Check(edge < w && edge >= n/2+int(std::ceil(1.5*n/32.)), "scaled contour gap");
                const auto plain = RasterBadge(n/2,action,{IndicatorShape::None, 0xff0000});
                const auto plate = RasterBadge(n/2,action,{IndicatorShape::Circle, 0xff0000});
                const int pad = (plate.size-plain.size)/2;
                for (int y = 0; y < plain.size; ++y)
                    for (int x = 0; x < plain.size; ++x)
                        Check((plain.pixels[y*plain.size+x] == 0xffff0000) ==
                              (plate.pixels[(y+pad)*plate.size+x+pad] == 0xffff0000),
                              "plate does not alter the glyph");
            }
            src.frames[0].image = Mirror(base);
            const auto mirrored = ComposeIndicator(src, CursorType::DragCopy, BaseLayout::Arrow);
            const auto& out = mirrored.frames.front().image;
            Check(out.width == w && out.hotX == w-1 && out.height == h, "mirror placement");
        }
    }
    // A low base leaves room on its right, but not on the ideal diagonal.
    CursorImage low{32,32,2,18};
    low.colorHasAlpha = true;
    low.color.resize(1024);
    low.mask.resize(1024);
    for (int y = 12; y < 32; ++y) std::fill_n(low.color.begin()+y*32, 12, 0xff112233);
    CursorSource lowSource;
    lowSource.frames.push_back({low,0});
    auto fitted = ComposeIndicator(lowSource, CursorType::DragCopy, BaseLayout::Arrow);
    Check(fitted.frames[0].image.width == 32 && fitted.frames[0].image.height == 32,
          "fit visible badge inside original canvas before padding");
    std::fill(low.color.begin(), low.color.end(), 0);
    low.hotX = 8;
    low.hotY = 29;
    low.color[29*32+8] = 0xffffffff;
    lowSource.frames.front().image = low;
    lowSource.indicator.shape = IndicatorShape::Circle;
    fitted = ComposeIndicator(lowSource, CursorType::DragCopy, BaseLayout::Arrow);
    Check(fitted.frames[0].image.width == 32 && fitted.frames[0].image.height == 32,
          "use free space above a low hotspot before padding");
    CursorImage arrow;
    arrow.width = arrow.height = 128;
    arrow.colorHasAlpha = true;
    arrow.color.resize(128*128);
    arrow.mask.assign(128*128, 0xffffff);
    arrow.color[0] = 0xffffffff;
    arrow.mask[0] = 0;
    const int edge = 32*64 + 32 + 20;
    for (uint32_t rgb : {0xc9484eu, 0xffb900u}) {
        const auto style = ResolveIndicator(arrow, {IndicatorShape::None, {ColorMode::Custom, rgb}});
        const auto out = RasterBadge(64, CursorType::DragCopy, style);
        const auto outline = ContrastPaper(rgb);
        Check(out.pixels[edge] == (0xff000000 | outline) &&
              (out.pixels[edge+3] & 0xffffff) == outline &&
              (out.pixels[edge+3] >> 24) > 0 && (out.pixels[edge+3] >> 24) < 255 &&
              !out.pixels[edge+4], "single thin outline on unbacked indicators");
    }
    const auto custom = RasterBadge(64, CursorType::DragCopy,
                                      {IndicatorShape::None, 0xffffff, 0, 0x0c1e35});
    Check(custom.pixels[edge] == 0xff0c1e35, "render the selected outline color");
    HMODULE ole = LoadLibraryW(L"ole32.dll");
    Check(ole != nullptr, "load native drag resources");
    if (ole) {
        const auto before = GetCursor();
        g_isOffice = false;
        for (int id = 1; id <= 7; ++id) {
            HCURSOR h = LoadCursorW(ole, MAKEINTRESOURCEW(id));
            Check(h && ReadResourceSlot(h, false).slot == OleSlot(id) &&
                  ReadResourceSlot(h, true).target == Target::Office, "recognize OLE pointer");
            if (!h) continue;
            const auto bit = TypeBit(kMappings[OleSlot(id)].type);
            g_enabledTypes &= ~bit;
            SetCursorHook(h);
            Check(GetCursor() == h, "individual switch disables OLE substitution");
            g_enabledTypes |= bit;
            SetCursorHook(h);
            Check(GetCursorHook() == h, "logical OLE handle preserved");
            const auto first = GetCursor();
            Check(first && first != h, "OLE pointer is actually replaced");
            if (id == 3) {
                const auto index = static_cast<size_t>(Role::Indicator);
                g_indicators.shape = IndicatorShape::Circle;
                g_needsRefresh[index] = true;
                SetCursorHook(h);
                Check(GetCursor() != first && GetCursor() != h,
                      "a new shape invalidates the cached indicator");
                g_indicators = {};
                g_needsRefresh[index] = true;
                SetCursorHook(h);
                Check(GetCursor() == first, "restore the previous indicator instance");
                const auto initial = g_sources[index]->indicator;
                g_indicators.icon = {ColorMode::Custom, 0xffffff};
                g_indicators.outline = {ColorMode::Custom, initial.border == 0x0c1e35 ? 0x343434u : 0x0c1e35u};
                g_needsRefresh[index] = true;
                SetCursorHook(h);
                const auto colored = GetCursor();
                g_indicators.outline.rgb ^= 1;
                g_needsRefresh[index] = true;
                SetCursorHook(h);
                Check(GetCursor() != colored && GetCursor() != h, "outline-only changes invalidate cached instances");
                g_indicators = {};
                g_needsRefresh[index] = true;
            }
        }
        SetCursor(before);
        FreeLibrary(ole);
    }
    Finish();
}

void SourceFilters() {
    Check(!ReplacementEnabled({kUnknownSlot, Target::Other}), "unknown never substituted");
    for (auto target : {Target::Windows, Target::Office, Target::Chromium, Target::Gecko,
                        Target::Qt, Target::Vcl, Target::Other}) {
        const CursorMatch match{OleSlot(1), target};
        g_enabledTargets = ~TargetBit(target);
        Check(!ReplacementEnabled(match), "source disabled");
        g_enabledTargets = TargetBit(target);
        Check(ReplacementEnabled(match), "source isolated");
        g_processExcluded = true;
        Check(!ReplacementEnabled(match), "excluded process");
        g_processExcluded = false;
    }
    Finish();
}

void Recognition() {
    HMODULE ole = LoadLibraryW(L"ole32.dll");
    auto a = LoadCursorW(ole, MAKEINTRESOURCEW(2));
    auto b = LoadCursorW(ole, MAKEINTRESOURCEW(5));
    const auto first = ReadResourceSlot(a, false);
    const auto second = ReadResourceSlot(b, false);
    Check(a && b && first.original == a && second.original == b && first.resourceId == 2 &&
          second.resourceId == 5 && first.slot == second.slot, "two inputs retain their identity");
    const auto office = ReadResourceSlot(a, true);
    Check(office.target == Target::Office && first.target == Target::Windows, "same raster, different context");
    g_enabledTypes = 0;
    g_enabledTargets = ~0u;
    SetCursorWithRules(a, [](const CursorMatch& m) {
        return m.original && m.resourceId == 2 ? OleSlot(1) : kUnknownSlot;
    });
    Check(GetCursor() != a && GetCursorHook() == a, "hook resolves rule with all automatic types off");
    Check(IdentifyPointerGroup(GetCursor()) == PointerGroup::MoveAndResize,
          "refresh classifies the original drag, not the assigned no-drop");
    Check(OfficeShapeCandidate(L"mfc140u.dll", 30987) && OfficeShapeCandidate(L"RICHED20.dll", 107) &&
          OfficeShapeCandidate(L"GrooveIntlResource.dll", 1) &&
          !OfficeShapeCandidate(L"GrooveIntlResource.dll", 21) &&
          !OfficeShapeCandidate(L"other.dll", 30987), "Office compatibility and exclusions");
    Check(!OfficeShapeCandidate(L"", 0) && !OfficeResourceModule(L"other.dll") &&
          WebEngine(nullptr, false) == Target::Other && OfficeResourceModule(L"WWLIB.dll"),
          "module gates for named resources");
    Check(WebFamily{0, true, false}.Engine() == Target::Other &&
          WebFamily{1, true, false}.Engine() == Target::Chromium &&
          WebFamily{1, true, true}.Engine() == Target::Other &&
          WebFamily{3, false, true}.Engine() == Target::Chromium &&
          WebFamily{0, true, true, 12}.Engine() == Target::Gecko &&
          WebFamily{0, true, false, 15}.Engine() == Target::Other,
          "independent web families, strict panning in an Office host");
    Check(ModuleIdentity{L"xul.dll", L"Firefox", L"Mozilla Foundation"}.Gecko() &&
          !ModuleIdentity{L"xul.dll", L"Unrelated", L"Unrelated"}.Gecko(),
          "engine provenance independent of grab and grabbing");
    Check(!ModuleIdentity{L"wwlib.dll", L"Foreign", L"Foreign"}.Office() &&
          ModuleIdentity{L"wwlib.dll", L"Microsoft Office", L"Microsoft Corporation"}.Office(),
          "Office requires product provenance");
    const ModuleIdentity excel{L"excel.exe", L"Microsoft Office", L"Microsoft Corporation"};
    Check(HasModuleName(ComponentName(L"wwlib.dll", excel), L"excel.exe"),
          "a conflicting filename cannot repurpose a confirmed component");
    std::wstring_view shortVersion(L"bad");
    Check(VersionBlock::Next(shortVersion).key.empty() && shortVersion.empty(), "truncated version block");
    auto anonymous = Fixture(0xff1055aa, false);
    Check(ReadResourceSlot(anonymous, true).slot == kUnknownSlot &&
          ReadResourceSlot(anonymous, false).slot == kUnknownSlot,
          "a matching Office contour alone does not identify an anonymous cursor");
    DestroyCursor(anonymous);

    SetCursorHook(a);
    Check(GetCursor() == a, "empty rules preserve original");
    for (auto target : {Target::Windows, Target::Office, Target::Chromium, Target::Gecko,
                        Target::Qt, Target::Vcl, Target::Other}) {
        CursorMatch input{kUnknownSlot, target, Gesture::None, a, 2};
        g_enabledTargets = TargetBit(target);
        Check(!ReplacementEnabled(input) && SelectSlot(input, false, OleSlot(1)) == OleSlot(1) &&
              SelectSlot(input, true, OleSlot(1)) == kUnknownSlot, "assignment priority");
        SetCursorForMatch(a, input, OleSlot(1));
        Check(GetCursor() != a && GetCursorHook() == a, "explicit test replacement");
        auto display = GetCursor();
        Check(SetCursorHook(display) == a && GetCursor() == a, "no second transformation");
        g_enabledTargets = ~TargetBit(target);
        Check(SelectSlot(input, false, OleSlot(1)) == kUnknownSlot, "disabled known source");
        g_processExcluded = true;
        g_enabledTargets = TargetBit(target);
        Check(SelectSlot(input, false, OleSlot(1)) == kUnknownSlot, "excluded rule");
        g_processExcluded = false;
    }
    g_enabledTargets = ~0u;
    g_enabledTypes = TypeBit(CursorType::DragMove);
    CursorMatch drag{kUnknownSlot, Target::Other, Gesture::Drag};
    Check(SelectSlot(drag, false) == OleSlot(2), "operation-neutral drag");
    drag.slot = OleSlot(3);
    Check(!ReplacementEnabled(drag), "explicit disabled copy cannot become move");
    SetCursorHook(nullptr);
    Finish();
    FreeLibrary(ole);
}

void ResourceBudget() {
    CursorImage image;
    image.width = 66;
    image.height = 65;
    image.hotX = 2;
    image.hotY = 5;
    image.colorHasAlpha = true;
    image.mask.resize(66 * 65);
    image.color.assign(image.mask.size(), 0xff31629a);
    auto source = std::make_shared<CursorSource>();
    for (unsigned i = 0; i < 129; ++i) {
        image.color[0] = 0xff000000 + i;
        source->frames.push_back({image, 3});
    }
    auto slot = SystemSlot(32655);
    const auto& mapping = kMappings[slot];
    auto& stored = g_sources[static_cast<size_t>(mapping.role)];
    stored = source;
    Replacement model{MakeReplacement(*source, mapping, false), false, ++g_nextGeneration};
    auto first = Fixture(0xff010101), second = Fixture(0xff020202);
    Check(model.cursor && OutputPixels(model.cursor, 129) == 129 * 66 * 65, "expanded ANI size");
    Check(TransparentCursorFor(model.cursor, 80) == model.cursor, "foreign ANI keeps input limit");
    auto a = InstanceFor(model, first, *source, mapping);
    auto b = InstanceFor(model, second, *source, mapping);
    Check(a && b && a != b && LogicalCursor(a) == first && LogicalCursor(b) == second,
          "distinct originals share frames, not handles");
    auto va = TransparentCursorFor(a, 80), vb = TransparentCursorFor(b, 80);
    Check(va != a && vb != b && LogicalCursor(va) == first && LogicalCursor(vb) == second,
          "expanded owned ANI can be reread");
    Check(g_extraFrames == kMaxExtraFrames && g_transparencyVariants.size() == 2 &&
          g_transparencyVariants[0].source == g_transparencyVariants[1].source,
          "equal animation sources are shared");
    Check(NewRampStride(true) == 4 && NewRampStride(false) == 2, "frame pressure is specific to ANI");
    const auto unused = MakeReplacement(*source, mapping, false);
    Check(unused && TransparentCursorFor(unused, 150) == unused && !FindTransparencySource(unused),
          "frame saturation rejects an unseen animation before caching its raster");
    DestroyCursor(unused);
    Check(TransparentCursorFor(b, 120) == b && TransparentCursorFor(a, 80) == va &&
          InstanceFor(model, first, *source, mapping) == a, "reuse at frame budget");
    const auto before = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    const auto gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    g_watchStarted = true;
    g_needsRefresh[size_t(mapping.role)] = false;
    g_nextSourceProbe[size_t(mapping.role)] = GetTickCount64() + 60000;
    for (WORD id = 32656; id <= 32662; ++id) {
        SetCursorForMatch(first, {SystemSlot(id), Target::Windows});
        Check(GetCursor() == first && g_replacements[SystemSlot(id)] &&
              !g_replacements[SystemSlot(id)]->cursor, "no rejected ANI templates");
    }
    SetCursorHook(nullptr);
    Check(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == before &&
          GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == gdi, "no allocation at frame cap");
    auto third = Fixture(0xff030303);
    Check(!InstanceFor(model, third, *source, mapping), "reject a fifth 129-frame instance");
    printf("published=%zu variants=%zu frames=%zu pixels=%zu/%zu user=%lu gdi=%lu\n",
           g_instances.size(), g_transparencyVariants.size(), g_extraFrames,
           g_replacementPixels, g_transparencyPixels, GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS),
           GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS));
    DestroyCursor(model.cursor);
    Finish();
    Check(!g_extraFrames && !g_replacementPixels && !g_transparencyPixels &&
          Readable(a) && Readable(b) && Readable(va) && Readable(vb), "published handles survive unload");
    for (auto h : {first, second, third}) DestroyCursor(h);
}

void TransparencyPressure() {
    auto& prefs = g_pointerTransparency;
    prefs.enabled = true;
    prefs.groups = ~0u;
    prefs.idlePercent = 90;
    prefs.activePercent = 0;
    prefs.idleTransitionMs = 1000;
    prefs.restoreMs = 200;
    for (int stride = 1; stride <= 4; ++stride) {
        for (int dir : {0, 1}) {
            PointerTransparencySettings test = prefs;
            if (dir) std::swap(test.activePercent, test.idlePercent);
            const auto high = TransparencyStepForPercent(90);
            unsigned last = 0;
            for (unsigned i = 0; i <= high; i += 8) {
                const auto step = BudgetedStep(i, stride, test);
                Check(last <= step && step <= high, "ordered ramp grid");
                last = step;
            }
            Check(!BudgetedStep(0, stride, test) && BudgetedStep(high, stride, test) == high,
                  "exact endpoints for both directions");
            test.activePercent = 90;
            test.idlePercent = 100;
            for (unsigned i = high; i <= 255; ++i)
                Check(BudgetedStep(i, stride, test) == i, "fine alpha under pressure");
        }
    }
    std::vector<HCURSOR> inputs;
    for (int i=0; i<14; ++i) inputs.push_back(Fixture(0xff123456, false));
    const auto idle = TransparencyStepForPercent(90);
    size_t published = 0;
    for (int round = 0; round < 2; ++round) {
        for (const auto h : inputs) {
            TransparencyRamp ramp;
            ramp.SnapTo(0, 0);
            for (bool toIdle : {true, false}) {
                const unsigned duration = toIdle ? 1000 : 200;
                const unsigned start = toIdle ? 0 : 1100;
                unsigned last = toIdle ? 0 : idle;
                for (unsigned t = 0; t <= duration; t += 10) {
                    const auto step = PointerTransparencyStep(ramp, prefs, toIdle, start + t);
                    if (!step) continue;
                    const auto actual = TransparentCursorFor(h, step, true);
                    const auto* v = FindTransparencyVariant(actual);
                    Check(v && actual != h && LogicalCursor(actual) == h,
                          "a shared image retains a private native handle");
                    if (!v) continue;
                    Check(toIdle ? v->step >= last : v->step <= last, "no reverse frames");
                    if (step == idle) Check(v->step == idle, "idle remains exact under pressure");
                    last = v->step;
                }
            }
        }
        if (round) Check(g_transparencyVariants.size() == published, "the second ramp is fully reused");
        published = g_transparencyVariants.size();
    }
    size_t representatives = 0;
    for (const auto& v : g_transparencyVariants) representatives += v.firstForSource;
    Check(published < kMaxTransparencyVariants && representatives == 1, "one indexed raster");
    CursorSource changed = *g_transparencyVariants.front().source;
    changed.frames[0].image.color[7] ^= 1;
    Check(!SameTransparencyFrames(changed, *g_transparencyVariants.front().source),
          "sampling cannot merge a difference inside a frame");
    const auto first = g_transparencyVariants.front();
    const auto prior = Fixture(0xff223344, false);
    prefs.idlePercent = 22;
    const auto oldStep = TransparencyStepForPercent(22);
    const auto saved = TransparentCursorFor(prior, oldStep, true);
    prefs.idlePercent = 90;
    Check(saved != prior && BudgetedStep(oldStep, FindTransparencyVariant(saved)->stride, prefs) != oldStep,
          "old endpoint becomes an intermediate level off the new grid");
    for (unsigned step = 1; step <= 255 && g_transparencyVariants.size() + 1 < kMaxTransparencyVariants; ++step)
        TransparentCursorFor(inputs.front(), step);
    const auto last = Fixture(0xff010203, false);
    Check(g_transparencyVariants.size() + 1 == kMaxTransparencyVariants &&
          TransparentCursorFor(last, 8, true) == last, "reserve final slot for an endpoint");
    const auto end = TransparentCursorFor(last, idle, true);
    Check(end != last && FindTransparencyVariant(end)->step == idle &&
          g_transparencyVariants.size() == kMaxTransparencyVariants, "last endpoint fits exactly");
    Check(TransparentCursorFor(prior, oldStep, true) == saved,
          "reuse an old exact level if the new grid cannot fit");
    const auto extra = Fixture(0xff00ffff, false);
    simulateScheme = true;
    schemeCursor = extra;
    const auto before = schemeBitmapReads;
    Check(TransparentCursorFor(extra, 128) == extra && schemeBitmapReads == before,
          "a new handle cannot allocate or read pixels after saturation");
    Check(TransparentCursorFor(first.original, first.step) == first.cursor, "previous variant still reachable");
    Finish();
    for (auto h : inputs) DestroyCursor(h);
    DestroyCursor(prior);
    DestroyCursor(last);
    DestroyCursor(extra);
}

void CacheBoundaries() {
    CursorImage image;
    image.width = image.height = 256;
    image.colorHasAlpha = true;
    image.color.assign(65536, 0xff215f92);
    image.mask.resize(65536);
    auto src = std::make_shared<CursorSource>();
    src->frames.push_back({image, 0});
    const auto& mapping = kMappings[SystemSlot(32655)];
    g_sources[size_t(mapping.role)] = src;
    std::vector<HCURSOR> originals;
    for (int i = 0; i < 65; ++i) originals.push_back(Fixture(0xff010101 + i));
    Replacement model{nullptr, false, ++g_nextGeneration};
    model.cursor = MakeCursor(image);
    HCURSOR published = nullptr;
    for (unsigned i = 0; i < originals.size(); ++i) {
        auto h = InstanceFor(model, originals[i], *src, mapping);
        if (!i) published = h;
        Check(bool(h) == (i < 64), "pixel threshold");
        if (h) Check(LogicalCursor(h) == originals[i], "pixel threshold identity");
    }
    Check(g_replacementPixels == kMaxReplacementPixels && g_instances.size() == 64 &&
          InstanceFor(model, originals[0], *src, mapping) == published, "reuse after pixel saturation");
    g_watchStarted = true;
    g_needsRefresh[size_t(mapping.role)] = false;
    g_nextSourceProbe[size_t(mapping.role)] = GetTickCount64() + 60000;
    const auto user = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    const auto gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
    for (WORD id = 32656; id <= 32662; ++id) {
        SetCursorForMatch(originals.back(), {SystemSlot(id), Target::Windows});
        Check(GetCursor() == originals.back() && g_replacements[SystemSlot(id)] &&
              !g_replacements[SystemSlot(id)]->cursor, "no rejected static templates");
    }
    SetCursorHook(nullptr);
    Check(GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS) == user &&
          GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) == gdi, "no allocation at pixel cap");
    for (unsigned i = 1; i <= 65; ++i) {
        auto h = TransparentCursorFor(model.cursor, i);
        Check((h != model.cursor) == (i <= 64), "transparency pixel threshold");
    }
    Check(g_transparencyPixels == kMaxTransparencyPixels, "separate pixel limits");
    DestroyCursor(model.cursor);
    Finish();
    Check(Readable(published), "published cursor survives pixel saturation and unload");
    for (auto h : originals) DestroyCursor(h);
}

void DragSources() {
    for (auto id : {32763, 32766}) {
        const auto m = VclRole(id, L"");
        Check(m.target == Target::Vcl && m.gesture == Gesture::Drag, "VCL drag resource");
        Check(SelectSlot(m, false) == OleSlot(2), "neutral VCL drag");
        g_enabledTypes &= ~TypeBit(CursorType::DragMove);
        Check(!ReplacementEnabled(m), "disabled move restores neutral drag");
        g_enabledTypes = ~0u;
    }
    for (auto [module, id] : {std::pair{L"wwlib.dll",1020}, {L"EXCEL.EXE",269},
                              {L"GRAPH.EXE",264}, {L"VISLIB.dll",10001}, {L"oart.dll",2025}}) {
        Check(OfficeDragSlot(module, id) == OleSlot(3) && OfficeDragSlot(L"foreign.dll", id) == kUnknownSlot,
              "exact Office copy pairs");
        g_enabledTypes &= ~TypeBit(CursorType::DragCopy);
        Check(!ReplacementEnabled({OfficeDragSlot(module, id), Target::Office}), "explicit copy off");
        g_enabledTypes = ~0u;
    }
    Check(!CleanResource(nullptr, L"wwlib.dll", 1340) &&
          !CleanResource(LoadCursorW(nullptr, IDC_ARROW), L"wwlib.dll", 1340),
          "clean resource requires the original module");
    const auto word = OfficeDragSlot(L"WWLIB.dll", 1360);
    Check(word != OleSlot(3) && word < kMappings.size() && kMappings[word].cleanId == 1340 &&
          kMappings[word].type == CursorType::DragCopy, "Word copy retains move base");
    Check(OfficeDragSlot(L"oart.dll",2048) == kUnknownSlot &&
          OfficeDragSlot(L"winproj.exe",1036) == kUnknownSlot &&
          OfficeDragSlot(L"wwlib.dll",1040) == kUnknownSlot, "ordinary and unconfirmed drags");
    for (auto target : {Target::Windows, Target::Office, Target::Chromium, Target::Gecko,
                        Target::Qt, Target::Vcl, Target::Other}) {
        CursorMatch input{kUnknownSlot,target,Gesture::Drag};
        Check(SelectSlot(input,false) == OleSlot(2), "uniform drag");
        g_enabledTargets &= ~TargetBit(target);
        Check(!ReplacementEnabled(input), "neutral drag obeys source");
        g_enabledTargets = ~0u;
    }
    Finish();
}

void IndicatorFrames() {
    CursorImage mono{32,32,0,0};
    mono.mask.resize(2048);
    Check(!PointerColor(mono, false), "monochrome palette donor without color pixels");
    PrepareIndicatorBase(mono);
    Check(mono.colorHasAlpha && PointerColor(mono, false) == 0u, "use the first monochrome frame");

    CursorImage base{32,32,15,15};
    base.colorHasAlpha = true;
    base.color.assign(1024, 0xff003344);
    base.mask.assign(1024, 0);
    CursorSource source;
    source.indicator = {IndicatorShape::Circle, 0xff8800, 0xffffff, 0x181818};
    source.frames.push_back({base, 4});
    base.hotX += 2;
    base.hotY -= 1;
    source.frames.push_back({base, 9});
    auto result = ComposeIndicator(source, CursorType::DragCopy, BaseLayout::Centered);
    Check(result.frames.size() == 2 && result.frames[1].duration == 9, "keep animation");
    auto center = [](const CursorImage& im) {
        const auto i = std::find(im.color.begin(), im.color.end(), 0xffff8800)-im.color.begin();
        return std::pair{i%im.width-im.hotX, i/im.width-im.hotY};
    };
    Check(center(result.frames[0].image) == center(result.frames[1].image), "one animated position");
    auto h = MakeReplacement(source, kMappings[OleSlot(3)], false);
    Check(h != nullptr, "expanded native animation");
    DWORD steps = 0, rate = 0;
    auto fn = CursorFrameInfo();
    auto first = fn(h,0,0,&rate,&steps);
    auto actual = ReadCursorSource(h,false,first,steps,fn);
    Check(steps == 2 && actual.frames.size() == 2 && actual.frames[0].duration == 4 &&
          actual.frames[1].duration == 9 && actual.frames[0].image.width > 32 &&
          center(actual.frames[0].image) == center(actual.frames[1].image),
          "expanded native animation keeps the relative position and rates");

    // A text-brush indicator uses the animated I-beam and a separate arrow palette.
    constexpr auto role = Role::TextBrush;
    constexpr auto index = size_t(role);
    simulateScheme = true;
    schemeCursor = h;
    monitoredFrame = fn(h, 0, 1, &rate, &steps);
    simulatedAccent = 0xaa;
    g_indicators.icon = {ColorMode::Accent};
    Check(RefreshSource(role) && frameReads == 1 && g_sources[index]->indicator.icon == 0xaa0000,
          "read the complete animation and the current accent");
    auto saved = g_sources[index];
    simulatedTime = g_nextSourceProbe[index];
    Check(RefreshSource(role) && frameReads == 1 && g_sources[index] == saved &&
          g_nextSourceProbe[index] > simulatedTime, "unchanged indicator skips animation decoding");
    // Keep the same first frame and simulate stale metadata on just the last step.
    auto stale = std::make_shared<CursorSource>(*saved);
    stale->frames.back().duration++;
    g_sources[index] = stale;
    Check(RefreshSource(role) && frameReads == 2 && *g_sources[index] == *saved,
          "a later timing change forces a fresh animation");
    stale = std::make_shared<CursorSource>(*saved);
    stale->frames.back().nativeFrame = first;
    Check(stale->frames == saved->frames, "native identities do not prevent sharing the same artwork");
    g_sources[index] = stale;
    Check(RefreshSource(role) && frameReads == 3 && *g_sources[index] == *saved,
          "a different later handle refreshes the probe even for identical artwork");
    saved = g_sources[index];
    simulatedAccent = 0xbb;
    simulatedTime = g_nextSourceProbe[index];
    Check(RefreshSource(role) && g_sources[index]->indicator.icon == 0xbb0000 &&
          g_sources[index] != saved, "system color changes refresh an animated indicator");
    const auto reads = frameReads;
    g_needsRefresh[index] = true;
    Check(RefreshSource(role) && frameReads == reads+1, "explicit invalidation rereads all frames");
    source.frames[1].duration = 12;
    schemeCursor = MakeReplacement(source, kMappings[OleSlot(3)], false);
    Check(schemeCursor && RefreshSource(role) && g_sources[index]->frames.size() == 2 &&
          g_sources[index]->frames[1].duration == 12, "a new scheme animation replaces the old frames");
    DestroyCursor(schemeCursor);
    schemeCursor = monitoredFrame = nullptr;
    simulateScheme = false;
    simulatedAccent = 0;
    g_indicators = {};
    DestroyCursor(h);
    base.colorHasAlpha = false;
    base.mask[0] = base.color[0] = 0xffffff;
    source.frames = {{base,0}};
    result = ComposeIndicator(source, CursorType::DragLink, BaseLayout::Centered);
    Check(result.frames[0].image.mask[0] && result.frames[0].image.color[0] == 0xffffff,
          "preserve XOR");
    base.width = base.height = 256;
    base.color.assign(65536,0xffffff);
    base.mask.assign(65536,0);
    source.frames = {{base,1},{base,2}};
    Check(ComposeIndicator(source, CursorType::DragCopy, BaseLayout::Centered).frames.empty(),
          "refuse oversized animation");
}

void ExtraActions() {
    struct Pair { PCWSTR module; WORD id; Role role; CursorType type; PointerGroup group; };
    constexpr auto input = PointerGroup::InputAndSelection, move = PointerGroup::MoveAndResize,
                   link = PointerGroup::LinksAndButtons, busy = PointerGroup::BusyAndUnavailable;
    const Pair cases[] = {
        {L"WWLIB.DLL",1225,Role::Indicator,CursorType::Brush,input},
        {L"ppintl.dll",3868,Role::Indicator,CursorType::Brush,input},
        {L"wwlib.dll",1200,Role::TextBrush,CursorType::Brush,input},
        {L"excel.exe",290,Role::CellBrush,CursorType::Brush,input},
        {L"wwlib.dll",1424,Role::Indicator,CursorType::Rotate,move},
        {L"oart.dll",2031,Role::Indicator,CursorType::Rotate,move},
        {L"oart.dll",2032,Role::RotateHover,CursorType::Rotate,move},
        {L"oart.dll",2030,Role::RotateActive,CursorType::Rotate,move},
        {L"wwlib.dll",1330,Role::Indicator,CursorType::Anchor,move},
        {L"mshtml.dll",9817,Role::Indicator,CursorType::Menu,link},
        {L"edgehtml.dll",9817,Role::Indicator,CursorType::Menu,link},
        {L"shell32.dll",1002,Role::HelpHand,CursorType::HandHelp,link},
        {L"ExplorerFrame.dll",103,Role::BlockedHand,CursorType::HandBlocked,busy},
        {L"USER32",32663,Role::Indicator,CursorType::Disc,busy},
    };
    for (double grid : {16.,20.,24.,32.}) {
        const double s = std::round(grid/8.)*8/grid;
        const double end = 5-s-1.2;
        Check(std::abs(HelpGlyph(0,end,s)) < 1e-6 && std::abs(HelpGlyph(0,end+1.2,s)) < 1e-6 &&
              HelpGlyph(0,end+.6,s) > .599, "help gap after rounding");
    }
    const auto invalidOwner = [](PCWSTR name) {
        ICONINFOEXW info{sizeof(info)};
        wcscpy_s(info.szModName, name);
        CursorResource owner;
        return !owner.Resolve(info, nullptr);
    };
    Check(invalidOwner(L"\1xyz") && invalidOwner(L"\x0001" L"0000000000000002") &&
          invalidOwner(L"other-ppintl.dll"), "reject unverified resource handles");
    auto mapped = LoadLibraryExW(L"shell32.dll", nullptr, LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE);
    if (mapped) {
        wchar_t name[18]{};
        swprintf_s(name, L"\x0001%016llx", static_cast<unsigned long long>(uintptr_t(mapped)));
        Check(invalidOwner(name), "foreign 16-digit resource mapping");
        FreeLibrary(mapped);
    }
    Check(SystemSlot(32663) == kUnknownSlot, "disc is outside autoscroll");
    for (const auto& c : cases) {
        auto match = ActionResource(c.module, c.id, true);
        const bool office = c.group == input || c.group == move;
        Check(match.slot != kUnknownSlot && match.slot == MappingSlot(c.role,c.type) &&
              match.target == (office ? Target::Office : Target::Windows) &&
              KnownPointerGroup(nullptr,match) == c.group, "action identity and group");
        Check((ActionResource(c.module,c.id,false).slot == kUnknownSlot) == office &&
              ActionResource(L"unrelated.dll",c.id,true).slot == kUnknownSlot, "require source");
        g_enabledTypes = ~TypeBit(c.type);
        Check(!ReplacementEnabled(match) && KnownPointerGroup(nullptr,match) == c.group, "action off");
        g_enabledTypes = ~0u;
        g_enabledTargets = ~TargetBit(match.target);
        Check(!ReplacementEnabled(match), "source off");
        g_enabledTargets = ~0u;
        Check(RefreshSource(c.role), "fallback when no clean resource is available");
        const auto& source = *g_sources[size_t(c.role)];
        auto h = MakeReplacement(source,kMappings[match.slot],false);
        Check(h && Readable(h), "native action");
        if (h) DestroyCursor(h);
    }
    for (auto shape : {IndicatorShape::Circle, IndicatorShape::None}) {
        g_indicators = {shape};
        Check(RefreshSource(Role::BlockedHand), "resolve hand");
        auto style = g_sources[size_t(Role::BlockedHand)]->indicator;
        Check(style.icon == 0xdf0000 && IndicatorContrast(style.icon,
              shape == IndicatorShape::None ? style.border : style.background) >= 3,
              "automatic red and protective contrast");
        auto disc = RasterBadge(16,CursorType::Disc,style);
        Check(disc.pixels[(disc.size+1)*(disc.size/2)] ==
              (shape == IndicatorShape::None ? 0 : 0xff000000|style.background), "disc opening");
        auto one = RasterBadge(24,CursorType::Rotate,style,Role::RotateHover);
        auto two = RasterBadge(24,CursorType::Rotate,style,Role::RotateActive);
        Check(one.size == (shape == IndicatorShape::Circle ? 28 : 24) &&
              one.pixels != two.pixels, "standalone rotation size and state");
        for (auto role : {Role::RotateHover, Role::RotateActive}) {
            const auto plain = RasterBadge(24, CursorType::Rotate, {IndicatorShape::None, 0xff0000}, role);
            const auto circle = RasterBadge(24, CursorType::Rotate, {IndicatorShape::Circle, 0xff0000}, role);
            for (int y = 0; y < plain.size; ++y)
                for (int x = 0; x < plain.size; ++x) {
                    const auto a = plain.pixels[y*24+x], b = circle.pixels[(y+2)*28+x+2];
                    Check((a >> 16 & 255) == (b >> 16 & 255), "rotation ink aligned to hotspot");
                }
        }
        g_indicators.icon = {ColorMode::Custom, 0x123456};
        Check(RefreshSource(Role::BlockedHand) &&
              g_sources[size_t(Role::BlockedHand)]->indicator.icon == 0x123456, "explicit hand color");
    }
}

void SheetActions() {
    std::array<CursorImage, 4> family;
    for (int i = 0; i < 4; ++i) {
        auto& im = family[i];
        im.width = im.height = 8;
        im.hotX = (i & 1) ? 4 : 3;
        im.mask.assign(128, 0xffffff);
        std::fill_n(im.mask.begin(), (i & 1) ? 56 : 48, 0u);
        if (i & 2) {
            for (int pixel : {11, 18, 19, 20, 27}) im.mask[64 + pixel] = 0;
        }
    }
    std::array<unsigned, 4> order{0, 1, 2, 3};
    do {
        std::array<CursorImage, 4> permuted;
        for (int i = 0; i < 4; ++i) permuted[i] = family[order[i]];
        for (int i = 0; i < 4; ++i)
            Check(MatchSheet(permuted, 272 + i) == 272 + order[i], "sheet semantics survive ID changes");
    } while (std::next_permutation(order.begin(), order.end()));
    family[2].mask[64 + 11] = 0xffffff;
    Check(!MatchSheet(family, 272), "partial copy mark is ambiguous");
    family[2] = family[0];
    Check(!MatchSheet(family, 274), "duplicate sheet image is ambiguous");

    std::array<size_t,4> slots;
    for (int i = 0; i < 4; ++i) {
        const auto m = ActionResource(L"EXCEL.EXE",272+i,true);
        const auto slot = slots[i] = m.slot;
        Check(slot != kUnknownSlot && SelectSlot(m,false) == slot && m.target == Target::Office &&
              KnownPointerGroup(nullptr,m) == PointerGroup::MoveAndResize, "sheet group");
        Check(ActionResource(L"GRAPH.EXE",272+i,true).slot == kUnknownSlot &&
              ActionResource(L"EXCEL.EXE",272+i,false).slot == kUnknownSlot, "sheet scope");
        g_enabledTypes &= ~TypeBit(CursorType::Sheet);
        Check(!ReplacementEnabled(m) && SelectSlot(m,false,slot) == slot, "sheet switch");
        g_enabledTypes = ~0u;
        for (int j = 0; j < i; ++j) Check(slots[j] != slot, "distinct sheet identities");
    }
    for (auto shape : {IndicatorShape::None, IndicatorShape::Circle}) {
        for (int grid : {16,20,24,32,48,64}) {
            for (int i : {0,1}) {
                const IndicatorStyle style{shape,0xff9933,0xffffff,0x181818};
                const auto solid = RasterBadge(grid,kMappings[slots[i]].type,style);
                const auto copy = RasterBadge(grid,kMappings[slots[i+2]].type,style);
                const int mid = solid.size/2, y = mid-i*grid/8;
                Check(solid.size == copy.size && solid.pixels[y*solid.size+mid] == 0xffff9933 &&
                      copy.pixels[y*copy.size+mid] != 0xffff9933, "front sheet plus cutout");
                for (int p = 0; p < solid.size*solid.size; ++p) {
                    if (solid.pixels[p] != copy.pixels[p])
                        Check(std::abs(p%solid.size-mid) <= grid/4 && std::abs(p/solid.size-y) <= grid/4,
                              "Ctrl changes only the front sheet");
                }
            }
        }
    }
    Check(SheetGlyph(0,0,1,false,false)<0 && SheetGlyph(0,0,1,false,true)>0 &&
          SheetGlyph(0,6,1,true,false)<0 && SheetGlyph(0,6,1,false,false)>0,
          "D3b single and group extents");
}

void PointerRoles() {
    ICONINFOEXW info{};
    wcscpy(info.szModName, L"C:\\Office\\MSCOMCTL.OCX");
    wcscpy(info.szResName, L"IDC_NODROP");
    Check(IsNamedNoDrop(info,true,info.szModName) && !IsNamedNoDrop(info,false,info.szModName), "named Office no drop");
    info.wResID = 1;
    Check(!IsNamedNoDrop(info,true,info.szModName), "not a numbered resource");
    info.wResID = 0;
    wcscpy(info.szResName, L"IDC_NODROP2");
    Check(!IsNamedNoDrop(info,true,info.szModName), "no partial name");
    wcscpy(info.szResName, L"IDC_NODROP");
    wcscpy(info.szModName, L"other-mscomctl.ocx");
    Check(!IsNamedNoDrop(info,true,info.szModName), "no foreign named match");
    Check(PointerResource(L"tabcal.exe",200,false).slot == kUnknownSlot &&
          PointerResource(L"eudcedit.exe",109,false).slot == kUnknownSlot, "unconfirmed tools");
    Check(PointerResource(L"wwlib.dll",1447,true).slot == MappingSlot(Role::Pen,CursorType::Pen),
          "draw table pencil");

    const auto page = PointerResource(L"EXCEL.EXE",346,true);
    Check(page.slot == MappingSlot(Role::Pages,CursorType::Pages,3), "Excel diagonal inward");
    Check(PointerResource(L"EXCEL.EXE",349,true).slot == MappingSlot(Role::Pages,CursorType::Pages,7),
          "Excel diagonal outward");
    Check(PointerResource(L"VISLIB.DLL",10047,true).slot == SplitterSlot(kHorizontalResizeId) &&
          PointerResource(L"VISLIB.DLL",10004,true).slot == SystemSlot(kHorizontalResizeId), "guide vs pane");
    for (auto id : {344,345,346,347,348,349,350,351}) {
        auto m = PointerResource(L"excel.exe",id,true);
        g_enabledTypes = TypeBit(CursorType::Resize) | TypeBit(CursorType::SelectionArrows);
        Check(!ReplacementEnabled(m), "page does not inherit other switches");
        g_enabledTypes = TypeBit(CursorType::Pages);
        Check(ReplacementEnabled(m) && KnownPointerGroup(nullptr,m) == PointerGroup::MoveAndResize,
              "independent page setting");
    }
    g_enabledTypes = ~0u;
    for (auto& mapping : kMappings) {
        if (mapping.type != CursorType::Pages && mapping.type != CursorType::VerticalText &&
            mapping.type != CursorType::Pen && mapping.type != CursorType::Precision &&
            mapping.type != CursorType::Help && mapping.type != CursorType::Special &&
            mapping.type != CursorType::Arrow && mapping.type != CursorType::SelectionArrows) continue;
        Check(RefreshSource(mapping.role), "read scheme role");
        auto& source = *g_sources[size_t(mapping.role)];
        auto h = MakeReplacement(source,mapping,false);
        auto image = ReadCursor(h,false);
        Check(image.has_value(), "native role");
        if (image && mapping.role == Role::Pages) {
            Check(image->hotX == image->width/2 && image->hotY == image->height/2,
                  "center pages");
        }
        if (h) DestroyCursor(h);
    }
    for (auto id : {314,315,316,317,318,319,320,321})
        Check(PointerResource(L"excel.exe",id,true).slot == kUnknownSlot, "never map crop handles");
    for (auto module : {L"unrelated.dll", L"GrooveIntlResource.dll"})
        for (auto id : {21,259,10041,10047,1280,346,350,1461,1462})
            Check(PointerResource(module,id,true).slot == kUnknownSlot, "unrelated resource ID");
    Check(PointerResource(L"excel.exe",259,false).slot == kUnknownSlot, "require Office");
    Check(PointerResource(L"msftedit.dll",130,false).slot != PointerResource(L"msftedit.dll",129,false).slot &&
          PointerResource(L"wwlib.dll",1080,true).slot != PointerResource(L"onintl.dll",1017,true).slot,
          "preserve slant in both orientations");
}

void FirstExclusion() {
    // Reproduce the state at lock acquisition when the pre-lock observation
    // of g_hasExclusions was false and UpdateSettings just filled the list.
    auto original = Fixture(0xff123456);
    const CursorMatch match{SelectionSlot(4), Target::Chromium};
    simulateHostLookup = true;
    simulatedWindowAtPointer = AppWindow();
    g_excludedApplications = {L"new-host.exe"};
    for (bool fade : {false, true}) {
        g_hasExclusions = false;
        g_pointerTransparency = {fade, 50, 50, ~0u};
        g_transparencyGroups = fade ? ~0u : 0;
        g_activeTransparencyStep = 128;
        g_transparencyMessage = WM_APP + 4;
        SetCursorForMatch(original, match);
        Check(GetCursor() == original, "first exclusion blocks both effects during publication");
        g_hasExclusions = true;
        SetCursorForMatch(original, match);
        Check(GetCursor() != original && !!FindTransparencyVariant(GetCursor()) == fade,
              "allowed window recovers on the next event");
    }
    DestroyWindow(simulatedWindowAtPointer);
    simulatedWindowAtPointer = nullptr;
    simulateHostLookup = false;
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(original);
}

// Use the same synthetic art for unrelated and compatible resource owners.
// No product binary or particular desktop theme is required.
void VclFixture(bool form, bool complete) {
    wchar_t exe[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe))) {
        Check(false, "test module path");
        return;
    }
    std::wstring path(exe);
    path.resize(path.find_last_of(L"\\/") + 1);
    path += L"owner-" + std::to_wstring(GetCurrentProcessId()) + L"-";
    path.resize((std::max)(path.size(), size_t(145)), L'x');
    path += L".fixture";
    if (!CopyFileW(exe, path.c_str(), TRUE)) {
        Check(false, "create private resource fixture");
        return;
    }
    auto update = BeginUpdateResourceW(path.c_str(), TRUE);
    if (update) {
        // 32x32 monochrome cursor and one-entry GROUP_CURSOR directory.
        WORD group[] = {0, 2, 1, 32, 64, 1, 1, 308, 0, 1};
        DWORD cursor[77] = {0x00070009, 40, 32, 64, 0x00010001};
        cursor[12] = 0x00ffffff;
        cursor[21] = 0x007ffe00;
        char stream[] = "TPF0\005TForm\004Main";
        const auto add = [&](PCWSTR type, PCWSTR name, void* bytes, DWORD size) {
            Check(UpdateResourceW(update, type, name, 0, bytes, size), "add test resource");
        };
        if (form) add(RT_RCDATA, L"TESTFORM", stream, sizeof(stream));
        add(RT_CURSOR, MAKEINTRESOURCEW(1), cursor, sizeof(cursor));
        for (WORD id = 32762; id <= 32767; ++id) {
            if (complete || id == 32764)
                add(RT_GROUP_CURSOR, MAKEINTRESOURCEW(id), group, sizeof(group));
        }
        add(RT_GROUP_CURSOR, L"NEW_THEME_HEADERSPLIT", group, sizeof(group));
        add(RT_GROUP_CURSOR, L"NEW_THEME_UNKNOWN", group, sizeof(group));
        add(RT_GROUP_CURSOR, L"CANVAS_MOVEALL", group, sizeof(group));
        for (auto direction : {L"NS", L"EW", L"ALL", L"N", L"S", L"W", L"E", L"NE"}) {
            auto name = std::wstring(L"NEW_THEME_MOVE") + direction;
            add(RT_GROUP_CURSOR, name.c_str(), group, sizeof(group));
        }
        Check(EndUpdateResourceW(update, FALSE), "write test resources");
    } else {
        Check(false, "open resource fixture");
    }
    for (auto flags : {DWORD(DONT_RESOLVE_DLL_REFERENCES),
                       DWORD(LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE)}) {
        auto module = LoadLibraryExW(path.c_str(), nullptr, flags);
        Check(module != nullptr, "load resource fixture as data");
        if (module) {
            WebResources key;
            Check(key.Read(module) && key.count > 1 && key.bytes, "complete cursor pack fingerprint");
            WebResources over;
            over.bytes = 512 * 1024;
            Check(!over.Read(module), "large pack bypasses scan reuse");
            if (!form) {
                const auto h = static_cast<HCURSOR>(LoadImageW(module, L"NEW_THEME_UNKNOWN",
                                                               IMAGE_CURSOR, 32, 32, 0));
                Check(h != nullptr, "unknown cursor for automatic and explicit lookup");
                simulateHostLookup = true;
                simulatedTime += 2000;
                const auto scans = cursorGroupScans;
                for (int probe = 0; probe < 2; ++probe) {
                    simulatedTime += kCursorSourceProbeIntervalMs;
                    const auto match = IdentifyCursor(h);
                    Check(match.slot == kUnknownSlot && match.gesture == Gesture::None &&
                          cursorGroupScans == scans, "no module scan for an automatic miss");
                }
                static unsigned calls;
                calls = 0;
                const auto lookup = [](const CursorMatch& m) {
                    if (m.original && m.slot == kUnknownSlot && m.target == Target::Other) ++calls;
                    return kUnknownSlot;
                };
                const auto previous = GetCursor();
                const auto targets = g_enabledTargets.exchange(0);
                const auto message = g_transparencyMessage;
                g_transparencyMessage = WM_APP + 4;
                const auto groups = g_transparencyGroups.exchange(GroupBit(PointerGroup::Normal));
                const auto active = g_activeTransparencyStep.exchange(1);
                simulatedTime += kCursorSourceProbeIntervalMs;
                const auto checks = cursorResourceChecks;
                SetCursorWithRules(h, lookup);
                Check(cursorResourceChecks > checks && cursorGroupScans == scans && !calls,
                      "transparency identifies without rule scans when all sources are off");
                g_transparencyMessage = message;
                g_transparencyGroups = groups;
                g_activeTransparencyStep = active;
                g_enabledTargets = TargetBit(Target::Other);
                SetCursorWithRules(h, lookup);
                Check(cursorGroupScans > scans && calls == 1,
                      "rule lookup can resolve the source after an automatic miss");
                const auto resolved = cursorGroupScans;
                SetCursorWithRules(h, lookup);
                Check(cursorGroupScans == resolved && calls == 2, "reuse rule source until expiry");
                g_enabledTargets = targets;
                SetCursor(previous);
                simulateHostLookup = false;
                DestroyCursor(h);
            }
            const auto result = WebEngine(module, false);
            const auto reads = cursorResourceLoads;
            Check(result == Target::Other && WebEngine(module, true) == Target::Other &&
                  reads == cursorResourceLoads, "unchanged pack reuses complete scan across contexts");
            for (int size : {32, 48, 96}) {
                const auto verify = [&](PCWSTR name, bool recognized, size_t slot) {
                    auto h = static_cast<HCURSOR>(LoadImageW(module, name, IMAGE_CURSOR, size, size, 0));
                    Check(h != nullptr, "load synthetic cursor");
                    if (!h) return;
                    const auto match = ReadResourceSlot(h, false);
                    Check(match.original == h && (recognized
                          ? match.target == Target::Vcl && match.slot == slot
                          : match.target == Target::Other && match.slot == kUnknownSlot),
                          "resource family and role must agree");
                    g_enabledTargets = TargetBit(Target::Other);
                    Check(!ReplacementEnabled(match), "other does not enable VCL");
                    g_enabledTargets = TargetBit(Target::Vcl);
                    Check(ReplacementEnabled(match) == recognized, "isolated VCL switch");
                    DestroyCursor(h);
                };
                verify(MAKEINTRESOURCEW(32764), form && complete, SplitterSlot(kVerticalResizeId));
                verify(L"NEW_THEME_HEADERSPLIT", form, SplitterSlot(kHorizontalResizeId));
                verify(L"NEW_THEME_UNKNOWN", false, kUnknownSlot);
                verify(L"CANVAS_MOVEALL", false, kUnknownSlot);
                verify(L"NEW_THEME_MOVEALL", form, SystemSlot(32654));
                verify(L"NEW_THEME_MOVENE", form, SystemSlot(32660));
            }
            if (form && complete && flags == DONT_RESOLVE_DLL_REFERENCES) {
                const auto other = path + L".duplicate";
                if (CopyFileW(path.c_str(), other.c_str(), TRUE)) {
                    auto sibling = LoadLibraryExW(other.c_str(), nullptr, flags);
                    Check(sibling && sibling != module, "two distinct owners with a shared prefix");
                    auto h = static_cast<HCURSOR>(LoadImageW(module, L"NEW_THEME_HEADERSPLIT",
                                                            IMAGE_CURSOR, 32, 32, 0));
                    Check(h != nullptr, "ambiguous owner probe");
                    if (h) {
                        ICONINFOEXW info{sizeof(info)};
                        const bool read = GetIconInfoExW(h, &info);
                        if (info.hbmColor) DeleteObject(info.hbmColor);
                        if (info.hbmMask) DeleteObject(info.hbmMask);
                        const auto target = ReadResourceSlot(h, false).target;
                        Check(read && target == (wcslen(info.szModName) < path.size()
                            ? Target::Other : Target::Vcl), "ambiguous prefix preserves original");
                        DestroyCursor(h);
                    }
                    if (sibling) FreeLibrary(sibling);
                    Check(DeleteFileW(other.c_str()), "release sibling fixture");
                } else {
                    Check(false, "create sibling fixture");
                }
            }
            FreeLibrary(module);
        }
    }
    // Same group directory, file and hotspot, different cursor pixels.
    WebResources prior;
    const auto readPack = [&](WebResources& key) {
        auto handle = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE);
        if (!handle) return false;
        const bool ok = key.Read(handle) && WebEngine(handle, false) == Target::Other;
        FreeLibrary(handle);
        return ok;
    };
    Check(readPack(prior), "pack before reload");
    update = BeginUpdateResourceW(path.c_str(), FALSE);
    if (update) {
        DWORD cursor[77] = {0x00070009, 40, 32, 64, 0x00010001};
        cursor[12] = 0x00ffffff;
        cursor[21] = 0x007ffe01;
        Check(UpdateResourceW(update, RT_CURSOR, MAKEINTRESOURCEW(1), 0, cursor, sizeof(cursor)) &&
              EndUpdateResourceW(update, FALSE), "change a single cursor bit");
        WebResources after;
        const auto before = cursorResourceLoads;
        Check(readPack(after) && prior != after && cursorResourceLoads > before,
              "changed payload invalidates family even with the same resource IDs");
    } else {
        Check(false, "reopen fixture resources");
    }
    Check(DeleteFileW(path.c_str()), "release test resource fixture");
}

void VclResources() {
    const auto verify = [](WORD id, PCWSTR name, size_t slot) {
        const auto match = VclRole(id, name);
        Check(match.target == Target::Vcl && match.slot == slot, "VCL resource role");
    };
    verify(32761, L"", SystemSlot(kLinkId));
    verify(32762, L"", kUnknownSlot);
    verify(32764, L"", SplitterSlot(kVerticalResizeId));
    verify(32765, L"", SplitterSlot(kHorizontalResizeId));
    verify(32767, L"", OleSlot(1));
    verify(0, L"vendor.Grid_hsplit", SplitterSlot(kHorizontalResizeId));
    verify(0, L"crVSplit", SplitterSlot(kVerticalResizeId));
    verify(0, L"ALT_HEADERSPLIT", SplitterSlot(kHorizontalResizeId));
    verify(0, L"Widget.VertSplit", SplitterSlot(kVerticalResizeId));
    verify(0, L"crHandPoint", SystemSlot(kLinkId));
    verify(0, L"crSqlWait", kUnknownSlot);
    verify(0, L"CR_DragLink", OleSlot(4));
    verify(0, L"DragCopy", OleSlot(3));
    verify(0, L"Tab_DragMove", OleSlot(2));
    verify(0, L"crNoDrop", OleSlot(1));
    WORD id = kFirstAutoscrollId;
    for (auto name : {L"pan_movens", L"pan_moveew", L"pan_moveall", L"pan_moven", L"pan_moves",
                      L"pan_movew", L"pan_movee", L"pan_movenw", L"pan_movene", L"pan_movesw", L"pan_movese"})
        verify(0, name, SystemSlot(id++));
    for (auto name : {L"", L"X_MOVEALL_2", L"DRAGREMOVE", L"MOVE", L"EDITVSPLIT", L"NEW_MOVETENSION"})
        Check(VclRole(0, name).target == Target::Other, "partial or unknown name");
    Check(VclRole(32760, L"VT_MOVEALL").target == Target::Other &&
          VclRole(32768, L"").target == Target::Other, "unknown ordinal");
    VclFixture(false, true);
    VclFixture(true, false);
    VclFixture(true, true);
    Finish();
}

void SelectionSetting() {
    selectionArrowsSetting = 0;
    UpdateSettings();
    Check(!(g_enabledTypes & TypeBit(CursorType::SelectionArrows)),
          "renamed selection setting preserves disabled value");
    Check(!(g_smoothingTypes & TypeBit(CursorType::SelectionArrows)),
          "a disabled replacement does not prepare smoothing for its shared source");
    selectionArrowsSetting = 1;
    UpdateSettings();
    Check((g_enabledTypes & TypeBit(CursorType::SelectionArrows)) != 0,
          "renamed selection setting enables selection arrows");
    Check((g_smoothingTypes & TypeBit(CursorType::SelectionArrows)) != 0 &&
              g_needsRefresh[static_cast<size_t>(Role::Up)],
          "re-enabling a smoothed replacement refreshes its shared source");
    Finish();
}

void HostLookup(bool reentrant) {
    HCURSOR original = Fixture(0xff123456);
    HCURSOR nested = Fixture(0xff234567);
    SetCursorHook(original);
    g_excludedApplications = {L"excluded-host.exe"};
    g_hasExclusions = true;
    simulateHostLookup = true;
    reenterHostLookup = reentrant;
    hostNestedSource = nested;
    const CursorMatch chromium{SelectionSlot(4), Target::Chromium};
    SetCursorForMatch(original, chromium);
    if (reentrant) {
        Check(hostNestedDisplayed == nested,
              "nested cursor passes through while host exclusion is unresolved");
        Check(hostNestedPrevious == original, "nested host lookup returns logical prior cursor");
    } else {
        for (unsigned i = 0; i < 1000; ++i) SetCursorForMatch(original, chromium);
        Check(!fullWindowScans, "missing owner never scans unrelated windows");
        HWND unrelated = AppWindow();
        Check(!FindCursorWindow(GetCurrentThreadId(), nullptr),
              "unrelated window on the same GUI thread is not the owner");
        DestroyWindow(unrelated);
        simulatedWindowAtPointer = AppWindow();
        observedHostRoot = nullptr;
        SetCursorForMatch(original, chromium);
        Check(simulatedWindowAtPointer && observedHostRoot == simulatedWindowAtPointer &&
                  !fullWindowScans,
              "new pointer window is checked immediately during throttle interval");
        DestroyWindow(simulatedWindowAtPointer);
        simulatedWindowAtPointer = nullptr;
        simulatedTime += 250;
        const unsigned before = fullWindowScans;
        SetCursorForMatch(original, chromium);
        Check(fullWindowScans == before, "unresolved owner never triggers a desktop scan");
    }
    simulateHostLookup = false;
    SetCursorHook(nullptr);
    Finish();
    DestroyCursor(original);
    DestroyCursor(nested);
}
}  // namespace

HWND HostLookupReentry() {
    if (reenterHostLookup) {
        reenterHostLookup = false;
        hostNestedPrevious = SetCursorForMatch(
            hostNestedSource, {SelectionSlot(4), Target::Chromium});
        hostNestedDisplayed = GetCursor();
    }
    return simulatedWindowAtPointer;
}

HCURSOR WINAPI ObservedSetCursor(HCURSOR cursor) {
    HCURSOR previous = SetCursor(cursor);
    if (observing && !insideObserver) {
        insideObserver = true;
        Check(GetCursorHook() == expectedInObserver, "logical read inside native notification");
        if (nestedInput) {
            nestedPrevious = SetCursorHook(nestedInput);
        }
        insideObserver = false;
    }
    return previous;
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    Start();
    std::string_view test = argv[1];
    if (test == "unload-contract") UnloadContract();
    else if (test == "reentrant") Reentrant();
    else if (test == "shared") SharedQueues();
    else if (test == "cache") Alternating();
    else if (test == "slow") QuietUnload(false, false);
    else if (test == "reload") QuietUnload(false, true);
    else if (test == "inherited") QuietUnload(true, false);
    else if (test == "stopping") StoppingPassthrough();
    else if (test == "limit") InstanceLimit();
    else if (test == "reuse") ReuseInstances();
    else if (test == "refresh") SourceRefresh();
    else if (test == "lookups") LookupAndCompositeCache();
    else if (test == "command-line") ChromiumCommandLines();
    else if (test == "sources") SourceFilters();
    else if (test == "recognition") Recognition();
    else if (test == "resource-budget") ResourceBudget();
    else if (test == "cache-boundaries") CacheBoundaries();
    else if (test == "pressure") TransparencyPressure();
    else if (test == "drag-sources") DragSources();
    else if (test == "indicator-frames") IndicatorFrames();
    else if (test == "extra-actions") ExtraActions();
    else if (test == "sheet-actions") SheetActions();
    else if (test == "pointer-roles") PointerRoles();
    else if (test == "first-exclusion") FirstExclusion();
    else if (test == "vcl-resources") VclResources();
    else if (test == "selection-setting") SelectionSetting();
    else if (test == "action-indicators") ActionIndicators();
    else if (test == "host-reentrant") HostLookup(true);
    else if (test == "host-throttle") HostLookup(false);
    else if (test == "animation-buffer") AnimationBuffer();
    else if (test == "system-selector-repair") SystemSelectorRepair();
    else if (test == "system-selector-aero-return") SystemSelectorAeroReturn();
    else if (test == "system-selector-worker-cleanup") SystemSelectorWorkerCleanup();
    else if (test == "pointer-transparency") PointerTransparency();
    else if (test == "pointer-transparency-color") PointerTransparencyColor();
    else if (test == "pointer-transparency-refresh") PointerTransparencyRefresh();
    else if (test == "pointer-transparency-delivery") PointerTransparencyDelivery();
    else if (test == "pointer-transparency-observer-load") PointerTransparencyObserverLoad(false);
    else if (test == "pointer-transparency-observer-opaque") PointerTransparencyObserverLoad(true);
    else if (test == "pointer-transparency-levels") PointerTransparencyLevels();
    else if (test == "pointer-transparency-reconfigure") PointerTransparencyReconfigure();
    else return 2;
    std::printf("%s: %s\n", argv[1], failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}
