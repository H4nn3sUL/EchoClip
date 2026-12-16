$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$workspaceRoot = (Resolve-Path (Join-Path $projectRoot '..\..')).Path
$sdkRoot = Join-Path $workspaceRoot 'work\android-tools\sdk'
$env:JAVA_HOME = Split-Path (Split-Path (Get-Command javac -ErrorAction Stop).Source -Parent) -Parent
$env:ANDROID_SDK_ROOT = $sdkRoot
$env:ANDROID_HOME = $sdkRoot
$env:ANDROID_NDK_HOME = Join-Path $sdkRoot 'ndk\27.2.12479018'
$env:ANDROID_NDK_ROOT = $env:ANDROID_NDK_HOME
$env:PATH = "$env:JAVA_HOME\bin;$env:PATH"
foreach ($key in @('ECHOCLIP_RELEASE_STORE_FILE', 'ECHOCLIP_RELEASE_STORE_PASSWORD', 'ECHOCLIP_RELEASE_KEY_ALIAS', 'ECHOCLIP_RELEASE_KEY_PASSWORD')) {
    if ([string]::IsNullOrWhiteSpace([Environment]::GetEnvironmentVariable($key))) { throw "Set $key before building a signed release." }
}
$cargo = (Get-Command cargo -ErrorAction Stop).Source
Push-Location (Join-Path $projectRoot 'rust')
try { & $cargo ndk -t arm64-v8a -t armeabi-v7a -t x86_64 -o (Join-Path $projectRoot 'app\src\main\jniLibs') build --release; if ($LASTEXITCODE -ne 0) { throw 'Rust Android build failed.' } }
finally { Pop-Location }
Push-Location $projectRoot
try { & '.\gradlew.bat' assembleRelease; if ($LASTEXITCODE -ne 0) { throw 'Release APK build failed.' } }
finally { Pop-Location }
$destination = Join-Path $projectRoot 'EchoClip-v1.1.0.apk'
Copy-Item -LiteralPath (Join-Path $projectRoot 'app\build\outputs\apk\release\app-release.apk') -Destination $destination -Force
Write-Output "Built signed release APK: $destination"
