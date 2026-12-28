// winmm.dll proxy: every winmm export is forwarded to winmm_orig.dll (a copy of
// the system DLL, see src/proxy/winmm.def). In the game it loads each mod from
// mods\<Name>\<Name>.dll, in name order, and writes LarrysModLoader.log.
#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <string>

#include "core/mod_list.h"
#include "proxy/winmm_exports.h"

// Lets installers and mods tell this loader apart from other winmm.dll files.
extern "C" __declspec(dllexport) const char* LarrysModLoaderVersion() { return "1.0.0"; }

namespace {

std::wstring g_dir;  // game folder (where this winmm.dll lives)
FILE* g_log = nullptr;

bool IsGameProcess() {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n) return false;
    const wchar_t* name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    return _wcsicmp(name, L"HorizonForbiddenWest.exe") == 0;
}

void Log(const wchar_t* fmt, ...) {
    if (!g_log) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fwprintf(g_log, L"[%02d:%02d:%02d.%03d] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a;
    va_start(a, fmt);
    vfwprintf(g_log, fmt, a);
    va_end(a);
    fputwc(L'\n', g_log);
    fflush(g_log);
}

DWORD WINAPI LoaderThread(LPVOID) {
    _wfopen_s(&g_log, (g_dir + L"\\LarrysModLoader.log").c_str(), L"w, ccs=UTF-8");
    Log(L"LarrysModLoader %hs", LarrysModLoaderVersion());
    std::wstring mods = g_dir + L"\\mods";
    modloader::ModScan scan = modloader::FindMods(mods);
    if (scan.mods.empty()) Log(L"No mods found in %s (expected mods\\<Name>\\<Name>.dll)", mods.c_str());
    for (const auto& s : scan.skipped) Log(L"Skipped mods\\%s: no %s.dll inside", s.c_str(), s.c_str());
    int loaded = 0;
    for (const auto& m : scan.mods) {
        // Altered search path: a mod's own dependencies are found in its folder.
        HMODULE h = LoadLibraryExW(m.dll.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (h) {
            ++loaded;
            Log(L"Loaded %s", m.name.c_str());
        } else {
            Log(L"Failed to load %s (error %lu)", m.name.c_str(), GetLastError());
        }
    }
    Log(L"%d of %zu mod(s) loaded", loaded, scan.mods.size());
    if (g_log) {
        fclose(g_log);
        g_log = nullptr;
    }
    return 0;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        if (!IsGameProcess()) return TRUE;  // plain proxy anywhere else
        wchar_t path[MAX_PATH];
        DWORD n = GetModuleFileNameW(module, path, MAX_PATH);
        g_dir.assign(path, n);
        g_dir.resize(g_dir.find_last_of(L'\\'));
        // Never load libraries under the loader lock: use a thread.
        HANDLE t = CreateThread(nullptr, 0, LoaderThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
