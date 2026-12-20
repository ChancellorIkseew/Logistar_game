#version 460
layout (location = 0) in vec2 inPosition;
layout (location = 1) in vec2 inTexCoord;   // [0.0 .. 1.0]
layout (location = 2) in vec4 inColor;      // Bytes are B,G,R,A. Alpha = time / 60.
layout (location = 3) in vec2 inLocalTex;   // Size in pixels.
//
layout (location = 0) out vec2 v_uv;
layout (location = 1) out vec2 v_pixelSize;
layout (location = 2) out float v_time;
//
layout (set = 1, binding = 0) uniform CameraData {
    mat4 u_view;
};

void main() {
    v_uv = inTexCoord;
    v_pixelSize = inLocalTex;
    v_time = inColor.a * 60.0; // 0.0..1.0 -> 0..60 seconds
    gl_Position = u_view * vec4(inPosition, 0.0, 1.0);
}
