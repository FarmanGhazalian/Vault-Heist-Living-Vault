# Vault Heist — Blacksite

Open Blacksite.slnx with Visual Studio 2026 and the Desktop development with C++ workload (v145 and Windows SDK). Select Release and x64. Build Solution, then Ctrl+F5. The game runs from VaultHeist/out/Blacksite/Release alongside staged assets, levels and bundled SFML 3.0.2 DLLs. Keep this directory writable. Use Blacksite.slnx for the new interface. Directory.Build.targets also redirects the original x64 project when MSBuild imports directory targets. The untouched snapshot under frontend_backup has its own original project.

The new frontend lives under VaultHeist/blacksite. The backend in VaultHeist/src/backend is shared. Saves, leaderboard, volume.cfg and settings live beside the executable. The new output starts fresh. To bring across progress, close the game and copy your existing savegame.dat, leaderboard.json and settings.json into the new output directory before first launch. Keep copies of both sets if you have already played.

## Controls

Enter a codename and press Enter. Choose Campaign, an act, then an unlocked room. Follow the mission instructions. Drag empty space to pan, use the wheel to zoom and Fit to recenter. Settings has volume minus and plus controls and a mute switch. New Game and Reset Progress affect the active save.

## CMake

Use a C++20 compiler and CMake 3.20 or later. On Linux install SFML 3.0.2 and point CMAKE_PREFIX_PATH to its installation prefix. On Windows use MSVC x64 with the bundled SDK.

    cmake -S . -B build -DSCREEN_TESTS=ON
    cmake --build build --config Release --parallel 4

Blacksite-run contains the game. ScreenCheck-run contains a separate screen test executable that captures the UI at 1440x880 and 960x600. Multi-configuration builds add a Release subdirectory. Run Blacksite with --test or --benchmark for the existing reports. ScreenCheck needs a graphics display and audio device. A render check tests construction, assets and drawing. It does not solve every level interactively.

Linux portable archive targets x86-64 Debian 13 or compatible, with a graphical desktop, audio device and normal system graphics/audio libraries. Extract it, then run ./Blacksite-Linux/Blacksite. SFML and FLAC are bundled. Windows has a separate source build.

Artwork and original audio are local. Font licenses are under assets/fonts. The Windows SFML license is in vendor/SFML. The original frontend in this snapshot is native SFML.
