param(
    [string]$Sdk = "${env:ProgramFiles(x86)}\Android\android-sdk",
    [string]$Jdk = "$env:ProgramFiles\Android\Android Studio\jbr"
)
$ErrorActionPreference = 'Stop'
function Invoke-BuildTool {
    param([string]$Tool)
    & $Tool @args
    if ($LASTEXITCODE -ne 0) { throw "$Tool exited with $LASTEXITCODE" }
}
$env:JAVA_HOME = $Jdk
$tools = Join-Path $Sdk 'build-tools\36.0.0'
$android = Join-Path $Sdk 'platforms\android-35\android.jar'
$stage = Join-Path $PSScriptRoot '.build'
$output = $stage
New-Item -ItemType Directory -Force "$stage\classes" | Out-Null
Invoke-BuildTool "$Jdk\bin\javac.exe" --release 11 -classpath $android -d "$stage\classes" "$PSScriptRoot\Relay.java" "$PSScriptRoot\SettingsActivity.java"
Invoke-BuildTool "$Jdk\bin\jar.exe" cf "$stage\classes.jar" -C "$stage\classes" .
Invoke-BuildTool "$tools\d8.bat" --release --min-api 26 --lib $android --output $stage "$stage\classes.jar"
Invoke-BuildTool "$tools\aapt2.exe" link -o "$stage\unaligned.apk" --manifest "$PSScriptRoot\AndroidManifest.xml" -I $android
Push-Location $stage
try { Invoke-BuildTool "$Jdk\bin\jar.exe" uf unaligned.apk classes.dex }
finally { Pop-Location }
Invoke-BuildTool "$tools\zipalign.exe" -f 4 "$stage\unaligned.apk" "$stage\aligned.apk"
if (!(Test-Path "$stage\debug.jks")) {
    Invoke-BuildTool "$Jdk\bin\keytool.exe" -genkeypair -keystore "$stage\debug.jks" -storepass android -keypass android -alias relay -keyalg RSA -keysize 2048 -validity 10000 -dname 'CN=LAN Relay Debug'
}
Invoke-BuildTool "$tools\apksigner.bat" sign --ks "$stage\debug.jks" --ks-pass pass:android --key-pass pass:android --out "$output\Relay.apk" "$stage\aligned.apk"
Invoke-BuildTool "$tools\apksigner.bat" verify --verbose "$output\Relay.apk"
