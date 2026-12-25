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
