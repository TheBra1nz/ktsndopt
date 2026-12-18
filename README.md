# ktsndopt

A Kirikiri Z volume dialog for Windows x86 and x64. This is a native C++ replacement for the TJS interface of ktsndopt.dll 1.6.0.16. Both builds use the same source and the same five channel banners. Neither build needs the original DLL.

## Build with krkrz_dev

[TheBra1nz/krkrz_dev](https://github.com/TheBra1nz/krkrz_dev) tracks this project at `src/plugins/ktsndopt`. From an existing engine checkout, run `git submodule update --init --recursive` after pulling a new revision. Use the engine's normal Windows prerequisites and the matching Visual Studio developer prompt.

| Engine preset | Developer prompt | Installed plugin |
| --- | --- | --- |
| `x86-windows-win` | x86 | `plugin/ktsndopt.dll` |
| `x64-windows-win` | x64 | `plugin64/ktsndopt.dll` |

For example, from the engine root in an x64 prompt, run

```bat
cmake --preset x64-windows-win
cmake --build --preset x64-windows-win --config Release
cmake --install build/x64-windows-win --config Release --prefix bin/x64-windows-win/Release
```

For x86, use the x86 prompt and replace `x64-windows-win` with `x86-windows-win` throughout. The engine uses its own pinned `src/plugins/tp_stub` and installs the matching DLL. To update the plugin later, commit the source changes here first, then commit the updated submodule reference in the engine repository.

## Build this repository alone

The standalone presets use Visual Studio 2022 with Desktop development with C++, the Windows SDK, Git and CMake 3.21 or newer. Configure downloads [tp_stub at the engine's SDK revision](https://github.com/wamsoft/tp_stub/tree/35ef31ad063023198346d8c57f2c411d8d597a9d). For an offline checkout, add `-DTPSTUB_DIR=C:/path/to/krkrz_dev/src/plugins/tp_stub` to each configure command.

```bat
cmake --preset x86-windows-win -DBUILD_TESTING=ON
cmake --build --preset x86-windows-win
ctest --test-dir build/x86-windows-win -C Release --output-on-failure
cmake --install build/x86-windows-win --config Release --prefix dist

cmake --preset x64-windows-win -DBUILD_TESTING=ON
cmake --build --preset x64-windows-win
ctest --test-dir build/x64-windows-win -C Release --output-on-failure
cmake --install build/x64-windows-win --config Release --prefix dist
```

The resulting `dist` directory can hold both architectures. CTest checks settings conversion, loads the matching DLL, checks both entry points and resources, and drives a separate instance of the Win32 dialog through its message loop.

## Use and test in Kirikiri Z

Call `Plugins.link("ktsndopt.dll");` so the engine can choose the correct plugin directory. Remove any stale same-named copy from locations searched first, such as the executable directory. An explicit path into `plugin` selects the 32-bit DLL.

Open [tests/dialog](tests/dialog/startup.tjs) as a separate project with a development engine. Accept the first dialog without changes. Change a slider and cancel the second dialog. The test checks both results, all 20 state bytes and unloading. The game script is responsible for applying and saving the settings.

## Script contract

The script interface is based on the supplied 32-bit binary. The input order is BGM, SFX, ambience, voice, background voice.

- `ktSndOptDlg_Init(...)` opens the modal dialog. Pass five consecutive groups of eight scalar arguments, 40 in total. OK returns 1. Cancel or close returns 0. Creation failure returns -1. Fewer than 40 arguments give TJS_E_BADPARAMCOUNT. Extra arguments are ignored.
- `ktSndOptDlg_GetState()` returns a 20-byte TJS octet. Read it before Final. Each channel contributes four bytes, in order, for enabled, volume percentage, ducking enabled, and volume percentage during voice. Cancel or close leaves all 20 bytes zero. Apply changes only when Init returns 1.
- `ktSndOptDlg_Final()` clears the stored result. Calling Final more than once is safe.

After OK, the fourth byte of each channel preserves the selected ducking percentage even when ducking is off. Earlier versions returned 100 in that case. Save the percentage for the next time the dialog opens and apply it during playback only when the third byte is set. Reset ducking restores the value supplied in position 8.

| Position within each eight-argument group | Value |
| --- | --- |
| 1 | Channel available in the dialog |
| 2 | Channel enabled |
| 3 | Current volume, 0–100 |
| 4 | Volume reset value, 0–100 |
| 5 | Show ducking controls |
| 6 | Ducking enabled |
| 7 | Volume during voice, 0–100 |
| 8 | Ducking reset value, 0–100 |

Flags use TJS boolean conversion. Both sliders have 21 positions. For example, 87 becomes 85. Values outside 0–100 are clamped. Voice opens first if available. Otherwise the first available channel opens. Each output slot stays in its original position even when that channel is hidden.

## Scope and credits

The original Borland source was unavailable. The native dialog uses standard Win32 controls, so layout and keyboard handling may differ. This implementation exports `V2Link` and `V2Unlink` and provides the three TJS globals above. It does not expose Borland form objects.

The five original bitmaps in [src/art](src/art) retain their [original credit](licenses/ktsndopt-banners.txt). The [Kirikiri Z notice](licenses/Kirikiri-Z.txt) accompanies the linked SDK.
