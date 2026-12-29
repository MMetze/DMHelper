# Helper functions shared by the Windows build & deploy scripts.
# Dot-sourced by buildanddeploy_msvc64_cmake.ps1 and buildanddeploy_msvcarm64_cmake.ps1.
# Must stay compatible with Windows PowerShell 5.1 (the .bat wrapper uses it).

function Write-Section($msg) {
    Write-Host ""
    Write-Host "================================================================================"
    Write-Host $msg
    Write-Host "================================================================================"
}

function Assert-Exists($path, $name) {
    if (-not (Test-Path $path)) {
        throw "$name not found: $path"
    }
}

# $ErrorActionPreference = "Stop" does not cover native programs, so call this
# directly after each one.
function Assert-LastExitCode($name) {
    if ($LASTEXITCODE -ne 0) {
        throw "$name failed with exit code $LASTEXITCODE"
    }
}

# The installer's version numbers must match the application's (dmversion.h).
function Assert-InstallerVersion($srcDir, $configName) {
    $header = [IO.File]::ReadAllText((Join-Path $srcDir "dmversion.h"))
    $parts = foreach ($part in "MAJOR", "MINOR", "ENGINEERING") {
        if ($header -notmatch "DMHELPER_${part}_VERSION\s*=\s*(\d+)") {
            throw "DMHELPER_${part}_VERSION not found in dmversion.h"
        }
        $matches[1]
    }
    $appVersion = $parts -join "."

    $configFile = Join-Path $srcDir "installer\config\$configName"
    $packageFile = Join-Path $srcDir "installer\packages\com.dmhelper.app\meta\package.xml"
    $versions = @{
        $configFile  = ([xml][IO.File]::ReadAllText($configFile)).Installer.Version
        $packageFile = ([xml][IO.File]::ReadAllText($packageFile)).Package.Version
    }
    foreach ($file in $versions.Keys) {
        if ($versions[$file] -ne $appVersion) {
            throw "Version mismatch: dmversion.h is $appVersion, but $file says $($versions[$file])"
        }
    }
    Write-Host "Installer version matches the application: $appVersion"
}

# libVLC ignores a plugins.dat entry unless the plugin's modification time and
# size match the ones recorded when the cache was generated, and then loads that
# plugin's DLL on every start. A source checkout resets the modification times,
# so restore them from the cache itself.
# Cache entry: "<folder>\<plugin>.dll" NUL, 1 flag byte, int64 mtime (Unix seconds), int64 size.
function Restore-VlcPluginTimes($pluginDir) {
    $cacheFile = Join-Path $pluginDir "plugins.dat"
    Assert-Exists $cacheFile "VLC plugin cache"

    $root = (Resolve-Path $pluginDir).ProviderPath.TrimEnd("\") + "\"
    $bytes = [IO.File]::ReadAllBytes($cacheFile)
    $text = [Text.Encoding]::GetEncoding(28591).GetString($bytes)  # Latin-1: one char per byte
    $epoch = New-Object DateTime 1970, 1, 1, 0, 0, 0, ([DateTimeKind]::Utc)

    $plugins = @(Get-ChildItem $root -Recurse -File -Filter "*_plugin.dll")
    if ($plugins.Count -eq 0) {
        throw "No VLC plugins found in $root"
    }

    foreach ($plugin in $plugins) {
        $entry = $plugin.FullName.Substring($root.Length) + [char]0
        $index = $text.IndexOf($entry, [StringComparison]::Ordinal)
        if ($index -lt 0) {
            throw "$($plugin.Name) is not in plugins.dat; regenerate the cache with this VLC build's vlc-cache-gen"
        }
        $offset = $index + $entry.Length + 1
        $mtime = [BitConverter]::ToInt64($bytes, $offset)
        $size = [BitConverter]::ToInt64($bytes, $offset + 8)
        if ($size -ne $plugin.Length) {
            throw "$($plugin.Name) differs from its plugins.dat entry; regenerate the cache with this VLC build's vlc-cache-gen"
        }
        $plugin.LastWriteTimeUtc = $epoch.AddSeconds($mtime)
    }
    Write-Host "Restored the modification times of $($plugins.Count) VLC plugins from plugins.dat"
}
