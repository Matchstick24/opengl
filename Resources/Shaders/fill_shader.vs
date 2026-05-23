#version 460 core

layout(location = 0) in vec3 aPos;
//layout(location = 1) in vec3 aUV;

struct InstanceData 
{
    mat4 transform;
    vec4 colour;
};

layout(std430, binding = 0) buffer InstanceBuffer 
{
    InstanceData instances[];
};

uniform mat4 view;
uniform mat4 projection;

flat out vec4 colour;

void main()
{
    mat4 transform = instances[gl_InstanceID].transform;
    colour = instances[gl_InstanceID].colour;
    gl_Position = projection * view * transform * vec4(aPos, 1.0);
}