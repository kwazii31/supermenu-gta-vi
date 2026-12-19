param(
    [string]$ModsDir,
    [switch]$Auto,
    [switch]$WhatIf,
    [switch]$InstallAll
)
$ErrorActionPreference = "Stop"
$ScriptRoot = $PSScriptRoot

Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "  SUPER MENU - GTA VI Installer" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

function Add-UniquePath {
    param([string]$Path)
    if ([string]::IsNullOrWhiteSpace($Path)) { return $null }
    try {
        $resolved = [System.IO.Path]::GetFullPath($Path)
        if (Test-Path -LiteralPath $resolved -PathType Container) {
            return $resolved.TrimEnd('\')
        }
    } catch {}
    return $null
}

function Find-Artifacts {
    $roots = @(
        $ScriptRoot,
        (Join-Path $ScriptRoot "obj-check\release"),
        (Join-Path $ScriptRoot "dist\bin"),
        (Join-Path $ScriptRoot "build\Release"),
        (Join-Path $ScriptRoot "bin"),
        (Join-Path $env:USERPROFILE "Downloads\New folder (2)\obj-check\release"),
        (Join-Path $env:USERPROFILE "Downloads\vicemenu\build\Release"),
        (Join-Path $env:USERPROFILE "Downloads\vicemenu\dist\bin")
    )

    $asi = $null
    $dll = $null
    foreach ($root in $roots) {
        if ([string]::IsNullOrWhiteSpace($root) -or !(Test-Path -LiteralPath $root)) { continue }
        if (!$asi) {
            $candidate = Get-ChildItem -LiteralPath $root -Filter "SuperMenu.asi" -File -Recurse -ErrorAction SilentlyContinue |
                Select-Object -First 1
            if ($candidate) { $asi = $candidate.FullName }
        }
        if (!$dll) {
            $candidate = Get-ChildItem -LiteralPath $root -Filter "ViceHook.dll" -File -Recurse -ErrorAction SilentlyContinue |
                Select-Object -First 1
            if ($candidate) { $dll = $candidate.FullName }
        }
    }
    return [PSCustomObject]@{ Asi = $asi; Dll = $dll }
}

function Find-VSWhere {
    $known = @(
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\Installer\vswhere.exe"
    )
    foreach ($path in $known) {
        if ($path -and (Test-Path -LiteralPath $path)) { return $path }
    }
    return $null
}

function Find-CMake {
    $command = Get-Command cmake.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }
    $known = @(
        "$env:ProgramFiles\CMake\bin\cmake.exe",
        "${env:ProgramFiles(x86)}\CMake\bin\cmake.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
    )
    foreach ($path in $known) {
        if (Test-Path -LiteralPath $path) { return $path }
    }
    return $null
}

