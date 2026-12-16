# Aya Android port

This directory is the Android application target. The Android platform currently
has partial engine support, but the repository does not yet contain an Android
application entry point or a complete Android build.

## Current state

- The root CMake project recognizes `CMAKE_SYSTEM_NAME=Android`.
- Android filesystem and EGL/OpenGL context source files already exist in the
  engine.
- The mobile CMake target is currently empty.
- The desktop Player is a Qt Widgets application and depends on desktop-only
  components (including Qt WebEngine). It cannot be packaged as an Android APK
  by simply renaming the desktop executable.

## Porting sequence

1. Add an Android application shell with an Activity, manifest, lifecycle
   handling, and a native window supplied to the renderer.
2. Create a mobile Player entry point that initializes the existing Player
   engine without the desktop Qt window and launcher.
3. Split platform-neutral engine dependencies from desktop-only dependencies
   in the root CMake configuration. Android must not discover or link Qt
   WebEngine, Vulkan, Discord RPC, or desktop audio backends unless an Android
   implementation is explicitly selected.
4. Wire Android NDK system libraries, EGL/GLES, SDL input, and the Android
   FMOD package where supported.
5. Implement Android-safe persistence and Roblox sign-in. Session cookies
   must use Android Keystore-backed storage; never place credentials in source
   files or build configuration.
6. Add Android CI that builds arm64-v8a and produces a signed-by-user/debug APK.
7. Test install, sign-in, rendering, touch/gamepad input, audio, suspend/resume,
   and network gameplay on a physical device.

## Build status

No APK is produced by this scaffold. A build is only considered complete once
the Android Gradle/CMake pipeline succeeds and the resulting APK is tested on
a device. The first engineering milestone is the Android application shell and
native lifecycle integration; the existing desktop Player is not yet wired to
it.
