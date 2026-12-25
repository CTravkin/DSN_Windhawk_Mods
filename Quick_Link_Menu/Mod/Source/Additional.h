namespace Additional {
std::wstring Trim(std::wstring_view value) {
    constexpr auto spaces = L" \t\r\n\v\f\u00A0\u1680\u2000\u2001\u2002\u2003\u2004\u2005\u2006\u2007\u2008\u2009\u200A\u2028\u2029\u202F\u205F\u3000";
    const auto start = value.find_first_not_of(spaces);
    if (start == value.npos) return {};
    return std::wstring(value.substr(start, value.find_last_not_of(spaces) - start + 1));
}

bool Equal(std::wstring_view a, std::wstring_view b) {
    return a.size() == b.size() && (a.empty() ||
           CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b.data(), static_cast<int>(b.size()), TRUE) == CSTR_EQUAL);
}

std::wstring Expand(std::wstring value) {
    value = Trim(value);
    if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"')
        value = value.substr(1, value.size() - 2);
    if (value.find(L'%') == value.npos || value.find(L"://") != value.npos) return value;
    const DWORD length = ExpandEnvironmentStringsW(value.c_str(), nullptr, 0);
    if (!length) return value;
    std::wstring buffer(length, 0);
    const auto used = ExpandEnvironmentStringsW(value.c_str(), buffer.data(), length);
    if (!used || used > length) return value;
    buffer.resize(used - 1);
    return buffer;
}

std::wstring_view Scheme(std::wstring_view path) {
    const auto end = path.find(L':');
    if (end == path.npos || end < 2) return {};
    const auto name = path.substr(0, end);
    if (!std::ranges::all_of(name, [](wchar_t c) {
            return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
                   (c >= L'0' && c <= L'9') || c == L'+' || c == L'-' || c == L'.';
        })) return {};
    return name;
}

std::wstring Host(std::wstring_view path) {
    const auto scheme = Scheme(path);
    if (!Equal(scheme, L"http") && !Equal(scheme, L"https")) return {};
    path.remove_prefix(scheme.size() + 1);
    if (!path.starts_with(L"//")) return {};
    path.remove_prefix(2);
    path = path.substr(0, path.find_first_of(L"/?#"));
    path.remove_prefix(path.rfind(L'@') + 1);
    if (Equal(path.substr(0, 4), L"www.")) path.remove_prefix(4);
    return std::wstring(path);
}

std::wstring Fallback(std::wstring_view path, std::wstring_view id) {
    if (auto name = Host(path); !name.empty()) return name;
    if (!id.empty()) return std::wstring(id);
    if (auto scheme = Scheme(path); !scheme.empty()) {
        if (Equal(scheme, L"ms-settings") && path.size() > scheme.size() + 1)
            return std::wstring(path.substr(scheme.size() + 1));
        return std::wstring(scheme);
    }
    while (path.size() > 3 && (path.back() == L'\\' || path.back() == L'/')) path.remove_suffix(1);
    const auto file = path.substr(path.find_last_of(L"\\/") + 1);
    if (file.empty()) return std::wstring(path);
    const auto dot = file.rfind(L'.');
    if (dot != file.npos && dot && (Equal(file.substr(dot), L".exe") || Equal(file.substr(dot), L".msc"))) return std::wstring(file.substr(0, dot));
    return std::wstring(file);
}

int RowIndex(std::wstring_view field) {
    constexpr std::wstring_view prefix = L"additional[";
    if (!field.starts_with(prefix)) return -1;
    field.remove_prefix(prefix.size());
    int index = 0;
    for (size_t i = 0; i < field.size(); ++i) {
        if (field[i] == L']' && i && field.substr(i).starts_with(L"].")) return index;
        const int digit = field[i] - L'0';
        if (digit < 0 || digit > 9 || index > (INT_MAX - digit) / 10) return -1;
        index = index * 10 + digit;
    }
    return -1;
}

struct Command {
    std::wstring id, name, path, arguments, directory, icon;
    std::mutex lock;
    std::wstring caption;
};

using List = std::vector<std::shared_ptr<Command>>;

const Command* Find(const List& commands, std::wstring_view id) {
    if (id.empty()) return nullptr;
    for (const auto& command : commands)
        if (Equal(command->id, id)) return command.get();
    return nullptr;
}

std::wstring FileTitle(PCWSTR file) {
    DWORD unused{};
    const auto size = GetFileVersionInfoSizeW(file, &unused);
    if (!size || size > 4 * 1024 * 1024) return {};
    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(file, 0, size, data.data())) return {};
    struct Translation { WORD language, page; };
    Translation* table{};
    UINT bytes{};
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&table), &bytes))
        return {};
    for (const auto field : {L"FileDescription", L"ProductName"}) {
        for (UINT i = 0; i < bytes / sizeof(Translation); ++i) {
            wchar_t key[128]{};
            swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\%s", table[i].language, table[i].page, field);
            PWSTR value{};
            UINT chars{};
            if (VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&value), &chars) && chars > 1)
                return std::wstring(value, chars - 1);
        }
    }
    return {};
}

std::wstring ApplicationName(PCWSTR target, ASSOCF flags) {
    wchar_t name[1024]{};
    DWORD length = ARRAYSIZE(name);
    if (AssocQueryStringW(flags, ASSOCSTR_FRIENDLYAPPNAME, target, nullptr, name, &length) == S_OK)
        return name;
    return {};
}
} // namespace Additional
