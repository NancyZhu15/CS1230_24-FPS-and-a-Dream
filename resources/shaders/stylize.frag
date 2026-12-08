#version 330 core
// depth-based outlines
in vec2 fragUV;
out vec4 fragColor;

uniform sampler2D tex;
uniform sampler2D depthTex;
uniform float nearPlane;
uniform float farPlane;

float invDist(int dx, int dy) {
    ivec2 p = clamp(ivec2(gl_FragCoord.xy) + ivec2(dx, dy), ivec2(0), textureSize(depthTex, 0) - 1);
    float ndcDepth = texelFetch(depthTex, p, 0).r * 2.0 - 1.0;
    return (farPlane + nearPlane - ndcDepth * (farPlane - nearPlane)) / (2.0 * nearPlane * farPlane);
}

void main() {
    vec3 color = texture(tex, fragUV).rgb;
    float c = invDist(0, 0);
    float lap = 4.0 * c - invDist(2, 0) - invDist(-2, 0) - invDist(0, 2) - invDist(0, -2);
    float e = abs(lap) / c * float(textureSize(depthTex, 0).y);
    float edge = smoothstep(0.6, 1.5, e);

    fragColor = vec4(color * edge, 1.0);
}
