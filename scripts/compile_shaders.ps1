# Compiles SDL_GPU shaders (res/shaders/gpu/*.glsl) into res/shaders/gpu/spirv/*.spv (Vulkan)
# and res/shaders/gpu/dxil/*.dxil (Direct3D 12). Commit the results, so a build needs no shader tools.
#
# Pipeline: GLSL -glslc-> SPIR-V -spirv-cross-> HLSL (SM 6.0) -dxc-> DXIL
# spirv-cross already puts resources in the register spaces SDL_GPU expects (vertex uniforms: space1, fragment samplers: space2).
#
# Usage: powershell -File scripts/compile_shaders.ps1 -Glslc <path> -SpirvCross <path> -Dxc <path> [-SkipDxil]
param(
    [string]$Glslc = 'glslc',
    [string]$SpirvCross = 'spirv-cross',
    [string]$Dxc = 'dxc',
    [switch]$SkipDxil
)
$ErrorActionPreference = 'Stop'

$root = Join-Path (Split-Path -Parent $PSScriptRoot) 'res/shaders/gpu'
$spirv = Join-Path $root 'spirv'
$dxil = Join-Path $root 'dxil'
New-Item -ItemType Directory -Force $spirv | Out-Null
if (-not $SkipDxil) { New-Item -ItemType Directory -Force $dxil | Out-Null }
$tmp = Join-Path ([IO.Path]::GetTempPath()) 'logistar_shaders'
New-Item -ItemType Directory -Force $tmp | Out-Null

foreach ($src in Get-ChildItem $root -Filter *.glsl) {
    $name = $src.BaseName
    $stage = if ($name -like 'vertex*') { 'vertex' } else { 'fragment' }
    $profile = if ($stage -eq 'vertex') { 'vs_6_0' } else { 'ps_6_0' }
    $spv = Join-Path $spirv "$name.spv"

    & $Glslc "-fshader-stage=$stage" --target-env=vulkan1.0 -O $src.FullName -o $spv
    if ($LASTEXITCODE -ne 0) { throw "glslc failed: $name" }

    if (-not $SkipDxil) {
        $hlsl = Join-Path $tmp "$name.hlsl"
        & $SpirvCross $spv --hlsl --shader-model 60 --output $hlsl
        if ($LASTEXITCODE -ne 0) { throw "spirv-cross failed: $name" }
        & $Dxc -T $profile -E main -Fo (Join-Path $dxil "$name.dxil") $hlsl
        if ($LASTEXITCODE -ne 0) { throw "dxc failed: $name" }
    }
    Write-Host "OK $name ($stage)"
}
