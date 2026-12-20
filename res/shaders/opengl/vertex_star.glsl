#version 460 core

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;   // Ужe [0.0 .. 1.0] благодаря TextureRect(0,0,1,1)
layout(location = 2) in vec4 inColor;      // RGBA [0..1]
layout(location = 3) in vec2 inLocalTex;   // Локальные пиксели [0 .. size]

layout(std140, binding = 0) uniform CameraData {
    mat4 u_view;
};

out vec2 v_uv;
out vec2 v_pixelSize;
out float v_time;

void main() {
    // Берём нормализованные UV из location 1 (inTexCoord)
    v_uv = inTexCoord; 
    
    // Передаем фактический размер звезды в пикселях (если нужен для процедурной графики)
    v_pixelSize = inLocalTex; 
    
    // Распаковываем время из Alpha-канала (0.0..1.0 -> 0..60 секунд)
    v_time = inColor.a * 60.0; 

    gl_Position = u_view * vec4(inPosition, 0.0, 1.0);
}
