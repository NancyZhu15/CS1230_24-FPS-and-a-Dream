#version 330 core

in vec2 fragUV;

uniform sampler2D gPosition;
uniform sampler2D gNormal;
uniform sampler2D gGeoNormal;
uniform sampler2D gAlbedo;
uniform sampler2D gSpecular;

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
uniform float k_d;
uniform float k_s;
uniform vec3 cameraPosition;
uniform mat4 lightSpaceMatrix;
uniform sampler2D shadowMap;
uniform samplerCube pointShadowMap;
uniform bool enableShadows;
uniform float shadowBias;
uniform float pointShadowFar;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 brightColor;

float getSpotFalloff(Light light, vec3 toLight) {
    float directionLength = length(light.direction);
    if (directionLength <= 0.0) {
        return 0.0;
    }
    vec3 direction = light.direction / directionLength;
    float cosine = clamp(dot(direction, -toLight), -1.0, 1.0);
    float theta = acos(cosine);
    float outerAngle = light.angle;
    float penumbra = clamp(light.penumbra, 0.0, outerAngle);
    float innerAngle = outerAngle - penumbra;
    if (theta > outerAngle) {
        return 0.0;
    }
    if (theta <= innerAngle || penumbra <= 0.0) {
        return 1.0;
    }
    float t = (theta - innerAngle) / penumbra;
    return 1.0 - (3.0 * t * t - 2.0 * t * t * t);
}

float calculateShadow(vec4 lightPosition, vec3 normal, vec3 directionToLight) {
    if (lightPosition.w <= 0.00001) {
        return 0.0;
    }
    vec3 shadowCoords = lightPosition.xyz / lightPosition.w;
    shadowCoords = shadowCoords * 0.5 + 0.5;
    if (shadowCoords.x < 0.0 || shadowCoords.x > 1.0 || shadowCoords.y < 0.0 || shadowCoords.y > 1.0 || shadowCoords.z < 0.0 || shadowCoords.z > 1.0) {
        return 0.0;
    }
    float closestDepth = texture(shadowMap, shadowCoords.xy).r;
    float currentDepth = shadowCoords.z;
    float bias = max(2.0 * shadowBias * (1.0 - dot(normal, directionToLight)), shadowBias);
    if (currentDepth - bias > closestDepth) {
        return 1.0;
    }
    return 0.0;
}

float calculatePointShadow(vec3 position, vec3 lightPosition, vec3 normal, vec3 directionToLight) {
    vec3 directionFromLight = position - lightPosition;
    float currentDepth = length(directionFromLight) / pointShadowFar;
    if (currentDepth <= 0.0 || currentDepth >= 1.0) {
        return 0.0;
    }
    float closestDepth = texture(pointShadowMap, directionFromLight).r;
    float bias = max(2.0 * shadowBias * (1.0 - dot(normal, directionToLight)), shadowBias);
    if (currentDepth - bias > closestDepth) {
        return 1.0;
    }
    return 0.0;
}

void main() {
    fragColor = vec4(0.0);
    brightColor = vec4(0.0);
    vec4 normalData = texture(gNormal, fragUV);
    if (normalData.a < 0.5) {
        return;
    }
    vec4 positionData = texture(gPosition, fragUV);
    vec3 worldPosition = positionData.xyz;
    float shininess = positionData.w;
    vec3 normal = normalize(normalData.xyz);
    vec3 shadowNormal = normalize(texture(gGeoNormal, fragUV).xyz);
    vec3 materialDiffuse = texture(gAlbedo, fragUV).rgb;
    vec3 specularColor = texture(gSpecular, fragUV).rgb;
    vec4 lightSpacePosition = lightSpaceMatrix * vec4(worldPosition, 1.0);
    vec3 toLight;
    float attenuation = 1.0;
    if (light.type == 0) {
        float directionLength = length(light.direction);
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
        vec3 f = light.attenuation;
        float denominator = f.x + f.y * d + f.z * d * d;
        attenuation = denominator > 0.0 ? min(1.0, 1.0 / denominator) : 1.0;
        if (light.type == 2) {
            attenuation *= getSpotFalloff(light, toLight);
        }
    }
    float diffuse = max(dot(normal, toLight), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0) {
        vec3 viewOffset = cameraPosition - worldPosition;
        float viewDistance = length(viewOffset);
        if (viewDistance > 0.0) {
            vec3 toCamera = viewOffset / viewDistance;
            vec3 reflected = 2.0 * dot(normal, toLight) * normal - toLight;
            float alignment = max(dot(reflected, toCamera), 0.0);
            if (shininess <= 0.0) {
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
        if (light.type == 1) {
            visibility = 1.0 - calculatePointShadow(worldPosition, light.position, shadowNormal, toLight);
        } else {
            visibility = 1.0 - calculateShadow(lightSpacePosition, shadowNormal, toLight);
        }
    }
    vec3 color = visibility * attenuation * light.color * (diffuseTerm + specularTerm);
    fragColor = vec4(color, 0.0);
}