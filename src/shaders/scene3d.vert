#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
    vec4 lightDir;
} pc;

layout(location = 0) out vec3 outNormal;
layout(location = 1) out vec3 outColor;

void main() {
    vec4 worldPos = pc.model * vec4(inPos, 1.0);
    outNormal = mat3(pc.model) * inNormal;
    outColor = inColor;
    gl_Position = pc.viewProj * worldPos;
}