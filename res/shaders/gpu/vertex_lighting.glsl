#version 460
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;
layout (location = 2) in vec4 inColor;    // Bytes are B,G,R,A, swizzled below.
//
layout (location = 0) out vec2 outLocalPos; // [-1, 1]
layout (location = 1) out vec4 outColor;
//
layout (set = 1, binding = 0) uniform CameraData {
    mat4 view;
};

void main() {
    outColor = inColor.bgra;
    outLocalPos = inTexCoord * 2.0 - vec2(1.0);
    gl_Position = view * vec4(inPosition, 0.0, 1.0);
}
