#include <windhawk_api.h>
#include <gdiplus.h>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <map>
// Read only the illustrated scheme, including the palette donor for badges.
static HCURSOR WINAPI ComparisonCursor(HINSTANCE module, PCWSTR id);
#define LoadCursorW ComparisonCursor
#include "../Mod/cursor-scheme-extension.wh.cpp"
#undef LoadCursorW

namespace {
std::map<WORD, HCURSOR> scheme;
}

static HCURSOR WINAPI ComparisonCursor(HINSTANCE module, PCWSTR id) {
    if (module || !IS_INTRESOURCE(id) || LOWORD(id) == 32663) return LoadCursorW(module, id);
    const auto it = scheme.find(LOWORD(id));
    return it == scheme.end() ? nullptr : it->second;
}

namespace {
constexpr uint32_t background = 0x00ffffff;
std::filesystem::path output;
CLSID pngEncoder;
int count;
constexpr int large = 128, legacy = 48;

void Save(HCURSOR cursor, const wchar_t* name) {
    auto image = ReadCursor(cursor, false);
    if (!image) throw std::runtime_error("ReadCursor failed");
    const int width = image->width, height = image->height;
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
    void* pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc || !bitmap || !pixels) throw std::runtime_error("Cannot allocate bitmap");
    HGDIOBJ previous = SelectObject(dc, bitmap);
    std::fill_n(static_cast<uint32_t*>(pixels), size_t(width) * height, background);
    if (!DrawIconEx(dc, 0, 0, cursor, width, height, 0, nullptr, DI_NORMAL))
        throw std::runtime_error("DrawIconEx failed");
    GdiFlush();
    auto* data = static_cast<uint32_t*>(pixels);
    int left = width, top = height, right = -1, bottom = -1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            auto& pixel = data[y * width + x];
            if ((pixel & 0xffffff) != background) {
                left = std::min(left, x); top = std::min(top, y);
                right = std::max(right, x); bottom = std::max(bottom, y);
            }
            pixel |= 0xff000000;
        }
    }
    if (right < 0) throw std::runtime_error("Empty cursor");
    Gdiplus::Bitmap full(width, height, width * 4, PixelFormat32bppARGB,
                         reinterpret_cast<BYTE*>(pixels));
    std::unique_ptr<Gdiplus::Bitmap> cropped(full.Clone(left, top, right-left+1,
                                                       bottom-top+1, PixelFormat32bppARGB));
    const auto path = output / (std::wstring(name) + L".png");
    if (!cropped || cropped->Save(path.c_str(), &pngEncoder, nullptr) != Gdiplus::Ok)
        throw std::runtime_error("PNG save failed");
    std::wprintf(L"%ls: canvas %dx%d, ink %dx%d\n", name, width, height,
                 right-left+1, bottom-top+1);
    SelectObject(dc, previous); DeleteDC(dc); DeleteObject(bitmap);
    ++count;
}


struct Example {
    PCWSTR group;
    PCWSTR caption;
    PCWSTR module;
    WORD id;
    size_t expected;
};

