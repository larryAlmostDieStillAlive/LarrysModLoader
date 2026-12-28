# LarrysModLoader

A small mod loader for Horizon Forbidden West (PC). It lets several mods run
together without each one needing its own proxy DLL.

The loader is the game's `winmm.dll`: it forwards every winmm call to Windows'
own copy (`winmm_orig.dll`) and, when the game starts, loads each mod from the
`mods` folder. It does nothing else: no hooks, no game changes.

## Installing

1. Extract the zip into the game folder, next to `HorizonForbiddenWest.exe`.
2. Run `install.bat`. It puts `winmm.dll` next to the game, copies Windows'
   winmm.dll as `winmm_orig.dll` and creates the `mods` folder.
3. Install your mods into `mods`.

Uninstall: run `uninstall.bat`. Your `mods` folder is kept.

## How mods are found

Each mod lives in its own folder, with a DLL of the same name inside:

```
HorizonForbiddenWest.exe
winmm.dll                 (the loader)
winmm_orig.dll
LarrysModLoader.log
mods\
  HungerMod\
    HungerMod.dll
    HungerMod.ini         (the mod's own files stay in its folder)
  Spawner\
    Spawner.dll
```

- Only `mods\<Name>\<Name>.dll` is loaded. Other DLLs in a mod's folder are
  left alone, so a mod can ship helper DLLs; they are found from its folder.
- Mods load one after another, sorted by folder name.
- A mod that fails to load is reported and the rest still load.
- `LarrysModLoader.log`, in the game folder, lists every mod loaded, skipped or
  failed.

## Writing a mod

A mod is a plain 64-bit DLL. The loader calls `LoadLibrary` on it from its own
thread, after the game has started, so its `DllMain` runs normally. Do the
real work on a thread you start there, never under the loader lock. A mod can
check that it runs inside the loader by looking for the `LarrysModLoaderVersion`
export in the game's `winmm.dll`.

Compatible with mods that use another proxy DLL, such as `winhttp.dll`.

## Building

Needs Visual Studio 2022 (C++ build tools).

```powershell
.\build.ps1      # configure + build Release x64 + tests
.\package.ps1    # zip into dist\LarrysModLoader-v<version>.zip
```

## License

Copyright 2026 larryAlmostDieStillAlive. Licensed under the
[Apache License, Version 2.0](LICENSE) (see `NOTICE`). Contributions are
accepted under the same license.
