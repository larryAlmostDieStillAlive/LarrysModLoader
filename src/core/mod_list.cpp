#include "core/mod_list.h"

#include <windows.h>

#include <algorithm>

namespace modloader {

ModScan FindMods(const std::wstring& modsDir) {
    ModScan scan;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((modsDir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return scan;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        std::wstring dll = modsDir + L"\\" + name + L"\\" + name + L".dll";
        DWORD attr = GetFileAttributesW(dll.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY))
            scan.mods.push_back({name, dll});
        else
            scan.skipped.push_back(name);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    auto byName = [](const auto& a, const auto& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; };
    std::sort(scan.mods.begin(), scan.mods.end(),
              [&](const ModEntry& a, const ModEntry& b) { return byName(a.name, b.name); });
    std::sort(scan.skipped.begin(), scan.skipped.end(), byName);
    return scan;
}

}  // namespace modloader
