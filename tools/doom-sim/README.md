# Standalone Doom simulator
This is a desktop-only harness, not yet a radio firmware integration.

Initialize the pinned engine:
```sh
git submodule update --init --recursive
```

Install a C compiler, make, pkg-config and SDL2 development headers. From
the repository root:
```sh
make -C tools/doom-sim
./build/doom-sim -iwad /absolute/path/to/freedoom1.wad
```

Supply a compatible IWAD yourself (for example from the Freedoom project).
No commercial game data is included. Arrow keys move and turn, Ctrl fires,
Space uses, Shift runs, and Escape opens the menu. The harness uses the
same platform adapter intended for later UI integration.

This build has not yet been verified on a local compiler. The engine is
not linked into the radio firmware or the existing simulator.
