#version 450 core
layout (location = 0) in vec2 inTexCoord;
layout (location = 1) in vec4 inColor;
//
layout (location = 0) out vec4 fragColor;
//
layout (binding = 0) uniform sampler2D fontAtlas;

void main() {
    float alpha = texture(fontAtlas, inTexCoord).r;
    fragColor = vec4(inColor.rgb, inColor.a * alpha);
}
