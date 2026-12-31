#version 450 core

in vec3 vPosition;
in vec3 vNormal;

uniform mat4 M;
uniform mat4 V;
uniform mat4 P;

out vec3 fPos;
out vec3 fNormal;
out vec3 fObjPos;

void main() {
    gl_Position = P * V * M * vec4(vPosition, 1.0);
    fPos = (V * M * vec4(vPosition, 1.0)).xyz;
    fNormal = mat3(V * M) * vNormal;
    fObjPos = vPosition;
}