# bodycount-ghost-recon-wii
## Bodycount - Ghost Recon Wii Remake
Tom Clancy's Ghost Recon (2010, Wii) remade in the Bodycount (2011, EGO Engine) framework for full first-person co-op gameplay with destructible cover and lean mechanics.

## Github Treeview
[https://treegit.macosxjs.com/?url=igiteam/bodycount-ghost-recon-wii](https://treegit.macosxjs.com/?url=igiteam/bodycount-ghost-recon-wii)

## Github Tree Api Direct JSON
[https://api.github.com/repos/igiteam/bodycount-ghost-recon-wii/git/trees/main?recursive=1](https://api.github.com/repos/igiteam/bodycount-ghost-recon-wii/git/trees/main?recursive=1)

## Base of the gameplay
[![Tom Clancy's Ghost Recon Wii](https://img.youtube.com/vi/LL8VDyf7RaQ/maxresdefault.jpg)](https://ytembedxyz.netlify.app/?TEw4VkR5ZjdSYVE)

[![TIVLIZ ASYLUM - BLACK 2006](https://img.youtube.com/vi/aCKQpCPohzc/maxresdefault.jpg)](https://y2embed.macosxjs.com/?YUNLUXBDUG9oemM)

[![BODYCOUNT](https://img.youtube.com/vi/poj8tFe4W8I/maxresdefault.jpg)](https://ytembedxyz.netlify.app/?cG9qOHRGZTRXOEk)


## WS11WineCX20.0.4 (MacOSX Big Sur 32bit)
[WS11WineCX20.0.4.tar.7z](https://github.com/vitor251093/porting-kit-engines/releases/download/wineskin/WS11WineCX20.0.4.tar.7z)

[![wine windows games on macosx](https://raw.githubusercontent.com/igiteam/igi1-macbook-3d-workstation/refs/heads/main/wine-engine-config.png)](https://github.com/igiteam/wine_engines)

---


## Reference Links
[https://vimm.net/vault/79216](https://vimm.net/vault/79216)

[https://vimm.net/vault/64508](https://vimm.net/vault/64508)

[https://vimm.net/vault/26188](https://vimm.net/vault/26188)

[![Bodycount](https://raw.githubusercontent.com/igiteam/bodycount-ghost-recon-wii/refs/heads/main/bodycount-xbox360.png)](https://vimm.net/vault/79216)

[![Ghost Recon Wii](https://raw.githubusercontent.com/igiteam/bodycount-ghost-recon-wii/refs/heads/main/ghost-recon-wii.png)](https://vimm.net/vault/64508)

[![Black](https://raw.githubusercontent.com/igiteam/bodycount-ghost-recon-wii/refs/heads/main/black-xbox.png)](https://vimm.net/vault/26188)

---

[![BodycountRecomp](https://raw.githubusercontent.com/igiteam/bodycount-ghost-recon-wii/refs/heads/main/assets/icon.png)](https://raw.githubusercontent.com/igiteam/bodycount-ghost-recon-wii/refs/heads/main/assets/icon.png)

A static recompilation of [**Bodycount**](https://en.wikipedia.org/wiki/Bodycount_(video_game)) (Codemasters Guildford, 2011, Xbox 360) to native x86-64 for Windows and Linux, built on the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

> This project is not affiliated with Microsoft or Codemasters. It contains no game files: you need your own legally owned copy of the game.

## Status

**Finished.** Menus, videos and gameplay work.

## Mods

- **Xbox / PlayStation / Keyboard+Mouse hints**: the original key-press prompts have been replaced by an automatic detection mode.
- **Frame rate**: runs the game at 30-240 FPS (as cap) at its original speed. What the game counted in frames (particles, weapon bob, crosshair spread) follows time instead.
- **Draw distance**: draws objects and their detailed models up to 8 times further away.
- **Temporal upscaling and frame generation**: AMD FSR, Intel XeSS and NVIDIA DLSS on the native Vulkan renderer (Windows). Native AA and Upscale modes preserve the HUD. FSR and DLSS frame generation can be enabled in the launcher.
- **Ultrawide**: sides on 21:9 and 32:9 screens;
- **Field of view sliders**: press **F6** in game. The camera and your hands with the gun have their own: the gun keeps its original look at any field of view. Use Save to config in the F4 Settings overlay to keep the value.
- **Centered crosshair**: the crosshair, shots and gun sights are in the middle of the screen, not below it.
- **Hide pickup icons** (off by default): no icons of ammo and weapon caches in the world.
- **Mouse look**: the mouse turns the view directly, with adjustable sensitivity and inversion.
- **Mouse in menus**: in the main and pause menus, left-click selects, right-click goes back and the wheel moves the selection.
- **PC Settings**: **Options > PC Settings** in the main and pause menus edits display, graphics, controls, key bindings and game settings. **Apply** saves them to the files the launcher uses; `*` marks settings that need a restart; key bindings change at once.
- **Compare graphics**: **PC Settings > Graphics > Compare graphics** in the pause menu shows the game with two values of a setting on the two sides of a divider.
- **Exit Game**: an entry in the main menu that closes the game.

## Project completion

The project has reached its intended final state and is playable from start to finish.

As a personal hobby project, it is maintained on a best-effort basis, with fixes and improvements made as time permits.

Bug reports are welcome. Please follow the README instructions before reporting an issue and include relevant logs, reproduction steps, and system specifications. Individual technical support is not provided.

## Required game copy

Retail Xbox 360 disc of **Bodycount**, this exact release (addresses are hardcoded):

| | |
|---|---|
| Title ID | `434D0839` |
| Media ID | `41DAC51E` |

## Game data installation

1. Verify your own legal copy of game by [ABGX360](https://github.com/BakasuraRCE/abgx360) with provided hashes.
2. Extract the Xbox 360 ISO with [extract-xiso](https://github.com/XboxDev/extract-xiso/releases) `-x disk.iso`, then copy the contents into `assets/` (gitignored), so `default.xex` sits at `assets/default.xex` alongside the rest of the disc's files.

## Build and run

Requires CMake 3.25+, Ninja and Clang/LLVM (clang-cl works too). The SDK is built from the submodule, and `default.xex` is recompiled into `generated/` during the build.

```bash
git clone --recurse-submodules <repo-url>
cmake --preset win-amd64-relwithdebinfo        # or linux-amd64-relwithdebinfo
cmake --build out/build/win-amd64-relwithdebinfo
out/build/win-amd64-relwithdebinfo/bodycountrecomp_launcher.exe   # or bodycountrecomp.exe directly
```

Logs go to `out/build/<preset>/logs/`.

### Launcher

`bodycountrecomp_launcher` is built next to the game (SDK launcher, page from [`launcher/launcher.toml`](launcher/launcher.toml)): pick the main settings, press Play. It edits `settings/hardware.toml` and `settings/mapping.toml` in place, so starting `bodycountrecomp` directly uses the same settings. Bodycount's own page: frame-rate limit, draw distance, skip intro, field of view, mouse look, mouse in menus, GPU wait.

## Configuration

`settings/hardware.toml` (rendering, performance, frame rate, field of view, language, split-screen players) and `settings/mapping.toml` (input) load automatically; CLI flags and `REX_*` environment variables override them. See [`settings/README.md`](settings/README.md); every SDK graphics option is described in [`settings/faq.md`](settings/faq.md).

Renderers (`gpu_plugin`): **native** (`rexgpu-native`, checked-in default) draws the game's commands directly with Vulkan, without emulating the EDRAM: faster on the GPU, early (fractional scales with `native_resolution_scale`). **xenos** (`rexgpu-xenos`) is the Xbox 360 GPU emulation, the most compatible path, with the backends Direct3D 12 (Windows default), Vulkan (Windows, Linux) and an experimental Direct3D 11 (Windows, `graphics_backend = "d3d11"` only). Both plugins are staged next to the exe.

### Compare graphics

Pause a mission and open **Options > PC Settings > Graphics > Compare graphics**. Texture filtering, draw distance, temporal upscalers and upscaler modes can be compared; a value changed in the menu just before is the one shown against the current value. The two pictures are taken a few frames apart, without the HUD and the menu.

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Move the divider | Drag, Left / Right | D-pad left / right |
| Another setting | Up / Down | D-pad up / down |
| Another value | Q / E | LB / RB |
| Take the value before / after | R / Enter | X / A |
| Leave without a change | Esc, right-click | B |

**Apply** in PC Settings saves the value taken.

## Credits

[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) · [xenia](https://github.com/xenia-project/xenia) / [xenia-canary](https://github.com/xenia-canary/xenia-canary) · [extract-xiso](https://github.com/XboxDev/extract-xiso) · [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB) · [Chakra Petch](https://fonts.google.com/specimen/Chakra+Petch) (the launcher's font, SIL OFL 1.1)



## Dev Environment

**Official White Wii Remote With Nunchuk — Tested And Working — £14.99**
[https://www.ebay.co.uk/itm/800847189353](https://www.ebay.co.uk/itm/800847189353)

**Infrared Sensor Bar USB for Wii Emulator Remote Motion Detection Setup — £6.69**
[https://www.ebay.co.uk/itm/227423830875](https://www.ebay.co.uk/itm/227423830875)

**Apple MacBook Pro Retina 15in (2014) i7 2.8GHz 16GB 1TB SSD GT 750M — £120.30**
[https://www.ebay.co.uk/itm/800844561513](https://www.ebay.co.uk/itm/800844561513)

**WS11WineCX20.0.4 (Wine engine)**
[https://igiteam.github.io/wine_engines/](https://igiteam.github.io/wine_engines/)

**Official Genuine Sony PS3 PlayStation 3 DualShock 3 Wireless Controller Black — £19.99**
[https://www.ebay.co.uk/itm/840031043465](https://www.ebay.co.uk/itm/840031043465)

**Amazon Basics 4K HDMI Cable 3m — 18Gbps High Speed with Ethernet, 4K@60Hz, 2160p — £8.44**
[https://www.ebay.co.uk/itm/327352257557](https://www.ebay.co.uk/itm/327352257557)

**wiimote_nunchuk_macosx**
[https://github.com/igiteam/wiimote-nunchuk](https://github.com/igiteam/wiimote-nunchuk)

**xbox360_input_gui_py**
[https://github.com/igiteam/xbox360_input_gui_py](https://github.com/igiteam/xbox360_input_gui_py)

**logitec_mx_mouse_3_macos**
[https://github.com/igiteam/logitec_mx_mouse_3_macos](https://github.com/igiteam/logitec_mx_mouse_3_macos)

**igi1-macbook-3d-workstation**
[https://github.com/igiteam/igi1-macbook-3d-workstation](https://github.com/igiteam/igi1-macbook-3d-workstation)

---



## License

MIT, see [LICENSE](LICENSE). It covers this project's own code only, not the game or its assets.
