#include <windows.h>
#include <shlwapi.h>
#include <algorithm>
#include <cassert>
#include <memory>
#include <optional>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <span>
#include <array>
#include <cstdio>

#include "../Mod/Source/Additional.h"
#include "../Mod/Source/Layout.h"

// Reduced Windhawk and catalog fixture for the real settings readers.
struct CatalogItem { std::wstring_view uid; int parent, group; wchar_t glyph; };
CatalogItem catalog[] = {{L"explorer", -1, 0, 0}, {L"run", -1, 0, 0}};
int sectionEnabledKeys[] = {0};
struct IconEntry { IconEntry(std::wstring, wchar_t) {} };
struct Settings {
    Additional::List additional;
    std::shared_ptr<IconEntry> icons[2];
};

std::map<std::wstring, std::wstring> saved;
namespace WindhawkUtils {
struct StringSetting {
    std::wstring value;
    static StringSetting make(PCWSTR key, int i) {
        wchar_t name[128];
        swprintf_s(name, key, i);
        const auto it = saved.find(name);
        return {it == saved.end() ? L"" : it->second};
    }
    PCWSTR get() const { return value.c_str(); }
};
}
int Wh_GetIntSetting(PCWSTR key, int i = -1) {
    return i < 0 || !WindhawkUtils::StringSetting::make(key, i).value.empty();
}
void Wh_Log(PCWSTR, ...) {}

#include "../Mod/Source/CommandSettings.h"

int main() {
    Settings config{};
    saved = {
        {L"additional[64].id", L" editor "},
        {L"additional[64].command.path", L"notepad.exe"},
        {L"additional[64].command.directory", L"\"%SystemRoot%\""},
        {L"additional[129].command.path", L"calc.exe"},
        {L"additional[195].command.path", L"after-limit.exe"},
        {L"commandOverrides[0].icon", L"auto"},
        {L"commandOverrides[65].item", L"run"},
        {L"commandOverrides[65].name", L"Execute"},
        {L"placement[0].item", L"none"},
        {L"placement[65].custom", L"EDITOR"},
        {L"placement[65].position", L"last"},
        {L"placement[65].related.item", L"explorer"},
        {L"placement[66].item", L"run"},
        {L"placement[66].position", L"first"},
        {L"placement[66].related.item", L"explorer"},
        {L"placement[66].separator", L"1"}
    };
    config.additional = ReadAdditional();
    assert(config.additional.size() == 2);
    assert(config.additional[0]->id == L"editor" && config.additional[0]->icon.empty());
    assert(config.additional[0]->directory == Additional::Expand(L"%SystemRoot%"));
    assert(config.additional[1]->path == L"calc.exe");
    for (bool explicitNone : {false, true}) {
        if (explicitNone) saved[L"placement[65].item"] = L"none";
        const auto tree = ReadLayout(config);
        assert(tree.nodes[0].children == std::vector<int>({1, 2}));
        assert(tree.nodes[1].name == L"Execute" && tree.nodes[1].separator);
    }
    saved.clear();
    assert(ReadAdditional().empty());
}