// Each row identifies a real input. Use the mod to look up the slot and
// generate both results, so changes to the mapping or palette carry through.
constexpr Example examples[] = {
    // Cards are paired left to right, with everyday actions at the top.
    {L"Everyday", L"Arrow", L"excel.exe", 305, MappingSlot(Role::Arrow, CursorType::Arrow)},
    {L"Everyday", L"Hand", L"excel.exe", 268, SystemSlot(kLinkId)},
    {L"Everyday", L"Resize", L"excel.exe", 282, SystemSlot(kHorizontalResizeId)},
    {L"Everyday", L"Split panes", L"excel.exe", 276, SplitterSlot(kVerticalResizeId)},

    {L"Drag & drop", L"Move", L"ole32.dll", 2, OleSlot(2)},
    {L"Drag & drop", L"Copy", L"ole32.dll", 3, OleSlot(3)},
    {L"Drag & drop", L"Create link", L"ole32.dll", 4, OleSlot(4)},
    {L"Drag & drop", L"Unavailable", L"ole32.dll", 1, OleSlot(1)},

    {L"Autoscroll", L"Vertical", L"user32.dll", 32652, SystemSlot(32652)},
    {L"Autoscroll", L"Both axes", L"user32.dll", 32654, SystemSlot(32654)},
    {L"Autoscroll", L"Up", L"user32.dll", 32655, SystemSlot(32655)},
    {L"Autoscroll", L"Down-right", L"user32.dll", 32662, SystemSlot(32662)},

    {L"Editing", L"Cell selection", L"excel.exe", 257, SystemSlot(kCrossId)},
    {L"Editing", L"Italic text", L"wwlib.dll", 1080, MappingSlot(Role::SlantedText, CursorType::VerticalText)},
    {L"Editing", L"Hide margins", L"wwlib.dll", 1462, MappingSlot(Role::Pages, CursorType::Pages, 2)},
    {L"Editing", L"Show margins", L"wwlib.dll", 1461, MappingSlot(Role::Pages, CursorType::Pages, 6)},

    {L"Sheets", L"Move sheet", L"excel.exe", 272, MappingSlot(Role::Indicator, CursorType::Sheet)},
    {L"Sheets", L"Move group", L"excel.exe", 273, MappingSlot(Role::Indicator, CursorType::SheetGroup)},
    {L"Sheets", L"Copy sheet", L"excel.exe", 274, MappingSlot(Role::Indicator, CursorType::SheetCopy)},
    {L"Sheets", L"Copy group", L"excel.exe", 275, MappingSlot(Role::Indicator, CursorType::SheetGroupCopy)},

    {L"Objects", L"Rotate", L"wwlib.dll", 1424, MappingSlot(Role::Indicator, CursorType::Rotate)},
    {L"Objects", L"Rotate handle", L"oart.dll", 2032, MappingSlot(Role::RotateHover, CursorType::Rotate)},
    {L"Objects", L"Rotating", L"oart.dll", 2030, MappingSlot(Role::RotateActive, CursorType::Rotate)},
    {L"Objects", L"Anchor", L"wwlib.dll", 1330, MappingSlot(Role::Indicator, CursorType::Anchor)},

    {L"Pen & brush", L"Handwriting", L"excel.exe", 289, MappingSlot(Role::Pen, CursorType::Pen)},
    {L"Pen & brush", L"Object brush", L"wwlib.dll", 1225, MappingSlot(Role::Indicator, CursorType::Brush)},
    {L"Pen & brush", L"Text brush", L"wwlib.dll", 1200, MappingSlot(Role::TextBrush, CursorType::Brush)},
    {L"Pen & brush", L"Cell brush", L"excel.exe", 290, MappingSlot(Role::CellBrush, CursorType::Brush)},

    {L"Windows", L"Help", L"shell32.dll", 1002, MappingSlot(Role::HelpHand, CursorType::HandHelp)},
    {L"Windows", L"Blocked", L"explorerframe.dll", 103, MappingSlot(Role::BlockedHand, CursorType::HandBlocked)},
    {L"Windows", L"Context menu", L"mshtml.dll", 9817, MappingSlot(Role::Indicator, CursorType::Menu)},
    {L"Windows", L"Disc", L"user32.dll", 32663, MappingSlot(Role::Indicator, CursorType::Disc)},
};

HCURSOR Resource(HMODULE module, WORD id, int size) {
    auto cursor = static_cast<HCURSOR>(LoadImageW(module, MAKEINTRESOURCEW(id),
                                                 IMAGE_CURSOR, size, size, 0));
    if (!cursor) {
        std::fwprintf(stderr, L"Cannot load cursor %u: %lu\n", id, GetLastError());
        throw std::runtime_error("Missing cursor resource");
    }
    return cursor;
}

void LoadScheme(const std::filesystem::path& folder, bool aero, HMODULE user) {
    // The default Windows scheme leaves Crosshair and IBeam empty.
    for (const auto& [id, name] : std::initializer_list<std::pair<PCWSTR, PCWSTR>>{
             {IDC_ARROW, L"arrow.cur"}, {IDC_HAND, L"link.cur"}, {IDC_NO, L"unavail.cur"},
             {IDC_UPARROW, L"up.cur"}, {IDC_SIZEALL, L"move.cur"}, {IDC_SIZEWE, L"ew.cur"},
             {IDC_SIZENS, L"ns.cur"}, {IDC_APPSTARTING, L"working.ani"},
             {MAKEINTRESOURCEW(32631), L"pen.cur"}, {IDC_CROSS, L"cross.cur"},
             {IDC_IBEAM, L"beam.cur"}}) {
        if (aero && (id == IDC_CROSS || id == IDC_IBEAM)) {
            scheme[LOWORD(id)] = Resource(user, id == IDC_CROSS ? 103 : 101, legacy);
        } else {
            const auto file = folder / (std::wstring(aero ? L"aero_" : L"poise_") + name);
            auto cursor = static_cast<HCURSOR>(LoadImageW(nullptr, file.c_str(), IMAGE_CURSOR,
                                                          large, large, LR_LOADFROMFILE));
            if (!cursor) {
                std::fwprintf(stderr, L"Cannot load %ls\n", file.c_str());
                throw std::runtime_error("Missing scheme cursor");
            }
            scheme[LOWORD(id)] = cursor;
        }
    }
    g_needsRefresh.fill(true);
}

