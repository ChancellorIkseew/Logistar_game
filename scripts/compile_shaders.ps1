# Compiles SDL_GPU shaders (res/shaders/gpu/*.glsl) into res/shaders/gpu/spirv/*.spv (Vulkan)
# and res/shaders/gpu/dxil/*.dxil (Direct3D 12). Commit the results, so a build needs no shader tools.
#
# Requirements (in PATH):
#   glslc      - from the Vulkan SDK (https://vulkan.lunarg.com)
#   shadercross - SDL_shadercross CLI (https://github.com/libsdl-org/SDL_shadercross), builds DXIL from SPIR-V
#
# Usage: powershell -File scripts/compile_shaders.ps1 [-SkipDxil]
param([switch]$SkipDxil)
$ErrorActionPreference = 'Stop'

$root = Join-Path (Split-Path -Parent $PSScriptRoot) 'res/shaders/gpu'
$spirv = Join-Path $root 'spirv'
$dxil = Join-Path $root 'dxil'
New-Item -ItemType Directory -Force $spirv | Out-Null
if (-not $SkipDxil) { New-Item -ItemType Directory -Force $dxil | Out-Null }

foreach ($src in Get-ChildItem $root -Filter *.glsl) {
    $name = $src.BaseName
    $stage = if ($name -like 'vertex*') { 'vertex' } else { 'fragment' }
    $spv = Join-Path $spirv "$name.spv"

    & glslc "-fshader-stage=$stage" --target-env=vulkan1.0 -O $src.FullName -o $spv
    if ($LASTEXITCODE -ne 0) { throw "glslc failed: $name" }

    if (-not $SkipDxil) {
        & shadercross $spv -s SPIRV -d DXIL -t $stage -e main -o (Join-Path $dxil "$name.dxil")
        if ($LASTEXITCODE -ne 0) { throw "shadercross failed: $name" }
    }
    Write-Host "OK $name ($stage)"
}
