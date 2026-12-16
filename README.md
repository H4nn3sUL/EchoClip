# EchoClip

Android 12+ local microphone replay scaffold. PCM is kept in a fixed 60 second Rust ring (16 kHz, signed 16-bit mono); export selects the requested tail and encodes a mono, 64 kbps MP3 using LAME. Kotlin writes the result through MediaStore to `Music/EchoClip/Clip_YYYY-MM-DD_HH-MM-SS.mp3`.

## Layout

```text
EchoClip/
├── app/build.gradle.kts
├── app/src/main/AndroidManifest.xml
├── app/src/main/java/com/echoclip/app/{MainActivity,AudioCaptureService,ClipTileService,ClipStore,NativeBridge}.kt
├── app/src/main/res/{drawable/ic_tile.xml,values/styles.xml}
├── app/src/main/jniLibs/{arm64-v8a,armeabi-v7a,x86_64}/libechoclip.so
├── build-debug.ps1
├── gradlew.bat
├── rust/Cargo.toml
└── rust/src/lib.rs
```

## Build and install

Requirements: Android SDK platform 35, NDK, JDK 17, Rust, and `cargo-ndk` (`cargo install cargo-ndk`). The checked-in `gradlew.bat` pins Gradle 8.11.1. Run from this directory in PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\build-debug.ps1
```

For a signed release, configure a signing config in `app/build.gradle.kts`, then run `gradle assembleRelease`.

## Platform notes

- Start microphone capture from the visible app after granting `RECORD_AUDIO`. Android restricts microphone foreground-service starts from the background; the Quick Settings tile therefore only requests a save while the service is already running.
- The notification has a persistent save action. Android 13+ may require notification permission for normal drawer visibility.
- Xiaomi HyperOS menu names vary by release and region. Allow Autostart and set the app battery policy to No restrictions if background capture is being stopped.
- Audio is not written until the user saves. The selected MP3 bytes briefly occupy memory during export.
- `ClipTileService` can only save if capture is active. Clip playback/share uses MediaStore URIs. Renaming is applied through MediaStore.

## Permissions and privacy

The app requests microphone permission for live capture and notification permission on Android 13+. It has no network permission and does not continuously write audio to flash.


The build script installs the required SDK packages and Rust Android targets, compiles Rust for Android, builds the debug APK, and copies it to `EchoClip-debug.apk`. Google requires accepting its Android SDK license once through `sdkmanager --licenses` before those SDK packages can install.

## Built artifact

The verified debug APK is `EchoClip-debug.apk` (26.1 MB, package `com.echoclip.app`, min SDK 31, target SDK 35). The native libraries are included for arm64-v8a, armeabi-v7a, and x86_64.
