#version 330 core
in vec2 fragUV;
out vec4 fragColor;

uniform sampler2D tex;
uniform sampler3D lut;
uniform float intensity;

void main() {
    vec3 orig = texture(tex, fragUV).rgb;
    vec3 c = clamp(orig, 0.0, 1.0);
    float n = float(textureSize(lut, 0).x);
    // remap
    vec3 graded = texture(lut, c * (n - 1.0) / n + 0.5 / n).rgb;
    fragColor = vec4(mix(orig, graded, intensity), 1.0);
}
