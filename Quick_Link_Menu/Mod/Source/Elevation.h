namespace Elevation {
bool Supported(const std::wstring& path) {
    if (path.empty() || !Additional::Scheme(path).empty() || path.starts_with(L"::")) return false;
    const auto ext = PathFindExtensionW(path.c_str());
    for (auto type : {L".exe", L".com", L".cmd", L".bat", L".msc", L".lnk", L".cpl"})
        if (Additional::Equal(ext, type)) return true;
    return !*ext && PathIsFileSpecW(path.c_str());
}

// A successful start or a declined consent prompt is final. Only retry
// when the shell reported that it couldn't start the elevated action.
template<class Elevated, class Normal>
DWORD Run(bool request, Elevated elevated, Normal normal) {
    if (request) {
        const DWORD error = elevated();
        if (error == ERROR_SUCCESS || error == ERROR_CANCELLED) return error;
    }
    return normal();
}
} // namespace Elevation