void Render(PCWSTR windows, PCWSTR poise, PCWSTR office) {
    std::map<std::wstring, HMODULE> modules;
    wchar_t system[MAX_PATH];
    if (!GetSystemDirectoryW(system, MAX_PATH)) throw std::runtime_error("Missing System32");
    std::vector<size_t> slots;
    for (const auto& row : examples) {
        const bool fromOffice = !wcscmp(row.module, L"excel.exe") ||
            !wcscmp(row.module, L"wwlib.dll") || !wcscmp(row.module, L"oart.dll");
        auto& module = modules[row.module];
        if (!module) {
            auto file = std::filesystem::path(fromOffice ? office : system) / row.module;
            module = LoadLibraryExW(file.c_str(), nullptr,
                                    LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
            if (!module) throw std::runtime_error("Cannot open resource module");
        }
        // ArrowCD is a shared system cursor, not a USER32 group resource.
        auto cursor = row.id == 32663 ? LoadCursorW(nullptr, MAKEINTRESOURCEW(row.id))
                                     : Resource(module, row.id, large);
        auto key = std::to_wstring(slots.size());
        const auto slot = ReadResourceSlot(cursor, fromOffice).slot;
        if (slot == kUnknownSlot || slot != row.expected) {
            std::fwprintf(stderr, L"%ls #%u: expected %zu (%ls), got %zu\n",
                          row.module, row.id, row.expected, row.caption, slot);
            throw std::runtime_error("Cursor does not match caption");
        }
        std::wprintf(L"Row\t%ls\t%ls\t%ls\t%ls\t%u\t%zu\n", key.c_str(), row.group,
                     row.caption, row.module, row.id, slot);
        Save(cursor, (L"original-" + key).c_str());
        if (row.id != 32663) DestroyCursor(cursor);
        slots.push_back(slot);
    }

    g_enabledTypes = ~uint32_t(0); // Illustrate optional replacements as well.
    g_smoothingTypes = TypeBit(CursorType::AutoscrollOrigin) |
        TypeBit(CursorType::AutoscrollArrows) | TypeBit(CursorType::SelectionArrows);
    for (bool aero : {true, false}) {
        // Show both indicator settings without changing the installed mod.
        g_indicators.shape = aero ? IndicatorShape::None : IndicatorShape::Circle;
        LoadScheme(aero ? windows : poise, aero, modules.at(L"user32.dll"));
        for (size_t i = 0; i < slots.size(); ++i) {
            const auto& mapping = kMappings.at(slots[i]);
            const auto index = size_t(mapping.role);
            if (g_needsRefresh[index] && !RefreshSource(mapping.role))
                throw std::runtime_error("Cannot read scheme role");
            auto result = MakeReplacement(*g_sources[index], mapping,
                                          (g_smoothingTypes & TypeBit(mapping.type)) != 0);
            if (!result) throw std::runtime_error("Cannot render replacement");
            Save(result, ((aero ? L"aero-" : L"poise-") + std::to_wstring(i)).c_str());
            DestroyCursor(result);
        }
        for (auto& [id, handle] : scheme) DestroyCursor(handle);
        scheme.clear();
    }
    for (auto& [name, module] : modules) FreeLibrary(module);
}
}

int wmain(int argc, wchar_t** argv) {
    try {
        if (argc != 5) return 2;
        output = argv[1];
        std::filesystem::create_directories(output);
        ULONG_PTR gdiplus;
        Gdiplus::GdiplusStartupInput startup;
        if (Gdiplus::GdiplusStartup(&gdiplus, &startup, nullptr) != Gdiplus::Ok) return 3;
        CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &pngEncoder);
        Render(argv[2], argv[3], argv[4]);
        Gdiplus::GdiplusShutdown(gdiplus);
        return count == 3 * std::size(examples) ? 0 : 4;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
