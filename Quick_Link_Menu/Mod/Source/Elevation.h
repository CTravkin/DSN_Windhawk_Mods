namespace Elevation {
bool Supported(const std::wstring& path) {
    if (path.empty() || !Additional::Scheme(path).empty() || path.starts_with(L"::")) return false;
    const auto ext = PathFindExtensionW(path.c_str());
    for (auto type : {L".exe", L".com", L".cmd", L".bat", L".msc", L".lnk", L".cpl"})
        if (Additional::Equal(ext, type)) return true;
    return !*ext && PathIsFileSpecW(path.c_str());
}

bool CanRetry(DWORD error) {
    switch (error) {
    case ERROR_ACCESS_DENIED:
    case ERROR_PRIVILEGE_NOT_HELD:
    case ERROR_ELEVATION_REQUIRED:
    case ERROR_NO_ASSOCIATION:
    case ERROR_NOT_SUPPORTED:
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_BAD_EXE_FORMAT:
    case ERROR_INVALID_FUNCTION:
    case ERROR_SERVICE_DISABLED:
    case ERROR_ACCESS_DISABLED_BY_POLICY:
        return true;
    default:
        return false;
    }
}

template<class Translate>
wchar_t InputKey(bool shift, Translate translate) {
    const wchar_t actual = translate(false);
    return actual || !shift ? actual : translate(true);
}

// A successful start or a declined consent prompt is final. Only retry
// when the shell reported that it couldn't start the elevated action.
template<class Elevated, class Normal>
DWORD Run(bool request, Elevated elevated, Normal normal) {
    if (request) {
        const DWORD error = elevated();
        if (!CanRetry(error)) return error;
    }
    return normal();
}
} // namespace Elevation
