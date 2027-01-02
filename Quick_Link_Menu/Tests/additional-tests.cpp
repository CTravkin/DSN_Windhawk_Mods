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
#include "../Mod/Source/Additional.h"

#include "../Mod/Source/Icons.h"

#include "../Mod/Source/Elevation.h"

int main() {
    const auto mapped = [](wchar_t letter) { return letter == L'Z' || letter == L'z'; };
    assert(Icons::NetworkPath(L"\\\\server\\share\\test.png", mapped));
    assert(Icons::NetworkPath(L"//server/share", mapped));
    assert(Icons::NetworkPath(L"\\\\?\\UNC\\server\\share", mapped));
    assert(Icons::NetworkPath(L"file://server/share/folder", mapped));
    assert(Icons::NetworkPath(L"Z:\\icons\\test.ico", mapped));
    assert(Icons::NetworkPath(L"\\\\?\\z:\\icons\\test.ico", mapped));
    assert(!Icons::NetworkPath(L"\\\\?\\C:\\icons\\test.ico", mapped));
    assert(!Icons::NetworkPath(L"C:\\icons\\test.ico", mapped));
    assert(!Icons::NetworkPath(L"https://example.org/", mapped));
    assert(!Icons::CanLoadPixels(Icons::Parse(L"explorer"), true));
    assert(Icons::CanLoadPixels(Icons::Parse(L"explorer"), false));
    const Icons::Pair mixedSources(L"shell32.dll,3 | \\\\server\\share\\icon.png");
    assert(Icons::CanLoadPixels(mixedSources.light, true));
    assert(!Icons::CanLoadPixels(*mixedSources.dark, false));
    assert(!Icons::CanLoadPixels(*mixedSources.dark, true));
    assert(Elevation::Supported(L"cmd.exe") && Elevation::Supported(L"test.MSC"));
    assert(!Elevation::Supported(L"ms-settings:display") && !Elevation::Supported(L"https://site/test.exe"));
    assert(!Elevation::Supported(L"C:\\Tools") && !Elevation::Supported(L"report.pdf"));
    for (DWORD outcome : {ERROR_SUCCESS, ERROR_CANCELLED, ERROR_ACCESS_DENIED, ERROR_NO_ASSOCIATION}) {
        for (bool request : {false, true}) {
            int admin{}, normal{};
            const DWORD result = Elevation::Run(request, [&] { ++admin; return outcome; },
                [&] { ++normal; return ERROR_SUCCESS; });
            assert(admin == int(request));
            assert(normal == int(!request || (outcome != ERROR_SUCCESS && outcome != ERROR_CANCELLED)));
            assert(result == (request && outcome == ERROR_CANCELLED ? ERROR_CANCELLED : ERROR_SUCCESS));
        }
    }
    assert(Elevation::InputKey(true, [](bool plain) { return plain ? L'ě' : L'2'; }) == L'2');
    assert(Elevation::InputKey(true, [](bool plain) { return plain ? L'1' : wchar_t{}; }) == L'1');
    assert(Elevation::InputKey(false, [](bool plain) { return plain ? L'1' : wchar_t{}; }) == 0);
    for (DWORD error : {ERROR_DDE_FAIL, ERROR_GEN_FAILURE, ERROR_CANCELLED, ERROR_TIMEOUT}) {
        int retries{};
        const auto result = Elevation::Run(true, [&] { return error; }, [&] { ++retries; return ERROR_SUCCESS; });
        assert(!retries && result == error);
    }
    using namespace Icons;
    assert(Parse(L"  FoLder  ").glyph == 0xe8b7 && Parse(L"E8b7").glyph == 0xe8b7);
    assert(Parse(L"nOnE").kind == Kind::None && Parse(L"Unlisted").kind == Kind::Automatic);
    Pair pair(L" AuTo | Explorer ");
    assert(pair.light.kind == Kind::Automatic && pair.dark->kind == Kind::Explorer);
    auto file = Parse(L"C:\\My Icons\\a,b.dll, 3");
    assert(file.index == 3 && file.path == L"C:\\My Icons\\a,b.dll");
    assert(Parse(L"shell32.dll,-123").index == -123 && !Pair(L"none").dark);
    assert(Automatic(L"app.exe") == 0xecaa);
    assert(Automatic(L"setup.exe") == 0xe7b8);
    assert(Automatic(L"cmd.exe") == 0xe756);
    assert(Automatic(L"run.ps1") == 0xe943);
    assert(Automatic(L"") == 0xe8fd);
    assert(Automatic(L"C:\\folder\\") == 0xe8b7);
    assert(Automatic(L"C:\\") == 0xeda2);
    assert(Automatic(L"a.lnk") == 0xe8e5);
    assert(Automatic(L"https://example.com") == 0xe774);
    assert(Automatic(L"a.url") == 0xeb41);
    assert(Automatic(L"mailto:example") == 0xe71b);
    assert(Automatic(L"ms-settings:") == 0xe713);
    assert(Automatic(L"admin.msc") == 0xe90f);
    assert(Automatic(L"control.exe") == 0xe912);
    assert(Automatic(L"a.pdf") == 0xf106);
    assert(Automatic(L"a.zip") == 0xf012);
    assert(Automatic(L"a.png") == 0xe91b);
    assert(Automatic(L"a.mp3") == 0xe8d6);
    assert(Automatic(L"a.mp4") == 0xe8b2);
    assert(Automatic(L"a.xyz") == 0xe7c3);
    using namespace Additional;
    List commands{std::make_shared<Command>(), std::make_shared<Command>()};
    commands[0]->id = Trim(L"  Мои утилиты / C++  ");
    commands[1]->id = L"МОИ УТИЛИТЫ / c++";
    assert(Find(commands, L"мои утилиты / c++") == commands.front().get());
    std::swap(commands[0], commands[1]);
    assert(Find(commands, L"Мои утилиты / C++") == commands.front().get());
    assert(!Find(commands, L"unknown") && !Find(commands, L""));
    assert(Fallback(L"Z:\\gone\\snapin.msc", L"") == L"snapin");
    assert(Fallback(L"ms-settings:qlm-unknown-page", L"tools") == L"tools");
    assert(Fallback(L"ms-settings:qlm-unknown-page", L"") == L"qlm-unknown-page");
    assert(Trim(L"  Программа C++ \t") == L"Программа C++");
    assert(Equal(L"Редактор", L"РЕДАКТОР"));
    assert(!Equal(L"editor", L"edit"));
    assert(Host(L"https://user:password@www.Example.org:8443/a?b#c") == L"Example.org:8443");
    assert(Host(L"HTTP://mail.example.com/") == L"mail.example.com");
    assert(Host(L"https://[::1]:123/path") == L"[::1]:123");
    assert(Expand(L"https://www.example.com/%20%25") == L"https://www.example.com/%20%25");
    assert(Expand(L" \"%SystemRoot%\\System32\\cmd.exe\" ").find(L'%') == std::wstring::npos);
    assert(Expand(L"\"D:\\my folder\"") == L"D:\\my folder");
    assert(Fallback(L"http://www.example.org/query", L"web") == L"example.org");
    assert(Fallback(L"Z:\\No Such\\app.exe", L"") == L"app");
    assert(Fallback(L"Z:\\No Such\\app.exe", L"tool") == L"tool");
    assert(Fallback(L"Z:\\No Such\\1&2.txt", L"") == L"1&2.txt");
    assert(Fallback(L"Z:\\", L"") == L"Z:\\");
    assert(Fallback(L"", L"Menu") == L"Menu");
    assert(Fallback(L"testproto:secret", L"") == L"testproto");
}
