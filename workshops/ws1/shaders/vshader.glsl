#version 450 core

in vec3 vPosition;
in vec3 vNormal;

uniform mat4 M;
uniform mat4 V;
uniform mat4 P;

out vec3 vColor;

void main() {
    gl_Position = P * V * M * vec4(vPosition, 1.0);

    // light and material
    vec3 Ia = vec3(0.1, 0.1, 0.1);
    vec3 Il = vec3(0.4, 0.4, 0.2);
    vec3 ka = vec3(1.0), kd = vec3(1.0), ks = vec3(1.0);
    float alpha = 15.0;
    vec4 lightWorld = vec4(1.0, 1.0, 2.0, 1.0);

    // everything in view space
    vec3 pos = (V * M * vec4(vPosition, 1.0)).xyz;
    vec3 n = normalize(mat3(V * M) * vNormal);
    vec3 l = normalize((V * lightWorld).xyz - pos);   // normalized: light position (times V) minus pos
    vec3 v = normalize(-pos);   // normalized: camera is at the origin, so minus pos

    vec3 ambient = Ia * ka;              // Ia * ka
    vec3 diffuse = Il * kd * max(dot(n, l), 0.0);              // Il * kd * max(dot(n, l), 0.0)
    vec3 specular = vec3(0.0);
    if (dot(n, l) > 0.0) {
        vec3 r = reflect(-l, n);
        specular = Il * ks * pow(max(dot(r, v), 0.0), alpha);              // Il * ks * pow(max(dot(r, v), 0.0), alpha)
    }

    vColor = ambient + diffuse + specular;
}