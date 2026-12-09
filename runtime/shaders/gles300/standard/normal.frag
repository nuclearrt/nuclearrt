#version 300 es
precision highp float;

in vec2 TexCoord;
in vec4 vColor;
flat in int vInkEffect;
out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec4 uColor;
uniform int uInkEffect;

void main() {
    vec4 texColor = texture(uTexture, TexCoord);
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
