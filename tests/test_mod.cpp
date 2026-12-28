// A mod used by the end-to-end test: on load it appends its own DLL name to
// order.txt in the process folder, so the test can see which mods ran and in
// which order. Built once and copied under several names.
#include <windows.h>

#include <string>

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    wchar_t self[MAX_PATH], exe[MAX_PATH];
    GetModuleFileNameW(module, self, MAX_PATH);
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring name = self;
    name = name.substr(name.find_last_of(L'\\') + 1);
    std::wstring dir = exe;
    dir.resize(dir.find_last_of(L'\\'));
    HANDLE h = CreateFileW((dir + L"\\order.txt").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        char utf8[MAX_PATH * 3];
        WideCharToMultiByte(CP_UTF8, 0, name.c_str(), -1, utf8, sizeof(utf8), nullptr, nullptr);
        std::string line = utf8;
        line += "\n";
        DWORD w;
        WriteFile(h, line.data(), (DWORD)line.size(), &w, nullptr);
        CloseHandle(h);
    }
    return TRUE;
}
