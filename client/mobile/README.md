# Aya Android port

The Android application scaffold and first native graphics bridge now exist.
This is still an early integration step, not a playable Player and not an APK.

## Implemented

- Android Gradle application scaffold targeting `arm64-v8a`.
- Java Activity with Android SurfaceView lifecycle callbacks.
- JNI bridge creates Aya's existing `Graphics::Device` using the Android
  `ANativeWindow` and the existing EGL/OpenGL ES backend.
- Surface resize, frame submission, and renderer teardown are forwarded to
  the native graphics device.
- Android CMake target `AyaMobile` links the native Player, network, graphics,
  3D, and core engine targets without the Qt desktop shell.
- CEF, desktop voice capture, and Discord integration are disabled for Android.
- Root CMake now applies those Android feature flags after platform detection and imports the repository's Android FMOD shared library for native linking.

## Still required for a playable app

1. Replace the renderer-clear test frame with Aya's actual Player/DataModel
   initialization, scene rendering, and shutdown lifecycle. The desktop
   `Aya::Application` is Qt-bound and cannot be used directly.
2. Connect Android `ACTION_VIEW` / document-picker URIs for `.rbxl` and
   `.rbxlx`, copy selected content into app-private storage, and pass it to
   `SerializerV2` after the DataModel is initialized.
3. Verify the Android FMOD binary is the correct ABI for arm64-v8a, finish the
   remaining third-party dependency configuration, then configure and compile
   with the Android NDK.
4. Add touch input, audio, secure account/session handling, and lifecycle
   recovery.
5. Build and test an arm64 APK on a physical device.

The existing desktop Player's `--placeFile` path uses `SerializerV2` to detect
binary RBXL and XML RBXLX files. It is not yet wired into the Android Activity.

## Build status

No APK has been built or tested. The native bridge currently proves only the
Android-window-to-Aya-graphics-device connection; it does not yet load or play
a Roblox place.
