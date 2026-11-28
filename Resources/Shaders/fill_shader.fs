#version 460 core

out vec4 FragColor;
flat in vec3 colour;

void main()
{
    FragColor = vec4(colour, 1.0);
}
