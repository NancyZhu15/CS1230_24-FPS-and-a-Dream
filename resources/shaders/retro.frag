#version 330 core
in vec2 fragUV;
out vec4 fragColor;

uniform sampler2D tex;

const float BLOCK  = 2.0; // big pixel
const float LEVELS = 6.0; // shades per color

const float bayer[16] = float[16]( 0.,  8.,  2., 10.,
                                  12.,  4., 14.,  6.,
                                   3., 11.,  1.,  9.,
                                  15.,  7., 13.,  5.);

void main() {
    // pixelate
    vec2 cell = floor(gl_FragCoord.xy / BLOCK);
    vec2 center = (cell + 0.5) * BLOCK / vec2(textureSize(tex, 0));
    vec3 color = clamp(texture(tex, center).rgb, 0.0, 1.0);
    // dither
    ivec2 b = ivec2(mod(cell, 4.0));
    float t = (bayer[b.y * 4 + b.x] + 0.5) / 16.0 - 0.5;
    color = floor(color * (LEVELS - 1.0) + 0.5 + t) / (LEVELS - 1.0);

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}