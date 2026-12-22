[CmdletBinding()]
param(
    [switch]$Clean,
    [switch]$RebuildApp,
    [switch]$Run
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$LibDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RootDir = Split-Path -Parent $LibDir

$LibBuildDir = Join-Path $LibDir "build"
$AppBuildDir = Join-Path $RootDir "build"
$AppExe = Join-Path $AppBuildDir "MechLoop.exe"
$StaticLib = Join-Path $LibBuildDir "libimgui_lib.a"

$UcrtBin = "C:\msys64\ucrt64\bin"
if ((Test-Path $UcrtBin) -and ($env:PATH -notlike "*$UcrtBin*")) {
    $env:PATH = "$UcrtBin;$env:PATH"
}

function Stop-RunningApp {
    $procs = Get-Process -Name "MechLoop" -ErrorAction SilentlyContinue
    if ($procs) {
        Write-Host "[buildstatic] Chiudo istanze attive di MechLoop.exe..." -ForegroundColor Yellow
        $procs | Stop-Process -Force
        Start-Sleep -Milliseconds 250
    }
}

function Invoke-CMakeBuild {
    param(
        [string]$SourceDir,
        [string]$BuildDir,
        [string]$Label,
        [switch]$ForceClean
    )

    if ($ForceClean -and (Test-Path $BuildDir)) {
        Write-Host "[buildstatic] Pulizia $BuildDir..." -ForegroundColor DarkYellow
        Remove-Item -Recurse -Force $BuildDir
    }

    if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
        Write-Host "[buildstatic] Configurazione CMake ($Label)..." -ForegroundColor Cyan
        cmake -S $SourceDir -B $BuildDir -G "Ninja"
    }

    Write-Host "[buildstatic] Compilazione ($Label)..." -ForegroundColor Cyan
    cmake --build $BuildDir
}

Stop-RunningApp

Invoke-CMakeBuild -SourceDir $LibDir -BuildDir $LibBuildDir -Label "imgui_lib" -ForceClean:$Clean

if (-not (Test-Path $StaticLib)) {
    throw "[buildstatic] Libreria statica non trovata: $StaticLib"
}

if ($RebuildApp -or $Clean -or (Test-Path (Join-Path $AppBuildDir "CMakeCache.txt"))) {
    Invoke-CMakeBuild -SourceDir $RootDir -BuildDir $AppBuildDir -Label "MechLoop" -ForceClean:$Clean
}

$RootIni = Join-Path $RootDir "imgui.ini"
if ($Clean -and (Test-Path $RootIni)) {
    Remove-Item -Force $RootIni
}

Write-Host "[buildstatic] OK -> $StaticLib" -ForegroundColor Green
if (Test-Path $AppExe) {
    Write-Host "[buildstatic] OK -> $AppExe" -ForegroundColor Green
}

if ($Run) {
    if (-not (Test-Path $AppExe)) {
        throw "[buildstatic] Eseguibile non trovato: $AppExe"
    }
    Write-Host "[buildstatic] Avvio MechLoop.exe..." -ForegroundColor Cyan
    & $AppExe
}