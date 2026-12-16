# EchoClip

**Instant microphone replay for Android.** EchoClip keeps a rolling 60-second audio buffer in memory and lets you save the last 15, 30, or 60 seconds as a compact MP3.

> EchoClip is an early-stage, community-built project. Review the permissions and test on your own device before relying on it.

## Features

- 16 kHz, 16-bit, mono PCM capture in a fixed 60-second Rust ring buffer (~1.83 MiB of sample data).
- MP3 export at 64 kbps mono, saved to `Music/EchoClip/` through Android MediaStore.
- Capture from a microphone foreground service with an ongoing notification and save action.
- Quick Settings tile to save a clip while capture is running.
- Clip list with playback, sharing, and renaming.
- Kotlin, Jetpack Compose, Rust, JNI, and LAME encoder.
- No network permission; audio remains in memory until a clip is explicitly saved.

## Download

Install the APK from the **Releases** section. On first launch, grant microphone permission and start capture while EchoClip is open. Add the **Save EchoClip** tile to Quick Settings if you want to save clips from there.

## Requirements

- Android 12 (API 31) or newer.
- Android SDK 35, JDK 17, Rust, and `cargo-ndk` for development.
- Android NDK 27.2.12479018 (the build script installs it with `sdkmanager`).

## Build a debug APK

From the repository root in PowerShell:

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\build-debug.ps1
```

The script installs Android SDK 35/build tools and the needed Rust targets, compiles the native libraries for ARM64, ARMv7, and x86_64, then builds `app/build/outputs/apk/debug/app-debug.apk`.

To build manually after installing SDK packages and Rust targets:

```powershell
cd rust
cargo ndk -t arm64-v8a -t armeabi-v7a -t x86_64 -o ../app/src/main/jniLibs build --release
cd ..
.\gradlew.bat assembleDebug
```

## Install with ADB

```powershell
adb install -r app\build\outputs\apk\debug\app-debug.apk
adb shell monkey -p com.echoclip.app 1
```

## Android background behavior

Android requires microphone foreground-service capture to begin while the app is visible and microphone permission is granted. The Quick Settings tile saves only while the capture service is already running. Xiaomi HyperOS may also require enabling Autostart and setting battery use to **No restrictions** in system settings.

## Privacy

EchoClip has no network permission. It does not continuously write microphone audio to storage. A saved clip is written locally to `Music/EchoClip/` when you trigger a save.

## License

Source code is provided under the MIT License; see [`LICENSE`](LICENSE). The MP3 encoder and vendored LAME source retain their own upstream license terms; see [`rust/vendor/mp3lame-sys/LICENSE`](rust/vendor/mp3lame-sys/LICENSE).
