param(
    [string]$ShaderDir = $PSScriptRoot,
    [string]$OutDir = (Join-Path $PSScriptRoot "build"),
    [string[]]$Extensions = @(".vert", ".frag", ".comp", ".geom", ".tesc", ".tese", ".mesh", ".task", ".rgen", ".rint", ".rahit", ".rchit", ".rmiss", ".rcall"),
    [switch]$Clean
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-Glslc {
    $cmd = Get-Command glslc.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    if ($env:VULKAN_SDK) {
        $sdkGlslc = Join-Path $env:VULKAN_SDK "Bin\glslc.exe"
        if (Test-Path $sdkGlslc) { return $sdkGlslc }
    }

    $vulkanRoot = "C:\VulkanSDK"
    if (Test-Path $vulkanRoot) {
        $latest = Get-ChildItem $vulkanRoot -Directory | Sort-Object Name -Descending | Select-Object -First 1
        if ($latest) {
            $candidate = Join-Path $latest.FullName "Bin\glslc.exe"
            if (Test-Path $candidate) { return $candidate }
        }
    }

    throw "glslc.exe non trovato. Controlla VULKAN_SDK o il PATH."
}

$glslc = Resolve-Glslc

if ($Clean -and (Test-Path $OutDir)) {
    Remove-Item (Join-Path $OutDir "*.spv") -Force -ErrorAction SilentlyContinue
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$shaders = Get-ChildItem -Path $ShaderDir -File | Where-Object {
    $Extensions -contains $_.Extension.ToLowerInvariant()
}

if (-not $shaders) {
    Write-Host "Nessuno shader trovato in $ShaderDir" -ForegroundColor Yellow
    exit 0
}

$failed = 0
foreach ($shader in $shaders) {
    # Es. scene3d.vert -> scene3d.vert.spv
    $outFile = Join-Path $OutDir ($shader.Name + ".spv")
    Write-Host "[glslc] $($shader.Name) -> build\$($shader.Name).spv"

    & $glslc $shader.FullName -o $outFile
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Compilazione fallita: $($shader.Name)"
        $failed++
    }
}

if ($failed -gt 0) {
    exit 1
}

Write-Host "Completato: $($shaders.Count) shader compilati in $OutDir" -ForegroundColor Green