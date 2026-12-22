#version 450

layout(location = 0) in vec3 inNormal;
layout(location = 1) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
    vec4 lightDir;
} pc;

layout(location = 0) out vec4 outColor;

void main() {
    vec3 n = normalize(inNormal);
    vec3 l = normalize(-pc.lightDir.xyz);
    float diff = max(dot(n, l), 0.15);
    outColor = vec4(inColor * diff, 1.0);
}