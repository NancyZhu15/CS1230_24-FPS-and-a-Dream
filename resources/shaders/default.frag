#version 330 core
// recieve vertex shader outputs
in vec3 worldPosition;
in vec4 lightSpacePosition;
in vec3 worldNormal;
in vec2 textureUV;
in vec3 worldTangent;
in vec3 worldBitangent;

//recive new texture settings
uniform sampler2D colorMap;
uniform sampler2D normalMap;
uniform int surface;
uniform vec2 textureRepeat;
uniform vec2 scrollOffset;
uniform vec3 emission;
uniform bool normalMapping;
uniform float normalStrength;


uniform float k_a;
uniform float k_d;
uniform float k_s;
uniform float shininess;

uniform vec3 ambientColor;
uniform vec3 diffuseColor;
uniform vec3 specularColor;
uniform vec3 cameraPosition;

struct Light {

    int type;
    vec3 color;
    vec3 position;
    vec3 direction;
    vec3 attenuation;
    float angle;
    float penumbra;
};

uniform Light light;
uniform bool ambientPass;
uniform sampler2D shadowMap;
uniform samplerCube pointShadowMap;
uniform bool enableShadows;
uniform float shadowBias;
uniform float pointShadowFar;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 brightColor;
layout(location = 2) out vec4 gPosition;
layout(location = 3) out vec4 gNormal;
layout(location = 4) out vec4 gGeoNormal;
layout(location = 5) out vec4 gAlbedo;
layout(location = 6) out vec4 gSpecular;
uniform bool geometryPass;
const float glowBoost = 3.0;

float getSpotFalloff(Light light, vec3 toLight) {

    float directionLength = length(light.direction);
    if (directionLength <= 0.0) {

        return 0.0;
    }

    vec3 direction = light.direction / directionLength; // compare the spotlight direction with the direction toward the surface
    float cosine = clamp(dot(direction, -toLight), -1.0, 1.0);
    float theta = acos(cosine);
    float outerAngle = light.angle;
    float penumbra = clamp(light.penumbra, 0.0, outerAngle);
    float innerAngle = outerAngle - penumbra;

    if (theta > outerAngle) {

        return 0.0;
    }

    if (theta <= innerAngle || penumbra <= 0.0) { // a zero penumbra gives the spotlight a hard edge

        return 1.0;
    }

    float t = (theta - innerAngle) / penumbra; // smoothly fade from the inner cone to the outer edge
    return 1.0 - (3.0 * t * t - 2.0 * t * t * t);
}

// calculate phong lighting with directional, point, and spot lights

//Samples the color texture to get the brick, pavement, or advertisement color.
//Optionally samples the normal map to change which direction that small part of the surface faces.
//Runs your existing Phong lighting using the color and normal.
//The base pass adds ambient and emission once; each light pass adds shadowed Phong lighting.
//Writes the result to fragColor.
float calculateShadow(vec4 lightPosition, vec3 normal, vec3 directionToLight) {
    if (lightPosition.w <= 0.00001) {
            return 0.0;
        }

    vec3 shadowCoords = lightPosition.xyz / lightPosition.w;
    shadowCoords = shadowCoords * 0.5 + 0.5;

    if (shadowCoords.x < 0.0 || shadowCoords.x > 1.0 ||
        shadowCoords.y < 0.0 || shadowCoords.y > 1.0 ||
        shadowCoords.z < 0.0 || shadowCoords.z > 1.0) {
        return 0.0;
    }

    float closestDepth = texture(shadowMap, shadowCoords.xy).r;
    float currentDepth = shadowCoords.z;

    float bias = max(2.0 * shadowBias * (1.0 - dot(normal, directionToLight)),shadowBias);

    if (currentDepth - bias > closestDepth) {
        return 1.0;
    }

    return 0.0;
}

float calculatePointShadow(vec3 position,vec3 lightPosition,vec3 normal,vec3 directionToLight) {
    vec3 directionFromLight = position - lightPosition;
    float currentDepth = length(directionFromLight) / pointShadowFar;

    if (currentDepth <= 0.0 || currentDepth >= 1.0) {
        return 0.0;
    }

    float closestDepth = texture(pointShadowMap,directionFromLight).r;

    float bias = max(2.0 * shadowBias * (1.0 - dot(normal, directionToLight)),shadowBias);

    if (currentDepth - bias > closestDepth) {
        return 1.0;
    }

    return 0.0;
}

