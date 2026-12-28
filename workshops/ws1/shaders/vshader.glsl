#version 450 core

in vec3 vPosition;
in vec3 vNormal;

uniform mat4 M;
uniform mat4 V;
uniform mat4 P;

out vec3 vColor;

void main()
{
    gl_Position = P * V * M * vec4(vPosition, 1.0);
    vColor = normalize(vNormal) * 0.5 + 0.5;
}