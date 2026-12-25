namespace Icons {
using Additional::Equal;
using Additional::Trim;

wchar_t Automatic(const std::wstring& path, bool folder = false) {
    if (path.empty()) return 0xe8fd;
    const auto scheme = Additional::Scheme(path);
    if (Equal(scheme, L"ms-settings")) return 0xe713;
    if (Equal(scheme, L"http") || Equal(scheme, L"https")) return 0xe774;
    if (Equal(scheme, L"shell")) return 0xe8b7;
    if (!scheme.empty()) return 0xe71b;
    if (path.size() <= 3 && path.size() >= 2 && path[1] == L':' &&
        (path.size() == 2 || path[2] == L'\\' || path[2] == L'/')) return 0xeda2;
    if (folder || path.back() == L'\\' || path.back() == L'/') return 0xe8b7;
    const auto file = PathFindFileNameW(path.c_str());
    const auto ext = PathFindExtensionW(file);
    const auto matches = [](PCWSTR value, std::wstring_view list) {
        while (!list.empty()) {
            const auto end = list.find(L' ');
            if (Equal(value, list.substr(0, end))) return true;
            if (end == list.npos) break;
            list.remove_prefix(end + 1);
        }
        return false;
    };
    if (matches(file, L"cmd.exe pwsh.exe powershell.exe wt.exe conhost.exe wsl.exe cmd pwsh powershell wt wsl")) return 0xe756;
    if (matches(file, L"control.exe control") || Equal(ext,L".cpl")) return 0xe912;
    if (matches(file, L"setup.exe install.exe") || matches(ext,L".msi .msp .msix .appx .appxbundle .msixbundle")) return 0xe7b8;
    if (matches(ext,L".exe .com") || (!*ext && PathIsFileSpecW(path.c_str()))) return 0xecaa;
    if (matches(ext,L".cmd .bat .ps1 .vbs .vbe .js .wsf .py .sh")) return 0xe943;
    if (Equal(ext,L".lnk")) return 0xe8e5;
    if (Equal(ext,L".url")) return 0xeb41;
    if (Equal(ext,L".msc")) return 0xe90f;
    if (matches(ext,L".txt .rtf .pdf .doc .docx .ppt .pptx .xls .xlsx .odt .ods .odp .md .csv .htm .html")) return 0xf106;
    if (matches(ext,L".zip .7z .rar .cab .tar .gz .bz2 .xz .iso")) return 0xf012;
    if (matches(ext,L".png .jpg .jpeg .gif .bmp .tif .tiff .ico .webp .heic .svg .avif")) return 0xe91b;
    if (matches(ext,L".mp3 .wav .flac .aac .ogg .wma .m4a .opus")) return 0xe8d6;
    if (matches(ext,L".mp4 .mkv .avi .wmv .webm .mov .m4v .mpeg")) return 0xe8b2;
    return 0xe7c3;
}

enum class Kind { Automatic, None, Glyph, Explorer, File };
struct Source {
    Kind kind{};
    wchar_t glyph{};
    std::wstring path;
    int index{};
};

Source Parse(std::wstring value) {
    value = Trim(value);
    if (value.empty() || Equal(value, L"auto")) return {};
    if (Equal(value, L"none")) return {Kind::None};
    if (Equal(value, L"explorer")) return {Kind::Explorer};
    static constexpr struct { PCWSTR name; wchar_t code; } symbols[] = {
        {L"AppIconDefault", 0xecaa},
        {L"Apps", 0xed35},
        {L"OpenInNewWindow", 0xe8a7},
        {L"Package", 0xe7b8},
        {L"ProvisioningPackage", 0xe835},
        {L"Download", 0xe896},
        {L"CommandPrompt", 0xe756},
        {L"Code", 0xe943},
        {L"Go", 0xe8ad},
        {L"DeveloperTools", 0xec7a},
        {L"BulletedList", 0xe8fd},
        {L"ViewAll", 0xe8a9},
        {L"GlobalNavButton", 0xe700},
        {L"Folder", 0xe8b7},
        {L"FolderOpen", 0xe838},
        {L"FileExplorer", 0xec50},
        {L"HardDrive", 0xeda2},
        {L"ThisPC", 0xec4e},
        {L"TVMonitor", 0xe7f4},
        {L"OpenFile", 0xe8e5},
        {L"Globe", 0xe774},
        {L"Link", 0xe71b},
        {L"World", 0xe909},
        {L"Settings", 0xe713},
        {L"Processing", 0xe9f5},
        {L"Manage", 0xe912},
        {L"Repair", 0xe90f},
        {L"System", 0xe770},
        {L"Document", 0xe8a5},
        {L"Page", 0xe7c3},
        {L"PageList", 0xf106},
        {L"ZipFolder", 0xf012},
        {L"Library", 0xe8f1},
        {L"Photo", 0xe91b},
        {L"Picture", 0xe8b9},
        {L"Camera", 0xe722},
        {L"Audio", 0xe8d6},
        {L"MusicNote", 0xec4f},
        {L"MusicAlbum", 0xe93c},
        {L"Movies", 0xe8b2},
        {L"Slideshow", 0xe786},
        {L"Video", 0xe714},
        {L"Unknown", 0xe9ce},
        {L"AllApps", 0xe71d},
        {L"Work", 0xe821},
        {L"OpenLocal", 0xe8da},
        {L"PreviewLink", 0xe8a1},
        {L"FolderList", 0xf2ce},
        {L"PhotoCollection", 0xe7aa},
        {L"Headphone", 0xe7f6},
        {L"Play", 0xe768},
        {L"SwitchApps", 0xe8f9},
        {L"Admin", 0xe7ef},
        {L"Diagnostic", 0xe9d9},
        {L"PC1", 0xe977},
        {L"Website", 0xeb41},
        {L"FolderFill", 0xe8d5},
        {L"GridViewSmall", 0xf232},
    };
    for (auto [name, glyph] : symbols)
        if (Equal(name, value)) return {Kind::Glyph, glyph};
    if (value.size() == 4 && value.find_first_not_of(L"0123456789ABCDEFabcdef") == value.npos) {
        const auto code = wcstoul(value.c_str(), nullptr, 16);
        if (code >= 0xe000 && code <= 0xf8ff) return {Kind::Glyph, static_cast<wchar_t>(code)};
    }
    int index{};
    if (const auto comma = value.rfind(L','); comma != value.npos) {
        const auto suffix = Trim(value.substr(comma + 1));
        wchar_t* end{};
        const auto number = wcstoll(suffix.c_str(), &end, 10);
        if (!suffix.empty() && !*end && number >= INT_MIN && number <= INT_MAX) {
            index = static_cast<int>(number);
            value.resize(comma);
        }
    }
    value = Additional::Expand(value);
    if (value.empty() || !*PathFindExtensionW(value.c_str())) return {};
    return {Kind::File, 0, std::move(value), index};
}

// Do not resolve network resources during menu warm-up. In particular, never
// probe the target to determine if it is a directory on a disconnected share.
template<class IsMapped>
bool NetworkPath(std::wstring_view path, IsMapped mapped) {
    if (path.empty()) return false;
    const auto slash = [](wchar_t c) { return c == L'\\' || c == L'/'; };
    // File URIs may name remote shares, including escaped forms.
    if (Equal(Additional::Scheme(path), L"file")) return true;
    if (path.size() >= 2 && slash(path[0]) && slash(path[1])) {
        // Keep extended local drive paths. Other device and UNC paths use auto.
        if (path.size() < 6 || path[2] != L'?' || !slash(path[3]) || path[5] != L':') return true;
        path.remove_prefix(4);
    }
    return path.size() >= 2 && path[1] == L':' && mapped(path[0]);
}

bool NetworkPath(std::wstring_view path) {
    return NetworkPath(path, [](wchar_t drive) {
        const wchar_t root[] = {drive, L':', L'\\', 0};
        return PathIsNetworkPathW(root) || GetDriveTypeW(root) == DRIVE_REMOTE;
    });
}

bool CanLoadPixels(const Source& spec, bool networkTarget) {
    if (spec.kind == Kind::Explorer) return !networkTarget;
    return spec.kind == Kind::File && !NetworkPath(spec.path);
}

struct Pair {
    Source light;
    std::optional<Source> dark;
    explicit Pair(std::wstring const& value) {
        const auto bar = value.find(L'|');
        light = Parse(value.substr(0, bar));
        if (bar != value.npos) dark = Parse(value.substr(bar + 1));
    }
};
} // namespace Icons
