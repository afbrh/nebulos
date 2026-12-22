# shipcore: Ocarina of Time + Majora's Mask (N64) on iOS through Ship of Harkinian and 2 Ship 2 Harkinian

A native port, not an emulator. Personal build for the user's own devices (the ROM turns into `oot.o2r` on the first start; nothing from the game is committed).

## What is where
| Thing | Location |
|---|---|
| Source (local, never pushed) | `../../shipwright-src` (branch `nebulos-local`, `libultraship` submodule) |
| iOS changes | `patches/shipwright-ios.patch`, `patches/libultraship-ios.patch` (on top of the Android patches in `core-shipwright/patches`) |
| Host layer | `libultraship/src/ship/port/mobile/MobileIos.mm`: game thread, SDL virtual pad, `nbsoh_*` C API (header `nb_ship.h`) |
| Library | `./build-ios.sh sim` -> `build/sim/libshipcore.a` (one relocatable object, only `nbsoh_*` visible). Device build: not done yet |
| Helper files in the app | `./prepare-data.sh` -> `ios/App/ShipData` (soh.o2r + extractor assets; ignored by git, bundled by xcodegen) |
| Kotlin | `shared/.../iosMain/.../IosShip.kt` (`ShipScreen`, N64 touch pad), routing in `MainViewController.kt` |
| Test app | `test/main.m`, `build-test.sh`, `run-test.sh <home> <rom>` (plain UIKit app, no Nebulos) |

## How it works
* Static libraries from CMake (`-DNEBULOS_IOS=ON -DCMAKE_SYSTEM_NAME=iOS`), SDL2 UIKit + the Metal backend of libultraship.
* The game's `main` is `nbsoh_game_main`; it runs on its own thread. UIKit window creation is sent to the main thread (`Ship::Mobile::RunOnMainThread` in `gfx_sdl2.cpp`).
* `nbsoh_attach_view` moves SDL's view into a Compose `UIKitView`; touch is not taken by it (`isInteractive = false`).
* Input = SDL virtual gamepad (same layout as Android): A b0, B b1, Start b6, L b9, Z axis 4, R axis 5, C buttons = right stick (axes 2/3).
* Closing the game pauses it (`nbsoh_set_paused`); it stays in memory and resumes on the next start (the process cannot restart it).
* Data folder `Documents/Nebulos/data/shipwright` (own folder, user rule). Saves in `Save/`.

## Gotchas found
* iOS 27 needs scene lifecycle (`UIApplicationSceneManifest`); the simulator process has no access to `~/Desktop` (a macOS prompt blocks `open()`): keep ROMs inside the app container.
* Do not `-force_load` libultraship (duplicate `os*` stubs with libsoh); only libsoh needs force_load (static registrations).
* SDL's `.m` files must be OBJC, not OBJCXX (`libultraship/cmake/dependencies/ios.cmake`).
* Audio uses SDL (CoreAudio player is macOS only).

## Not checked yet
Sound, speed on a real iPhone (software-free Metal, but unmeasured), device build/signing, physical controller through SDL's MFi driver, D-pad on screen, Majora's Mask (2 Ship) on the same recipe.


## Majora's Mask (added 2026-12-21)
* Source `../../twoship-src`; `build-ios-2ship.sh sim` -> `build/2ship-sim/lib2shipcore.a`, host API `nb2s_*` (`nb_2ship.h`), patches `twoship-ios.patch`, `libultraship-twoship-ios.patch`. Data: `ios/App/ShipData/mm` (2ship.o2r + extractor files + symbol lists), game data folder `Documents/Nebulos/data/twoship`.
* Two engines in one app only work because of two linker rules: (1) the library objects are built with `-fno-common` (a common symbol such as `gSchedContext` is merged by name across libraries, even after `ld -r -exported_symbols_list`, and the two games then overwrite each other); (2) 2 Ship's Objective-C class names are renamed with `-D` (list in `objc-rename-2ship.txt`) because the runtime keeps one class per name.
* Verified: first start makes mm.o2r from the ROM, title, file select. One game per process is verified; starting the second game after the first in the same run is not.

## 60 fps and the camera (2026-12-21)
* Both games start with `gSettings.InterpolationFPS` (OoT) / `gInterpolationFPS` (MM) = 60, match-refresh off, vsync on: frame interpolation presents 60 fps, game logic stays at 20 Hz. `PinConfig` in `MobileIos.mm` writes this on every start (the Android cores pin the same in `*Files.kt`).
* The right stick is the camera: OoT `gSettings.FreeLook.Enabled` + `Controls.RightStickAim`, MM `gEnhancements.Camera.FreeLook.Enable` + `FirstPerson.RightStickEnabled`.
* To free the right stick the C buttons are pad buttons (default mapping in `libultraship/src/libultraship/controller/.../ControllerDefaultMappings.cpp`, mobile only): C-left = X (SDL b2), C-down = Y (b3), C-up = Select (b4), C-right = right stick click (b8). Nova: X, Y, Select, R3. iOS touch: the C diamond sends those buttons; a finger dragged over the picture is the right stick.
* Old configs: `gNebulosPad` < 2 drops the saved controller bindings once so the new defaults appear.
