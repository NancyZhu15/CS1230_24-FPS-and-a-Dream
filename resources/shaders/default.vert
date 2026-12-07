#version 330 core

// transform positions and normals into world space, then project vertices onto the screen

// read vertex attrucbutes
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(location = 3) in vec3 tangent;
layout(location = 4) in vec3 bitangent;

// get transformation matrices
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;
uniform mat3 normalMatrix;

//this is what goes to the fragment shader
out vec3 worldPosition;
out vec4 lightSpacePosition;
out vec3 worldNormal;
out vec2 textureUV;
out vec3 worldTangent;
out vec3 worldBitangent;

void main() {

    //transform the postitions
    vec4 world = model * vec4(position, 1.0);
    worldPosition = world.xyz;
    lightSpacePosition = lightSpaceMatrix * world;
    worldNormal = normalMatrix * normal;

    //transform the surface directions
    worldTangent = mat3(model) * tangent;
    worldBitangent = mat3(model) * bitangent;
    textureUV = uv;

    gl_Position = projection * view * world; // calculate clip space position
}