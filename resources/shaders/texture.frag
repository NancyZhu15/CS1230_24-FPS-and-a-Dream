#version 330 core

in vec2 fragUV;

uniform sampler2D imageTexture;
uniform sampler2D depthTexture;

uniform bool enableFilter;
uniform bool showDepth;

uniform mat4 inverseProjection;
uniform float depthDisplayFar;

uniform bool enableFog;
uniform float fogStart;
uniform float fogEnd;
uniform vec3 fogColor;

uniform sampler2D shadowMap;
uniform bool showShadowMap;

uniform samplerCube pointShadowMap;
uniform bool shadowIsPoint;

uniform bool hasShadowMap;

uniform sampler2D bloomTexture;
uniform bool enableBloom;
uniform float bloomStrength;

out vec4 fragColor;

void main()
{
    if (showShadowMap) {
        if (!hasShadowMap) {
            fragColor = vec4(1.0);
            return;
        }
        float lightDepth;

        if (shadowIsPoint) {
            float longitude = (fragUV.x - 0.5) * 6.2831853;
            float latitude = (fragUV.y - 0.5) * 3.1415927;

            vec3 direction = vec3(
                cos(latitude) * cos(longitude),
                sin(latitude),
                cos(latitude) * sin(longitude)
            );

            lightDepth = texture(pointShadowMap, direction).r;
        } else {
            lightDepth = texture(shadowMap, fragUV).r;
        }

        fragColor = vec4(vec3(lightDepth), 1.0);
        return;
    }
    float depth = texture(depthTexture, fragUV).r;

    vec3 viewPosition = vec3(0.0);

    if (depth < 1.0 && (showDepth || enableFog)) {
        vec4 ndcPosition = vec4(
            fragUV * 2.0 - 1.0,
            depth * 2.0 - 1.0,
            1.0
        );

        vec4 position = inverseProjection * ndcPosition;
        viewPosition = position.xyz / position.w;
    }


    if (showDepth) {
        if (depth >= 1.0) {
            fragColor = vec4(1.0);
            return;
        }

        float linearDepth = -viewPosition.z;
        float gray = clamp(linearDepth / depthDisplayFar, 0.0, 1.0);

        fragColor = vec4(vec3(gray), 1.0);
        return;
    }

    fragColor = texture(imageTexture, fragUV);

    if (enableFog) {
        if (depth >= 1.0) {
            fragColor.rgb = fogColor;
        } else {
            float distanceToCamera = length(viewPosition);
            float visibility = (fogEnd - distanceToCamera) / max(fogEnd - fogStart, 0.0001);
            visibility = clamp(visibility, 0.0, 1.0);
            fragColor.rgb = mix(fogColor, fragColor.rgb, visibility);
        }
    }

    if (enableFilter) {
        fragColor.rgb = vec3(1.0) - fragColor.rgb;
    }

    if (enableBloom) {
            fragColor.rgb += texture(bloomTexture, fragUV).rgb * bloomStrength;
        }
}