# MacBook Pro 2012 Trackpad Setup for Free Fire MAX

This guide targets the 13-inch MacBook Pro (2012) running QtScrcpy and a Huawei Y9s connected over USB.

## What QtScrcpy can receive

The video window already forwards normal mouse movement, button presses/releases, and wheel events to the connected Android device. The built-in keymap engine can therefore use the MacBook trackpad as a pointer:
- One-finger movement moves the pointer/camera when the Free Fire mouse-look mapping is active.
- Physical trackpad click is the primary click (LeftButton).
- Secondary click / two-finger click is the secondary click (RightButton), suitable for ADS when mapped.
- Two-finger scrolling is forwarded as mouse-wheel input; bind wheel up/down in Free Fire or the keymap to weapon switching if the current keymap engine supports it.

## Recommended macOS trackpad settings

Open System Preferences > Trackpad:
- Point & Click: enable Tap to click if preferred; set Click to Light or Medium.
- Secondary click: enable Click or tap with two fingers.
- Tracking speed: start around 6/10; increase gradually if the pointer cannot cover the game view comfortably.
- Scroll direction is personal preference; choose the direction that makes weapon switching predictable.
- Disable Force Click and haptic feedback if accidental hard presses interrupt play.

Accessibility:
- System Preferences > Accessibility > Pointer Control (or Mouse & Trackpad on older macOS).
- Avoid enabling drag lock or three-finger drag while gaming unless intentionally using it; these can leave a drag active and interfere with aiming.
- Keep QtScrcpy allowed under Accessibility and Input Monitoring if macOS requests permission for pointer capture.

## Recommended Free Fire mapping

| Action | Trackpad / keyboard |
|---|---|
| Camera / aim | One-finger trackpad movement with KMT_MOUSE_MOVE active |
| Fire | Physical click / LeftButton |
| Scope / ADS | Two-finger secondary click / RightButton |
| Weapon switch | Two-finger scroll up/down, or dedicated keyboard key |
| Movement | WASD on keyboard; trackpad is not a replacement for the movement joystick |
| Gloo Wall | Dedicated keyboard key such as E |
| Emote → Reload → Move hold combo | Hold T; release T to stop forward movement |

## Important limitations

- A MacBook trackpad is not a high-polling-rate gaming mouse. Fine drag-headshot control will be less consistent than a wired mouse.
- QtScrcpy's current input path forwards standard Qt mouse events and wheel events. It does not yet expose raw multi-touch finger coordinates, pressure, or configurable three-/four-finger gesture recognition. macOS may reserve some gestures for Mission Control or desktop navigation.
- Do not claim that a gesture is supported unless the Qt event reaches the video window and the Android keymap receives it. Validate each mapping in a training area.
- For best competitive control, use the trackpad for pointer/aim and clicks, and keep WASD plus action keys on the keyboard. A small external mouse is still the best upgrade for precise drag headshots.

## Suggested calibration

1. Start with tracking speed around 6/10 and 720p mirrored output.
2. Enable the mouse-look mapping and test slow horizontal and vertical movement.
3. Tune in-game sensitivity before increasing macOS tracking speed further.
4. Test primary click, secondary click, and scroll separately.
5. If the pointer is captured, use the configured QtScrcpy unlock key to release it before switching apps.
