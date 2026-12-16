# Aya Android port

This directory is reserved for the Android application target. Android platform
support is partial; there is not yet a native Android Player entry point.

## Android support already present

- The root CMake project recognizes `CMAKE_SYSTEM_NAME=Android`.
- `engine/app/src/Utility/Android/FileSystem.cpp` provides Android filesystem
  handling.
- `engine/gfx/src/API/GL/ContextGLAndroid.cpp` creates an EGL context from an
  `ANativeWindow`.
- Android EGL, GLESv2, native-window, and log libraries are now linked by the
  Graphics target.
- Root CMake now skips desktop Qt/WebEngine discovery and desktop-only final
  executable links for Android. Discord Rich Presence and desktop voice-chat
  capture are disabled on Android; Vulkan is not required by the Android
  renderer configuration.

## Work still required before an APK is possible

1. Add an Android Gradle application (manifest, Activity, SDK/NDK configuration)
   and a native lifecycle bridge that owns the Android window.
2. Add an Android Player entry point. The existing desktop Player cannot be
   reused as-is: `client/player/src/main.cpp` constructs a Qt
   `QApplication` and `OgreWindow`, then initializes `Aya::Application`
   through a Qt-owned render window.
3. Refactor the Player initialization and rendering lifecycle so it can accept
   the Android native window and pause/resume safely.
4. Finish the Android dependency set and FMOD ABI selection. The current root
   build still requires multiple third-party packages and has not yet been
   configured with an Android vcpkg triplet.
5. Implement mobile sign-in, secure session persistence using Android Keystore,
   touch controls, audio, and lifecycle recovery. Never embed Roblox cookies or
   master-server credentials in the app.
6. Add arm64-v8a CI, build the APK, and test it on a physical Android device.

## Local place-file loading

The desktop Player now accepts `--placeFile /path/to/place.rbxl` (or
`.rbxlx`) and loads the file through the engine's `SerializerV2`, which
detects the binary and XML formats used by Roblox place files. This is engine
loading support only: Android file-picker/intent delivery and the Android
Player window/lifecycle are not connected yet.

## Build status

No APK is produced yet. The current commits are Android build-system groundwork,
not a playable Android app. An APK will only be called complete after the
native Player entry point is connected to Aya's engine and the Android build
succeeds.
