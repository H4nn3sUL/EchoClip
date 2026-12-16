$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$workspaceRoot = (Resolve-Path (Join-Path $projectRoot '..\..')).Path
$toolRoot = Join-Path $workspaceRoot 'work\android-tools'
$sdkRoot = Join-Path $toolRoot 'sdk'
$javac = (Get-Command javac -ErrorAction Stop).Source
$env:JAVA_HOME = Split-Path (Split-Path $javac -Parent) -Parent
$env:ANDROID_SDK_ROOT = $sdkRoot
$env:ANDROID_HOME = $sdkRoot
$env:ANDROID_NDK_HOME = Join-Path $sdkRoot 'ndk\27.2.12479018'
$env:ANDROID_NDK_ROOT = $env:ANDROID_NDK_HOME
$env:PATH = "$env:JAVA_HOME\bin;$env:PATH"
$sdkManager = Join-Path $sdkRoot 'cmdline-tools\latest\bin\sdkmanager.bat'
$gradle = Join-Path $toolRoot 'gradle-8.11.1\bin\gradle.bat'
$cargo = (Get-Command cargo -ErrorAction Stop).Source
$rustup = (Get-Command rustup -ErrorAction Stop).Source

& $sdkManager --sdk_root=$sdkRoot --install 'platform-tools' 'platforms;android-35' 'build-tools;35.0.0' 'ndk;27.2.12479018'
if ($LASTEXITCODE -ne 0) { throw 'Android SDK packages could not be installed. Accept the Android SDK license with sdkmanager --licenses, then run this script again.' }
& $rustup target add aarch64-linux-android armv7-linux-androideabi x86_64-linux-android
if ($LASTEXITCODE -ne 0) { throw 'Rust Android standard libraries could not be installed.' }

Push-Location (Join-Path $projectRoot 'rust')
try { & $cargo ndk -t arm64-v8a -t armeabi-v7a -t x86_64 -o (Join-Path $projectRoot 'app\src\main\jniLibs') build --release; if ($LASTEXITCODE -ne 0) { throw 'Rust Android build failed.' } }
finally { Pop-Location }

Push-Location $projectRoot
try { & '.\gradlew.bat' assembleDebug; if ($LASTEXITCODE -ne 0) { throw 'Android APK build failed.' } }
finally { Pop-Location }

$apk = Join-Path $projectRoot 'app\build\outputs\apk\debug\app-debug.apk'
$deliverable = Join-Path $projectRoot 'EchoClip-debug.apk'
Copy-Item -LiteralPath $apk -Destination $deliverable -Force
Write-Output "Built APK: $deliverable"
