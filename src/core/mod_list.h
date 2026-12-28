// Finds the mods to load: every folder mods\<Name>\ that holds <Name>.dll.
#pragma once
#include <string>
#include <vector>

namespace modloader {

struct ModEntry {
    std::wstring name;  // folder name, e.g. HungerMod
    std::wstring dll;   // full path to mods\<Name>\<Name>.dll
};

struct ModScan {
    std::vector<ModEntry> mods;          // sorted by name, case-insensitive
    std::vector<std::wstring> skipped;   // folders without a <Name>.dll
};

// Lists the mods under modsDir. A missing modsDir gives an empty result.
ModScan FindMods(const std::wstring& modsDir);

}  // namespace modloader
