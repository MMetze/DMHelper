param (
    [switch]$SkipBuild
)

# =========================
# Bootstrap / Root
# =========================

$ErrorActionPreference = "Stop"
$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Definition
Set-Location $ScriptRoot

# =========================
# Configuration
# =========================

# ------------------------
# Qt configuration
# ------------------------

if ($env:QT_ROOT_DIR) {
    $QtDir = $env:QT_ROOT_DIR
    $QtRoot = Split-Path (Split-Path $QtDir -Parent) -Parent
    $QtVersion  = "6.10.3"
    $QtInstallerVersion = "4.7"
    $MsvcYear   = "2022"
    Write-Host "Using Qt from environment: $QtDir"
} else {
    $QtRoot = "C:\Qt"
    $QtVersion  = "6.10.3"
    $QtInstallerVersion = "4.10"
    $MsvcYear   = "2022"
    $QtDir = Join-Path $QtRoot "$QtVersion\msvc${MsvcYear}_64"
    Write-Host "Using default Qt path: $QtDir"
}

$SevenZip   = "C:\Program Files\7-Zip\7z.exe"
if (-not (Test-Path $SevenZip)) {
    $SevenZip   = "7z.exe"
}

$SrcDir     = Join-Path $ScriptRoot "src"
$BuildDir   = Join-Path $ScriptRoot "build-64_bit-release"
$BinDir     = Join-Path $ScriptRoot "bin64"

Write-Host ""
Write-Host "================================================================================"
Write-Host "Execution Directory: $ScriptRoot"
Write-Host "Source Directory: $SrcDir"
Write-Host "Build Directory: $BuildDir"
Write-Host "Binary Directory: $BinDir"
Write-Host "================================================================================"
Write-Host ""

# =========================
# Helper functions
# =========================

. (Join-Path $ScriptRoot "buildanddeploy_common.ps1")

# =========================
# Confirmation
# =========================

$choice = Read-Host "Completely rebuild and redeploy DMHelper? (y/n)"
if ($choice -ne "y") {
    Write-Host "Aborted."
    exit 0
}

# =========================
# Locate Visual Studio
# =========================

Write-Section "Locating Visual Studio"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
Assert-Exists $vswhere "vswhere"

$VsInstallDir = & $vswhere `
    -latest `
    -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath

if (-not $VsInstallDir) {
    throw "Visual Studio with C++ tools not found"
}

Write-Host "Found Visual Studio at $VsInstallDir"

# =========================
# Initialize MSVC environment
# =========================

Write-Section "Initializing MSVC environment"

$VsDevCmd = Join-Path $VsInstallDir "Common7\Tools\VsDevCmd.bat"
Assert-Exists $VsDevCmd "VsDevCmd.bat"