function Build-FromCurrentSources {
    $buildBat = Join-Path $ScriptRoot "build_supermenu.bat"
    if (Test-Path -LiteralPath $buildBat) {
        Write-Host "  Running included build helper..." -ForegroundColor Yellow
        & cmd.exe /d /c "`"$buildBat`""
        if ($LASTEXITCODE -ne 0) { throw "The SuperMenu build helper failed." }
        return
    }

    $viceRoot = Join-Path $env:USERPROFILE "Downloads\vicemenu"
    if (!(Test-Path -LiteralPath (Join-Path $viceRoot "CMakeLists.txt"))) {
        throw "SuperMenu.asi and ViceHook.dll are missing, and no build source/build helper was found."
    }

    $cmake = Find-CMake
    if (!$cmake) { throw "CMake is required but was not found." }
    $buildDir = Join-Path $viceRoot "build"
    & $cmake "-S" $viceRoot "-B" $buildDir "-A" "x64"
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }
    & $cmake "--build" $buildDir "--config" "Release"
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed." }
}

function Ensure-BuildTools {
    $artifacts = Find-Artifacts
    if ($artifacts.Asi -and $artifacts.Dll) { return }

    $winget = Get-Command winget.exe -ErrorAction SilentlyContinue
    if (!$winget) {
        throw "Required CMake/Visual Studio build tools are missing and winget is unavailable."
    }

    $cmake = Find-CMake
    if (!$cmake) {
        Write-Host "  CMake is missing. Installing CMake..." -ForegroundColor Yellow
        & $winget.Source "install" "--id" "Kitware.CMake" "--exact" "--accept-package-agreements" "--accept-source-agreements"
    }

    $vswhere = Find-VSWhere
    if (!$vswhere) {
        Write-Host "  Visual Studio C++ tools are missing. Installing Build Tools..." -ForegroundColor Yellow
        & $winget.Source "install" "--id" "Microsoft.VisualStudio.2022.BuildTools" "--exact" "--accept-package-agreements" "--accept-source-agreements" "--override" "--wait --passive --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    }
}

function Find-ModFolders {
    $candidates = @(
        (Join-Path $env:LOCALAPPDATA "AmericasLauncher\sources\vodka\target\release\mods"),
        (Join-Path $env:LOCALAPPDATA "larp\mods"),
        (Join-Path $env:APPDATA "larp\mods"),
        (Join-Path $env:LOCALAPPDATA "CNF-Larp-Community\mods"),
        (Join-Path $env:LOCALAPPDATA "LarpCity\mods"),
        (Join-Path $env:LOCALAPPDATA "larp-city\mods"),
        (Join-Path $env:LOCALAPPDATA "Vodka\mods"),
        (Join-Path $env:LOCALAPPDATA "Vodka-Larp\mods"),
        (Join-Path $env:LOCALAPPDATA "Vodka-CNF\mods"),
        (Join-Path $env:LOCALAPPDATA "LARP-City\mods"),
        (Join-Path $env:LOCALAPPDATA "GTA6\mods"),
        (Join-Path $env:USERPROFILE "Documents\LarpCity\mods"),
        (Join-Path $env:USERPROFILE "Documents\Vodka\mods"),
        (Join-Path $env:USERPROFILE "Documents\GTA6\mods"),
        (Join-Path $env:USERPROFILE "Downloads\mods")
    )

    $found = [System.Collections.Generic.Dictionary[string,int]]::new([System.StringComparer]::OrdinalIgnoreCase)
    foreach ($candidate in $candidates) {
        $resolved = Add-UniquePath $candidate
        if (!$resolved) { continue }
        $score = 100
        if ($resolved -ieq (Join-Path $env:LOCALAPPDATA "AmericasLauncher\sources\vodka\target\release\mods")) {
            $score = 10000
        } elseif ($resolved -ieq (Join-Path $env:LOCALAPPDATA "larp\mods")) {
            $score = 1000
        } elseif ($resolved -match "(?i)(larp-city|larpcity|larp-larp|Vodka-Larp)") {
            $score = 900
        }
        $found[$resolved] = [Math]::Max($found[$resolved], $score)
    }

    $scanRoots = @(
        $env:LOCALAPPDATA,
        $env:APPDATA,
        (Join-Path $env:USERPROFILE "Documents"),
        (Join-Path $env:LOCALAPPDATA "AmericasLauncher\sources\vodka")
    )
    foreach ($scanRoot in $scanRoots) {
        if (!$scanRoot -or !(Test-Path -LiteralPath $scanRoot)) { continue }
        try {
            Get-ChildItem -LiteralPath $scanRoot -Directory -Recurse -Depth 8 -ErrorAction SilentlyContinue |
                Where-Object {
                    $_.Name -ieq "mods" -or
                    $_.Name -match "(?i)(larp|cnf|vodka|larpcity|gta)"
                } |
                ForEach-Object {
                    $full = $_.FullName
                    if ($full -match "(?i)(minecraft|modrinth|vortex|dawn|reskate|menu\\mods|plugins\\mods)") {
                        return
                    }
                    $dir = $_.FullName
                    if ($_.Name -ieq "mods") {
                        $dir = $_.FullName
                    } elseif (Test-Path -LiteralPath (Join-Path $_.FullName "mods")) {
                        $dir = Join-Path $_.FullName "mods"
                    } else {
                        return
                    }
                    $resolved = Add-UniquePath $dir
                    if (!$resolved) { return }
                    $hasInstalledComponents =
                        (Test-Path -LiteralPath (Join-Path $resolved "ViceHook.dll")) -and
                        (Test-Path -LiteralPath (Join-Path $resolved "SuperMenu.asi"))
                    $isAppDataLayout =
                        $resolved -match "(?i)(AppData\\Local|AppData\\Roaming)"
                    if (!$isAppDataLayout -and !$hasInstalledComponents) {
                        return
                    }
                    $score = 20
                    if ((Test-Path -LiteralPath (Join-Path $resolved "ViceHook.dll")) -and
                        (Test-Path -LiteralPath (Join-Path $resolved "SuperMenu.asi"))) {
                        $score = 100
                    }
                    if ($resolved -match "(?i)(larp|cnf|vodka|larpcity)") { $score += 30 }
                    $found[$resolved] = [Math]::Max($found[$resolved], $score)
                }
        } catch {}
    }

    $items = foreach ($entry in $found.GetEnumerator()) {
        [PSCustomObject]@{
            Path = $entry.Key
            Score = $entry.Value
        }
    }
    return @($items | Sort-Object @{Expression="Score";Descending=$true}, @{Expression="Path";Ascending=$true})
}

Ensure-BuildTools
$artifacts = Find-Artifacts
if (!$artifacts.Asi -or !$artifacts.Dll) {
    try {
        Build-FromCurrentSources
        $artifacts = Find-Artifacts
    } catch {
        Write-Host ""
        Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
        exit 1
    }
}
if (!$artifacts.Asi -or !$artifacts.Dll) {
    Write-Host ""
    Write-Host "ERROR: SuperMenu.asi or ViceHook.dll was not found after the build." -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "Required components found:" -ForegroundColor Green
Write-Host "  $($artifacts.Dll)"
Write-Host "  $($artifacts.Asi)"

$mods = @(Find-ModFolders)
if (![string]::IsNullOrWhiteSpace($ModsDir)) {
    $manual = Add-UniquePath $ModsDir
    if (!$manual) {
        Write-Host "ERROR: Invalid mods folder: $ModsDir" -ForegroundColor Red
        exit 1
    }
    $mods = @([PSCustomObject]@{ Path = $manual; Score = 100 })
}
if ($mods.Count -eq 0) {
    Write-Host ""
    $manual = Read-Host "No mods folder was detected. Enter the full mods folder path"
    $manual = Add-UniquePath $manual
    if (!$manual) {
        Write-Host "ERROR: Invalid mods folder." -ForegroundColor Red
        exit 1
    }
    $mods = @([PSCustomObject]@{ Path = $manual; Score = 100 })
}

$selected = $mods[0]
if ($mods.Count -gt 1 -and !$Auto -and !$InstallAll) {
    Write-Host ""
    Write-Host "Detected mod folders:" -ForegroundColor Yellow
    for ($i = 0; $i -lt $mods.Count; $i++) {
        Write-Host ("  [{0}] {1}" -f ($i + 1), $mods[$i].Path)
    }
    $answer = Read-Host "Select a number [1]"
    if ([string]::IsNullOrWhiteSpace($answer)) { $answer = "1" }
    $index = 0
    if ([int]::TryParse($answer, [ref]$index) -and $index -ge 1 -and $index -le $mods.Count) {
        $selected = $mods[$index - 1]
    }
}

$targets = @()
if ($InstallAll) {
    $targets = @($mods | ForEach-Object { $_.Path } | Select-Object -Unique)
} elseif (![string]::IsNullOrWhiteSpace($ModsDir)) {
    $targets = @($selected.Path)
} else {
    $targets = @($selected.Path)
}
Write-Host ""
Write-Host "Target mods folder(s):" -ForegroundColor Cyan
foreach ($target in $targets) {
    Write-Host "  $target"
}

$processes = @("GTA6","game_scarlett_master","ViceHook","Victory","Darner")
$running = foreach ($name in $processes) {
    Get-Process -Name $name -ErrorAction SilentlyContinue
}
if ($running) {
    Write-Host ""
    Write-Host "WARNING: A possible game/modding process is running." -ForegroundColor Yellow
    Write-Host "Close the game completely before installing." -ForegroundColor Yellow
    $continue = Read-Host "Continue anyway? [y/N]"
    if ($continue -notmatch "(?i)^y") { exit 2 }
}

if ($WhatIf) {
    Write-Host ""
    Write-Host "WHATIF: No files would be copied." -ForegroundColor Cyan
    exit 0
}
$confirm = "y"
if (!$Auto) {
    $confirm = Read-Host "Install ViceHook.dll and SuperMenu.asi here? [Y/n]"
}
if ($confirm -match "(?i)^n") { exit 2 }

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$copied = @()
foreach ($target in $targets) {
    New-Item -ItemType Directory -Force $target | Out-Null
    $backup = Join-Path $target ".supermenu-backup"
    $backupDir = Join-Path $backup $stamp
    New-Item -ItemType Directory -Force $backupDir | Out-Null

    foreach ($item in @(
        [PSCustomObject]@{ Source = $artifacts.Dll; Name = "ViceHook.dll" },
        [PSCustomObject]@{ Source = $artifacts.Asi; Name = "SuperMenu.asi" }
    )) {
        $destination = Join-Path $target $item.Name
        if (Test-Path -LiteralPath $destination) {
            Copy-Item -LiteralPath $destination -Destination (Join-Path $backupDir $item.Name) -Force
        }
        Copy-Item -LiteralPath $item.Source -Destination $destination -Force
        $copied += $destination
    }
}

Write-Host ""
Write-Host "INSTALL COMPLETE" -ForegroundColor Green
foreach ($path in $copied) {
    Write-Host "  $path"
}
Write-Host "Backup: $backupDir"
Write-Host ""
Write-Host "Restart the game/launcher completely before loading the plugin."
