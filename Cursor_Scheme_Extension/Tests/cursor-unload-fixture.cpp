#include <windhawk_api.h>
#include "../Mod/cursor-scheme-extension.wh.cpp"

extern "C" __declspec(dllexport) void FixtureStart() {
    g_needsRefresh.fill(true);
    g_setCursorOriginal = SetCursor;
    g_getCursorOriginal = GetCursor;
    g_enabledTypes = UINT32_MAX;
    g_enabledTargets = UINT32_MAX;
    g_isOffice = true;
    g_smoothingTypes = TypeBit(CursorType::SelectionArrows);
}

static HMODULE ole;

extern "C" __declspec(dllexport) HCURSOR FixtureOriginal() {
    // A real named provider keeps the full hook path under test.
    if (!ole) ole = LoadLibraryExW(L"ole32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return ole ? static_cast<HCURSOR>(LoadImageW(ole, MAKEINTRESOURCEW(2),
                                                 IMAGE_CURSOR, 32, 32, 0)) : nullptr;
}

extern "C" __declspec(dllexport) HCURSOR FixtureSelect(HCURSOR original) {
    SetCursorHook(original);
    return GetCursor();
}

extern "C" __declspec(dllexport) void FixtureStop() {
    Wh_ModBeforeUninit();
    Wh_ModUninit();
    if (ole) FreeLibrary(std::exchange(ole, nullptr));
}
