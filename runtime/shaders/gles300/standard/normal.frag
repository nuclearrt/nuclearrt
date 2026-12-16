#version 300 es
precision highp float;

in vec2 TexCoord;
in vec4 vColor;
flat in int vInkEffect;
flat in float vLinearFilter;
out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec4 uColor;
uniform int uInkEffect;

vec4 SampleLinear() {
    ivec2 size = textureSize(uTexture, 0);
    vec2 pos = TexCoord * vec2(size) - 0.5;
    vec2 blend = fract(pos);
    ivec2 a = clamp(ivec2(floor(pos)), ivec2(0), size - 1);
    ivec2 b = clamp(ivec2(floor(pos)) + 1, ivec2(0), size - 1);
    return mix(
        mix(texelFetch(uTexture, a, 0), texelFetch(uTexture, ivec2(b.x, a.y), 0), blend.x),
        mix(texelFetch(uTexture, ivec2(a.x, b.y), 0), texelFetch(uTexture, b, 0), blend.x),
        blend.y);
}

void main() {
    vec4 texColor = vLinearFilter > 0.5 ? SampleLinear() : texture(uTexture, TexCoord);
    if (texColor.a < 0.01) discard;

    int inkEffect = uInkEffect != 0 ? uInkEffect : vInkEffect;

    if (inkEffect == 2) // Inverted
    {
        texColor.rgb = 1.0 - texColor.rgb;
    }

    texColor *= uColor * vColor;

    if (inkEffect == 10) // Monochrome
    {
        float gray = dot(texColor.rgb, vec3(0.299, 0.587, 0.114));
        texColor.rgb = vec3(gray);
    }

    FragColor = texColor;
}
