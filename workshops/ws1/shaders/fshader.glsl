#version 450

in vec3 fPos;
in vec3 fNormal;
uniform mat4 V;
out vec4 fColor;

in vec3 fObjPos;
layout(binding = 0) uniform sampler2D tex;

uniform vec3 Ia;
uniform vec3 Il;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform vec3 lightPos;
uniform float alpha;
uniform bool useTexture;


// MOVED SOME COMMANDS FROM VERTEX SHADER TO FRAGMENT SHADER TO ACHIEVE PER-PIXEL LIGHTING
void main(){

    // just the phong formula recreated
    
  
    vec4 lightWorld = vec4(lightPos, 1.0);

    // everything in view space
    vec3 pos = fPos;
    vec3 n = normalize(fNormal);
    vec3 l = normalize((V * lightWorld).xyz - pos);   // normalized: light position (times V) minus pos
    vec3 v = normalize(-pos);   // normalized: camera is at the origin, so minus pos

    vec3 ambient = Ia * ka;              // Ia * ka
    vec3 diffuse = Il * kd * max(dot(n, l), 0.0);              // Il * kd * max(dot(n, l), 0.0)
    vec3 specular = vec3(0.0);
    if (dot(n, l) > 0.0) {
        vec3 r = reflect(-l, n);
        specular = Il * ks * pow(max(dot(r, v), 0.0), alpha);              // Il * ks * pow(max(dot(r, v), 0.0), alpha)
    }

    vec3 p = fObjPos;
    // atan(p.z, p.x) / (2π) + 0.5
    float texU = atan(p.z, p.x) / (2.0 * 3.14159265358979323846) + 0.5;
    // asin(p.y / length(p)) / π + 0.5
    float texV = asin(p.y / length(p)) / 3.14159265358979323846 + 0.5;
    vec3 texColor = texture(tex, vec2(texU, texV)).rgb;
    if (!useTexture) {texColor = vec3(1.0, 1.0, 1.0);}
    fColor = vec4((ambient + diffuse) * texColor + specular, 1.0);
}
