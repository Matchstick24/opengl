#version 460 core

out vec4 FragColor;
flat in vec4 colour;

void main()
{
    FragColor = colour;
}
