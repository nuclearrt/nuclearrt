#version 300 es
precision highp float;

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aInkEffect;
layout (location = 4) in float aLinearFilter;

out vec2 TexCoord;
out vec4 vColor;
flat out int vInkEffect;
flat out float vLinearFilter;

uniform mat4 uMVP;

void main() {
    gl_Position = uMVP * vec4(aPos, 0.0, 1.0);
    TexCoord = aTexCoord;
    vColor = aColor;
    vInkEffect = int(aInkEffect + 0.5);
    vLinearFilter = aLinearFilter;
}