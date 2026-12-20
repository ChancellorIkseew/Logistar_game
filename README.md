# Logistar_game
Space strategy-game: logistics, economy, wars.

Dev in progress...

<br>`third_party` - built in libs (compiling with project).</br>
<br>`libs (in .gitgnore)` - extern precompiled libs: SDL, SDL_Mixer.</br>

## Graphics API
Set `display.graphicsApi` in `settings.tin`: `opengl` (default), `vulkan` or `direct3d12`. Applied on restart.
`vulkan` and `direct3d12` use SDL_GPU and need precompiled shaders in `res/shaders/gpu/spirv` and `res/shaders/gpu/dxil`.
Build them with `scripts/compile_shaders.ps1` (needs `glslc` and SDL_shadercross) and commit the results.