cmd /c "`"$VsDevCmd`" -arch=x64 -host_arch=x64 && set" |
    ForEach-Object {
        if ($_ -match "^(.*?)=(.*)$") {
            [Environment]::SetEnvironmentVariable($matches[1], $matches[2])
        }
    }

if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    throw "MSVC compiler not available"
}

# =========================
# Qt configuration
# =========================

$Qt6Dir       = Join-Path $QtDir "lib\cmake\Qt6"
$QtBinDir = Join-Path $QtDir "bin"
$WinDeployQt = Join-Path $QtBinDir "windeployqt.exe"
$QtIfwDir       = Join-Path $QtRoot "Tools\QtInstallerFramework\$QtInstallerVersion\bin"
$BinaryCreator  = Join-Path $QtIfwDir "binarycreator.exe"

Assert-Exists $QtDir "Qt MSVC directory"
Assert-Exists $Qt6Dir "Qt6 CMake config"
Assert-Exists $WinDeployQt "windeployqt"
Assert-Exists $BinaryCreator "binarycreator"
Assert-Exists $SevenZip "7-zip"

$env:CMAKE_PREFIX_PATH = $QtDir
$env:Qt6_DIR           = $Qt6Dir

# =========================
# Prepare output directories
# =========================

Assert-InstallerVersion $SrcDir "config_win64.xml"

Write-Section "Preparing output directories"

Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $BinDir

New-Item -ItemType Directory -Force -Path @(
    $BinDir
    "$BinDir\config"
    "$BinDir\packages\com.dmhelper.app\meta"
    "$BinDir\packages\com.dmhelper.app\data"
    "$BinDir\packages\com.dmhelper.app\data\bestiary"
    "$BinDir\packages\com.dmhelper.app\data\doc"
    "$BinDir\packages\com.dmhelper.app\data\pkgconfig"
    "$BinDir\packages\com.dmhelper.app\data\plugins"
    "$BinDir\packages\com.dmhelper.app\data\resources\tables"
) | Out-Null

Copy-Item -Recurse -Force "$SrcDir\installer\*" $BinDir

Rename-Item `
    "$BinDir\packages\com.dmhelper.app\meta\installscript64.qs" `
    "installscript.qs"

# =========================
# Build
# =========================

if (-not $SkipBuild) {
    Write-Section "Configuring and building DMHelper"

    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $BuildDir
    New-Item -ItemType Directory $BuildDir | Out-Null

    # No -G: CMake picks the newest installed Visual Studio, like vswhere above
    cmake -S $SrcDir -B $BuildDir -A x64
    Assert-LastExitCode "CMake configure"
    cmake --build $BuildDir --config Release
    Assert-LastExitCode "CMake build"
}
else {
    Write-Section "Skipping build (using existing binaries)"
}

# =========================
# Copy build artifacts
# =========================

Write-Section "Copying build artifacts"

Copy-Item `
    "$BuildDir\Release\DMHelper.exe" `
    "$BinDir\packages\com.dmhelper.app\data\"

# MediaMTX sidecar for Share on network (downloaded and hash-checked by cmake/MediaMTX.cmake)
Assert-Exists "$BuildDir\Release\mediamtx\mediamtx.exe" "MediaMTX"
Copy-Item -Recurse -Force `
    "$BuildDir\Release\mediamtx" `
    "$BinDir\packages\com.dmhelper.app\data\"
Copy-Item "$SrcDir\THIRD-PARTY-NOTICES.txt" "$BinDir\packages\com.dmhelper.app\data\"

Copy-Item `
    "$QtDir\bin\Qt6Xml.dll" `
    "$BinDir\packages\com.dmhelper.app\data\"

Copy-Item -Recurse -Force `
    "$SrcDir\bin-win64\*" `
    "$BinDir\packages\com.dmhelper.app\data\"
Restore-VlcPluginTimes "$BinDir\packages\com.dmhelper.app\data\plugins"

Copy-Item -Recurse -Force "$SrcDir\bestiary\*"  "$BinDir\packages\com.dmhelper.app\data\resources\"
Copy-Item -Recurse -Force "$SrcDir\doc\*"       "$BinDir\packages\com.dmhelper.app\data\doc\"
Copy-Item -Recurse -Force "$SrcDir\resources\*" "$BinDir\packages\com.dmhelper.app\data\resources\"

# =========================
# Qt deployment
# =========================

Write-Section "Running windeployqt"

& $WinDeployQt `
    --compiler-runtime `
    --no-opengl-sw `
    --no-svg `
    "$BinDir\packages\com.dmhelper.app\data\DMHelper.exe"
Assert-LastExitCode "windeployqt"

# Run by installscript.qs during installation
Assert-Exists "$BinDir\packages\com.dmhelper.app\data\vc_redist.x64.exe" "Visual C++ runtime installer"

# =========================
# Create installer
# =========================

Write-Section "Creating installer"

Push-Location $BinDir
& $BinaryCreator `
    -c config\config_win64.xml `
    -p packages `
    --resources config\resources.qrc `
    "DMHelper-64-bit-release-Installer"
Pop-Location
Assert-LastExitCode "binarycreator"

Move-Item `
    "$BinDir\DMHelper-64-bit-release-Installer.exe" `
    "$ScriptRoot\DMHelper-64-bit-release-Installer.exe" `
    -Force

# =========================
# Create ZIP
# =========================

Write-Section "Creating ZIP distribution"

# Without plugins.dat: extracting a ZIP can round the plugins' modification times,
# which invalidates it. The app creates a new one on its first start.
& $SevenZip `
    a -tzip "-xr!plugins.dat" archive.zip `
    "$BinDir\packages\com.dmhelper.app\data\*"
Assert-LastExitCode "7-Zip"

Move-Item archive.zip "DMHelper-64-bit-release.zip" -Force

Write-Host ""
Write-Host "Build completed successfully."
