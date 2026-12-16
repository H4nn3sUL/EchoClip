# EchoClip

**Instant microphone replay for Android.** EchoClip keeps a rolling 60-second audio buffer in memory and lets you save the last 15, 30, or 60 seconds as a mono MP3.

## Features

- Fixed Rust ring buffer: 16 kHz, signed 16-bit mono PCM (about 1.83 MiB).
- MP3 export at 64 kbps to `Music/EchoClip/` through MediaStore.
- Microphone foreground service with an ongoing notification save action and Quick Settings tile.
- Live microphone level and rolling buffer fill indicators.
- Clip playback with seeking, a capture waveform, sharing, and renaming.
- First launch setup, battery guidance, centered dark UI, and custom launcher icon.
- Kotlin, Jetpack Compose, Rust, JNI, and LAME. No network permission; no continuous audio writes to storage.

## Download

Download the signed APK from the **Releases** section. On first launch, grant microphone access and start capture while EchoClip is open. Add the **Save EchoClip** tile to Quick Settings to save clips from there while capture is running.

## Build a debug APK

Requirements: Android SDK 35, NDK 27.2.12479018, JDK 17, Rust, and `cargo-ndk` (`cargo install cargo-ndk`). The Gradle wrapper pins 8.11.1.

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\build-debug.ps1
```

## Build a release APK

Create a private signing keystore and set its credentials in the environment. Never commit the keystore or passwords.

```powershell
$env:ECHOCLIP_RELEASE_STORE_FILE = 'C:\private\echoclip-release.jks'
$env:ECHOCLIP_RELEASE_STORE_PASSWORD = '<store-password>'
$env:ECHOCLIP_RELEASE_KEY_ALIAS = 'echoclip-release'
$env:ECHOCLIP_RELEASE_KEY_PASSWORD = '<key-password>'
.\build-release.ps1
```

The script outputs `EchoClip-v1.1.0.apk`. Keep the signing key safe; future in-place app updates must use the same key.

## Install with ADB

```powershell
adb install -r EchoClip-v1.1.0.apk
adb shell monkey -p com.echoclip.app 1
```

## Platform behavior

Start microphone capture from the visible app after granting `RECORD_AUDIO`. Android restricts microphone foreground-service starts from the background, so the Quick Settings tile saves only while capture is already running. On Xiaomi HyperOS, enable Autostart and set battery use to **No restrictions** if background recording is interrupted. Menu names vary by release.

## Privacy and permissions

EchoClip requests microphone permission for live capture and notification permission on Android 13+. It has no network permission. Audio stays in RAM until the user saves a clip; saved audio is local under `Music/EchoClip/`.

## License

The project license is in [`LICENSE`](LICENSE). The MP3 encoder and vendored LAME source retain their upstream license terms; see [`rust/vendor/mp3lame-sys/LICENSE`](rust/vendor/mp3lame-sys/LICENSE).