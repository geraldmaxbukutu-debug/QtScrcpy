# Free Fire MAX test build: Intel MacBook Pro

This branch is a development build for testing, not a signed release. The target test machine is an Intel Mac (including the 2012 13-inch MacBook Pro) running macOS Catalina 10.15 or newer, connected to an Android phone over USB.

## Build on the Intel Mac

Install Xcode Command Line Tools, CMake 3.19+, Git, and a Qt development kit (Qt 5 or Qt 6 with Widgets, Network, Multimedia, and the Qt 6 OpenGL components). Make sure the selected Qt kit supports macOS 10.15.

Clone the feature branch and its submodules:

```sh
git clone --branch feature/ff-permanent-aim-drag-keymapper --recurse-submodules https://github.com/geraldmaxbukutu-debug/QtScrcpy.git
cd QtScrcpy
```

Configure an Intel build (important: do not build arm64 for the 2012 MacBook):

```sh
cmake -S QtScrcpy -B build-intel \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build-intel --config Release --parallel 2
```

The project writes the app under `output/x64/Release/QtScrcpy.app`. If CMake cannot locate Qt, configure with the Qt kit's CMake prefix, for example `-DCMAKE_PREFIX_PATH=/path/to/Qt/<version>/clang_64`.

If the app starts but reports missing Qt frameworks, run the `macdeployqt` that belongs to the same Qt kit against the generated app bundle. Do not replace the app's bundled libraries with libraries from a different Qt version.

## Phone preparation

1. On Android, enable Developer options and USB debugging.
2. Connect the phone with a data-capable USB cable and accept the computer's RSA authorization prompt.
3. Confirm the device is listed by `adb devices` (use the ADB bundled with QtScrcpy if present, otherwise install Android platform-tools).
4. Install/update Free Fire MAX from its official app store. Do not change game files or use modified clients.
5. In macOS Privacy & Security, grant QtScrcpy the permissions it requests for input monitoring/accessibility and screen capture. Restart QtScrcpy after changing permissions.

## First launch and mapping

1. Start QtScrcpy, refresh devices, connect the phone over USB, and start the mirroring service.
2. Open the video window's keymap editor (keyboard icon).
3. Load a screenshot of the actual in-game HUD. The editor stretches the screenshot to its fixed 1000×462 canvas; align the markers to the visible HUD controls and verify every position in-game before competitive use.
4. Keep the default balanced aim ratios initially: X 2.200, Y 1.150. QtScrcpy's mapping format defines larger ratio values as lower sensitivity (the parser requires a ratio of at least 0.001). Precision uses X 3.500 / Y 2.000; Fast Drag uses X 1.400 / Y 1.000. These are starting points, not guaranteed headshot settings.
5. Save the map, press the configured mapping toggle key (`~` / backtick) to enable custom mapping, and verify that mouse-look is active before testing controls.

## Test checklist (training ground first)

- [ ] App launches on Intel macOS and reports no missing-library or permission errors.
- [ ] USB connection remains stable for 10 minutes; no unexplained disconnects.
- [ ] Mirrored image remains responsive at a conservative resolution/FPS setting; record FPS and visible input delay.
- [ ] Toggle custom mapping on/off with backtick; ordinary typing and mouse input work again when toggled off.
- [ ] WASD movement: all four directions start and stop cleanly; no stuck movement after releasing keys.
- [ ] Fire, ADS, jump, crouch, gloo wall, weapon slots, and other assigned taps hit the intended HUD targets.
- [ ] Mouse-look: test slow horizontal/vertical movement, short drag-headshot motions, full-range turns, and capture/release; confirm no pointer-edge lockup.
- [ ] Trackpad: test one-finger aim, physical click, two-finger secondary click, and scroll separately. Raw three-/four-finger gesture mapping is not implemented.
- [ ] Hold-T combo: verify emote, reload, delayed forward movement, and immediate stop on release, focus loss, and window close. If any action repeats or sticks, disable the combo and report the log.
- [ ] Restart QtScrcpy and reconnect; confirm the saved visual map is loaded.
- [ ] Repeat the same tests with the actual Free Fire MAX HUD and save a screenshot/video plus the generated `FreeFireVisual.json` for tuning.

## Performance starting point for the older Intel Mac

Start at 720p and 30 FPS, then increase to 60 FPS only if frame pacing remains stable. Use a modest bitrate (about 4 Mbps as a starting point) and close browsers/heavy apps. The MacBook's CPU/GPU and the phone's game performance are separate bottlenecks; mirroring cannot increase the phone's native game FPS.

## Known limitations / release gate

- This feature branch has not been compiled on the target Intel Mac or tested with the target phone. A successful build and all training-ground checks above are required before calling it installation-ready.
- Aim ratios are user-tunable mapping parameters; they do not guarantee better headshot accuracy. Calibrate one axis at a time.
- The visual editor currently stretches its HUD screenshot to the canvas rather than preserving its aspect ratio; verify coordinates carefully.
- The editor's starter HUD positions are generic. They are not a substitute for aligning controls to the user's actual Free Fire HUD.
- Trackpad input is standard pointer/click/wheel input; raw multi-touch gesture support is not part of this build.
