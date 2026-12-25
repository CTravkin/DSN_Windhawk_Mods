#include <windows.h>
#include <shlwapi.h>
#include <algorithm>
#include <cassert>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>
#include "../Mod/Source/Additional.h"

int main() {
    using namespace Additional;
    List commands{std::make_shared<Command>(), std::make_shared<Command>()};
    commands[0]->id = Trim(L"  Мои утилиты / C++  ");
    commands[1]->id = L"МОИ УТИЛИТЫ / c++";
    assert(Find(commands, L"мои утилиты / c++") == commands.front().get());
    std::swap(commands[0], commands[1]);
    assert(Find(commands, L"Мои утилиты / C++") == commands.front().get());
    assert(!Find(commands, L"unknown") && !Find(commands, L""));
    assert(Fallback(L"Z:\\gone\\snapin.msc", L"") == L"snapin");
    assert(RowIndex(L"additional[43].command.path") == 43);
    assert(RowIndex(L"additional[0].id") == 0);
    assert(RowIndex(L"additional[].id") < 0 && RowIndex(L"additional[-1].name") < 0);
    assert(RowIndex(L"additional[9999999999].id") < 0 && RowIndex(L"placement[0].item") < 0);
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
