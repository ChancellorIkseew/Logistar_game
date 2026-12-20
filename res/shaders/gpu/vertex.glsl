#version 460
// SDL_GPU version of ../vertex.glsl. Vertex uniforms: set 1, samplers: set 2 (fragment).
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;
layout (location = 2) in vec4 inColor;    // Bytes are B,G,R,A (see Vertex::color), swizzled below.
layout (location = 3) in vec2 inLocalTex;
//
layout (location = 0) out vec2 outTexCoord;
layout (location = 1) out vec4 outColor;
//
layout (set = 1, binding = 0) uniform CameraData {
    mat4 view;
};

void main() {
    outTexCoord = inTexCoord;
    outColor = inColor.bgra;
    gl_Position = view * vec4(inPosition, 0.0, 1.0);
}