void main() {

    vec3 normal = normalize(worldNormal);
    vec2 uv = textureUV * textureRepeat + scrollOffset;
    vec3 texel = surface != 0 ? texture(colorMap, uv).rgb : vec3(1.0);
    vec3 materialDiffuse = diffuseColor * texel;

    if (normalMapping && (surface == 1 || surface == 2)) {
            vec3 tangent = normalize(worldTangent - normal * dot(normal, worldTangent));
            float handedness = dot(cross(normal, tangent), worldBitangent) < 0.0 ? -1.0 : 1.0;
            vec3 bitangent = handedness * normalize(cross(normal, tangent));
            vec3 mapped = (texture(normalMap, uv).rgb * 255.0 - 128.0) / 127.0;
            mapped.xy *= normalStrength;
            normal = normalize(mat3(tangent, bitangent, normal) * normalize(mapped));
        }

    if (ambientPass) {
        fragColor = vec4(k_a * ambientColor * texel + emission * texel, 1.0);
        brightColor = vec4(emission * texel * glowBoost, 1.0);
        if (geometryPass) {
                    gPosition = vec4(worldPosition, shininess);
                    gNormal = vec4(normal, 1.0);
                    gGeoNormal = vec4(normalize(worldNormal), 1.0);
                    gAlbedo = vec4(materialDiffuse, 1.0);
                    gSpecular = vec4(specularColor, 1.0);
                }
        return;
    }

    fragColor = vec4(0.0);
    brightColor = vec4(0.0);
    vec3 color = vec3(0.0);

    if (normalMapping && (surface == 1 || surface == 2)) {
        // orthogonalize again after interpolation, including for scaled walls
        vec3 tangent = normalize(worldTangent - normal * dot(normal, worldTangent));
        float handedness = dot(cross(normal, tangent), worldBitangent) < 0.0 ? -1.0 : 1.0;
        vec3 bitangent = handedness * normalize(cross(normal, tangent));
        // center at byte 128 so the supplied flat normal texture is exactly flat
        vec3 mapped = (texture(normalMap, uv).rgb * 255.0 - 128.0) / 127.0;
        mapped.xy *= normalStrength;
        normal = normalize(mat3(tangent, bitangent, normal) * normalize(mapped));
    }

    { // One light per additive pass.

        vec3 toLight;
        float attenuation = 1.0;

        if (light.type == 0) {

            float directionLength = length(light.direction); // directional lights travel opposite the direction toward the light

            if (directionLength <= 0.0) {

                return;
            }
            toLight = -light.direction / directionLength;

        } else {

            vec3 offset = light.position - worldPosition;
            float d = length(offset);

            if (d <= 0.0) {
                return;
            }

            toLight = offset / d;
            vec3 f = light.attenuation; // point lights get weaker with distance
            float denominator = f.x + f.y * d + f.z * d * d;
            attenuation = denominator > 0.0 ? min(1.0, 1.0 / denominator) : 1.0;

            if (light.type == 2) { // spotlights also fade based on their cone angle

                attenuation *= getSpotFalloff(light, toLight);
            }
        }

        float diffuse = max(dot(normal, toLight), 0.0);
        float specular = 0.0;

        if (diffuse > 0.0) { // only add highlights when the light faces the surface

            vec3 viewOffset = cameraPosition - worldPosition;
            float viewDistance = length(viewOffset);

            if (viewDistance > 0.0) {

                vec3 toCamera = viewOffset / viewDistance;

                vec3 reflected = 2.0 * dot(normal, toLight) * normal - toLight; // reflect the incoming light around the normal
                float alignment = max(dot(reflected, toCamera), 0.0);

                if (shininess <= 0.0) { // handle zero shininess without calling pow with zero to zero

                    specular = 1.0;
                } else {

                    specular = pow(alignment, shininess);
                }
            }
        }

        vec3 diffuseTerm = k_d * materialDiffuse * diffuse;
        vec3 specularTerm = k_s * specularColor * specular;
        float visibility = 1.0;
        if (enableShadows && diffuse > 0.0) {
            // Normal maps change lighting, not the geometry stored in the shadow map.
            vec3 shadowNormal = normalize(worldNormal);
            if (light.type == 1) {
                visibility = 1.0 - calculatePointShadow(
                    worldPosition, light.position, shadowNormal, toLight
                    );
            } else {
                visibility = 1.0 - calculateShadow(
                    lightSpacePosition, shadowNormal, toLight
                    );
            }
        }
        color += visibility * attenuation * light.color * (diffuseTerm + specularTerm);
    }

    fragColor = vec4(color, 0.0);
}