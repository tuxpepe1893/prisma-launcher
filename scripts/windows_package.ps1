# SPDX-License-Identifier: GPL-3.0-only
# Prisma Launcher - Fork of Prism Launcher
# Copyright (C) 2026 Prisma Launcher Contributors
param(
    [string]$BuildDir = "build",
    [string]$InstallDir = "install",
    [string]$DistDir = "dist",
    [string]$Arch = "amd64",
    [string]$Version = ""
)

$ErrorActionPreference = "Stop"

$RootDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
Push-Location $RootDir
try {
    if (-not [System.IO.Path]::IsPathRooted($BuildDir)) {
        $BuildDir = Join-Path $RootDir $BuildDir
    }
    if (-not [System.IO.Path]::IsPathRooted($InstallDir)) {
        $InstallDir = Join-Path $RootDir $InstallDir
    }
    if (-not [System.IO.Path]::IsPathRooted($DistDir)) {
        $DistDir = Join-Path $RootDir $DistDir
    }

    if ([string]::IsNullOrWhiteSpace($Version)) {
        $cmakeTxt = Get-Content -Path (Join-Path $RootDir "CMakeLists.txt") -Raw
        $maj = [regex]::Match($cmakeTxt, 'set\(Launcher_VERSION_MAJOR\s+(\d+)\)').Groups[1].Value
        $min = [regex]::Match($cmakeTxt, 'set\(Launcher_VERSION_MINOR\s+(\d+)\)').Groups[1].Value
        $pat = [regex]::Match($cmakeTxt, 'set\(Launcher_VERSION_PATCH\s+(\d+)\)').Groups[1].Value
        if (-not $maj -or -not $min -or -not $pat) {
            throw "Failed to parse version from CMakeLists.txt"
        }
        $Version = "$maj.$min.$pat"
    }

    if (Test-Path $InstallDir) {
        Remove-Item -Recurse -Force $InstallDir
    }
    New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null

    cmake --install $BuildDir --prefix $InstallDir
    if ($LASTEXITCODE -ne 0) {
        throw "cmake --install failed with exit code $LASTEXITCODE"
    }

    $exePath = Join-Path $InstallDir "prismalauncher.exe"
    if (-not (Test-Path $exePath)) {
        throw "Expected executable not found at $exePath"
    }

    $windeployqt = Get-Command "windeployqt" -ErrorAction SilentlyContinue
    if (-not $windeployqt -and $env:QT_ROOT_DIR) {
        $candidate = Join-Path $env:QT_ROOT_DIR "bin\windeployqt.exe"
        if (Test-Path $candidate) {
            $windeployqt = Get-Command $candidate
        }
    }
    if ($windeployqt) {
        & $windeployqt.Source --no-translations --no-system-d3d-compiler --no-opengl-sw $exePath
        if ($LASTEXITCODE -ne 0) {
            throw "windeployqt failed with exit code $LASTEXITCODE"
        }
    } else {
        Write-Warning "windeployqt not found; skipping Qt deployment step."
    }

    $licDir = Join-Path $InstallDir "licenses"
    New-Item -ItemType Directory -Path $licDir -Force | Out-Null
    Copy-Item -Path (Join-Path $RootDir "LICENSE") -Destination (Join-Path $licDir "LICENSE") -Force
    Copy-Item -Path (Join-Path $RootDir "COPYING.md") -Destination (Join-Path $licDir "COPYING.md") -Force
    Copy-Item -Path (Join-Path $RootDir "LICENSES") -Destination (Join-Path $licDir "LICENSES") -Recurse -Force

    if (-not (Test-Path (Join-Path $licDir "LICENSE"))) {
        throw "Expected bundled LICENSE missing at $licDir\LICENSE"
    }

    New-Item -ItemType Directory -Path $DistDir -Force | Out-Null
    $zipName = "PrismaLauncher-$Version-windows-$Arch.zip"
    $zipPath = Join-Path $DistDir $zipName
    $shaPath = "$zipPath.sha256"

    if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
    if (Test-Path $shaPath) { Remove-Item -Force $shaPath }

    Compress-Archive -Path (Join-Path $InstallDir "*") -DestinationPath $zipPath -Force

    $hash = (Get-FileHash -Path $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
    Set-Content -Path $shaPath -Value "$hash  $zipName" -Encoding ascii
    Write-Host "Packaged and verified: $zipPath"
    Write-Host "$hash  $zipName"
} finally {
    Pop-Location
}
