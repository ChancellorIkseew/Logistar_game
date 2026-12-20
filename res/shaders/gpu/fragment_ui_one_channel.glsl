#version 460
layout (location = 0) in vec2 inTexCoord;
layout (location = 0) out vec4 fragColor;
//
layout (set = 2, binding = 0) uniform sampler2D uGrid;

void main() {
    float v = texture(uGrid, inTexCoord).r;
    fragColor = vec4(v * 4.0, v * 2.0, v, 1.0);
}
