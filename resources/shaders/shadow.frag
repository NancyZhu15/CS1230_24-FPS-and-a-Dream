#version 330 core

in vec3 shadowWorldPosition;

uniform bool pointShadowPass;
uniform vec3 pointLightPosition;
uniform float pointShadowFar;

void main()
{
    if (pointShadowPass) {
        float distanceToLight = length(
            shadowWorldPosition - pointLightPosition
        );

        gl_FragDepth = distanceToLight / pointShadowFar;
    } else {
        gl_FragDepth = gl_FragCoord.z;
    }
}