// End-to-end test: a process named HorizonForbiddenWest.exe that loads the
// winmm.dll proxy from its own folder, like the game does, with a mods folder
// holding good, broken and misplaced mods.
#include <windows.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

static std::wstring Dir() {
    wchar_t p[MAX_PATH];
    GetModuleFileNameW(nullptr, p, MAX_PATH);
    std::wstring d = p;
    d.resize(d.find_last_of(L'\\'));
    return d;
}

static std::string ReadAll(const std::wstring& path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static void Put(const std::wstring& from, const std::wstring& to) { CopyFileW(from.c_str(), to.c_str(), FALSE); }

int main() {
    std::wstring dir = Dir();
    std::wstring mods = dir + L"\\mods";
    std::wstring testMod = dir + L"\\test_mod.dll";
    DeleteFileW((dir + L"\\order.txt").c_str());
    DeleteFileW((dir + L"\\LarrysModLoader.log").c_str());
    CreateDirectoryW(mods.c_str(), nullptr);
    for (auto n : {L"Bravo", L"alpha", L"Broken", L"Empty"}) CreateDirectoryW((mods + L"\\" + n).c_str(), nullptr);
    Put(testMod, mods + L"\\Bravo\\Bravo.dll");
    Put(testMod, mods + L"\\alpha\\alpha.dll");
    Put(testMod, mods + L"\\Bravo\\helper.dll");  // not loaded: name does not match the folder
    { std::ofstream(mods + L"\\Broken\\Broken.dll", std::ios::binary) << "not a dll"; }

    HMODULE proxy = LoadLibraryW((dir + L"\\winmm.dll").c_str());
    if (!proxy) { std::printf("FAIL: could not load winmm.dll (%lu)\n", GetLastError()); return 1; }
    auto tgt = reinterpret_cast<DWORD(WINAPI*)()>(GetProcAddress(proxy, "timeGetTime"));
    bool forwarded = tgt && tgt() > 0;
    bool marked = GetProcAddress(proxy, "LarrysModLoaderVersion") != nullptr;

    std::string log;
    for (int i = 0; i < 50 && log.find("mod(s) loaded") == std::string::npos; ++i) {
        Sleep(100);
        log = ReadAll(dir + L"\\LarrysModLoader.log");
    }
    std::string order = ReadAll(dir + L"\\order.txt");

    bool ran = order == "alpha.dll\nBravo.dll\n";
    bool summary = log.find("2 of 3 mod(s) loaded") != std::string::npos;
    bool broken = log.find("Failed to load Broken") != std::string::npos;
    bool empty = log.find("Skipped mods\\Empty") != std::string::npos;

    std::printf("%s winmm forwarding (timeGetTime)\n", forwarded ? "PASS" : "FAIL");
    std::printf("%s LarrysModLoaderVersion export\n", marked ? "PASS" : "FAIL");
    std::printf("%s mods loaded in name order, extra DLLs ignored (%s)\n", ran ? "PASS" : "FAIL", order.c_str());
    std::printf("%s broken mod reported, others still loaded\n", broken && summary ? "PASS" : "FAIL");
    std::printf("%s folder without its DLL reported\n", empty ? "PASS" : "FAIL");
    bool ok = forwarded && marked && ran && summary && broken && empty;
    if (!ok) std::printf("log:\n%s\n", log.c_str());
    std::fflush(stdout);
    ExitProcess(ok ? 0 : 1);
}
