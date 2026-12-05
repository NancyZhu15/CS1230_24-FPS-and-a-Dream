#version 330 core
// recieve vertex shader outputs
in vec3 worldPosition;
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

uniform int lightCount;
uniform Light lights[8];

out vec4 fragColor;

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
//Adds emission so signs and windows appear self-lit.
//Writes the result to fragColor.
void main() {

    vec3 normal = normalize(worldNormal);
    vec2 uv = textureUV * textureRepeat + scrollOffset;
    vec3 texel = surface != 0 ? texture(colorMap, uv).rgb : vec3(1.0);
    vec3 materialDiffuse = diffuseColor * texel;
    vec3 color = k_a * ambientColor * texel;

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

    for (int i = 0; i < lightCount; i++) {

        vec3 toLight;
        float attenuation = 1.0;

        if (lights[i].type == 0) {

            float directionLength = length(lights[i].direction); // directional lights travel opposite the direction toward the light

            if (directionLength <= 0.0) {

                continue;
            }
            toLight = -lights[i].direction / directionLength;

        } else {

            vec3 offset = lights[i].position - worldPosition;
            float d = length(offset);

            if (d <= 0.0) {
                continue;
            }

            toLight = offset / d;
            vec3 f = lights[i].attenuation; // point lights get weaker with distance
            float denominator = f.x + f.y * d + f.z * d * d;
            attenuation = denominator > 0.0 ? min(1.0, 1.0 / denominator) : 1.0;

            if (lights[i].type == 2) { // spotlights also fade based on their cone angle

                attenuation *= getSpotFalloff(lights[i], toLight);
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
        color += attenuation * lights[i].color * (diffuseTerm + specularTerm);
    }

    // emission makes signs self-lit; bloom belongs to the group integration
    color += emission * texel;
    fragColor = vec4(color, 1.0);
}