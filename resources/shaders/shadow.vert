#version 330 core

layout(location = 0) in vec3 objectPosition;

uniform mat4 model;
uniform mat4 lightSpaceMatrix;
out vec3 shadowWorldPosition;

void main()
{
    vec4 worldPos = model * vec4(objectPosition, 1.0);
    shadowWorldPosition = worldPos.xyz;
    gl_Position = lightSpaceMatrix * model * vec4(objectPosition, 1.0);
}