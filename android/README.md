# Android build

The Android app builds Freedroid and the SDL libraries from source with Gradle and CMake. SDL source trees are supplied through environment variables, so the project does not vendor or pin SDL releases.

## Requirements

- Android SDK platform 35
- Android NDK 28c or newer
- CMake 3.22 or newer
- JDK 17
- SDL3, SDL3_image, and SDL3_mixer source trees

Set the source locations before building:

```sh
export SDL3_SOURCE_DIR=/path/to/SDL
export SDL3_IMAGE_SOURCE_DIR=/path/to/SDL_image
export SDL3_MIXER_SOURCE_DIR=/path/to/SDL_mixer
```

The normal Android SDK variables must also be set:

```sh
export ANDROID_HOME=/path/to/android-sdk
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/latest"
export JAVA_HOME=/path/to/jdk-17
```

## Build

With the top-level Makefile configured, run:

```sh
make android
```

This uses the environment variables above and runs Gradle's `assembleDebug`.
Without configuring the desktop build, run directly from the repository root:

```sh
./android/gradlew -p android assembleDebug
```

The APK is written to:

```text
android/app/build/outputs/apk/debug/app-debug.apk
```

For a release APK, run `make android-release` (Gradle `assembleRelease`).
Release APKs are written under `android/app/build/outputs/apk/release/` and
require release signing before installation or distribution.

The build packages `graphics/`, `map/`, and `sound/` as application assets. Freedroid accesses those files through SDL's IO and filesystem APIs.

## Install and run

Start an emulator or connect a device, then run:

```sh
./android/gradlew -p android installDebug
adb shell am start -n net.sourceforge.freedroid/org.libsdl.app.SDLActivity
```

Native log messages use the `FreeDroid` tag:

```sh
adb logcat -s FreeDroid SDL AndroidRuntime
```

## Touch controls

The Android build uses immersive fullscreen mode and draws multitouch controls
over the game. Android may briefly explain how to reveal its hidden system bars
on the first launch.

All graphics themes use the pixel-retro overlay in `graphics/touch_controls.png`.
The stick and fire button are centered two-thirds down the safe screen area.
Regenerate the original artwork with `python3 graphics/generate_touch_controls.py`
(requires Pillow, not needed for normal builds).

- Use the large left stick to move and select menu entries.
- Use the red button to fire or confirm a menu selection.
- Hold the red button while stationary to enter takeover mode. Takeover mode
  also activates elevators and consoles with the default classic controls.
- Use the button in the top-right corner to open or leave menus.
