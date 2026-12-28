// Unit tests for mod discovery.
#include <windows.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "core/mod_list.h"

using namespace modloader;

static int g_failed = 0;
#define CHECK(c)                                                            \
    do {                                                                    \
        if (!(c)) {                                                         \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);        \
            ++g_failed;                                                     \
        }                                                                   \
    } while (0)

static std::wstring TempDir() {
    wchar_t buf[MAX_PATH];
    GetTempPathW(MAX_PATH, buf);
    std::wstring dir = std::wstring(buf) + L"modloader_tests_" + std::to_wstring(GetCurrentProcessId());
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

static void Touch(const std::wstring& path) { std::ofstream(path, std::ios::binary) << "x"; }

static void RemoveTree(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring n = fd.cFileName;
            if (n == L"." || n == L"..") continue;
            std::wstring p = dir + L"\\" + n;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) RemoveTree(p);
            else DeleteFileW(p.c_str());
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir.c_str());
}

int main() {
    std::wstring root = TempDir();
    std::wstring mods = root + L"\\mods";

    // No mods folder: nothing to load, no crash.
    ModScan none = FindMods(mods);
    CHECK(none.mods.empty() && none.skipped.empty());

    CreateDirectoryW(mods.c_str(), nullptr);
    for (auto n : {L"Zeta", L"alpha", L"Beta", L"Empty", L"Other"}) CreateDirectoryW((mods + L"\\" + n).c_str(), nullptr);
    Touch(mods + L"\\Zeta\\Zeta.dll");
    Touch(mods + L"\\alpha\\alpha.dll");
    Touch(mods + L"\\Beta\\Beta.dll");
    Touch(mods + L"\\Beta\\helper.dll");      // extra DLLs in a mod folder are not loaded
    Touch(mods + L"\\Other\\Something.dll");  // name does not match the folder
    Touch(mods + L"\\Loose.dll");             // DLLs directly in mods\ are ignored
    CreateDirectoryW((mods + L"\\Dir.dll").c_str(), nullptr);

    ModScan s = FindMods(mods);
    CHECK(s.mods.size() == 3);
    if (s.mods.size() == 3) {
        CHECK(s.mods[0].name == L"alpha" && s.mods[1].name == L"Beta" && s.mods[2].name == L"Zeta");
        CHECK(s.mods[1].dll == mods + L"\\Beta\\Beta.dll");
    }
    CHECK(s.skipped.size() == 3);  // Dir.dll, Empty, Other
    if (s.skipped.size() == 3) CHECK(s.skipped[0] == L"Dir.dll" && s.skipped[1] == L"Empty" && s.skipped[2] == L"Other");

    RemoveTree(root);
    std::printf(g_failed ? "%d check(s) failed\n" : "all mod_list tests passed\n", g_failed);
    return g_failed ? 1 : 0;
}
