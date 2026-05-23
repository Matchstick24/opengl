#pragma once

// INCLUDES //

#include "stb_image.h"
#include <iostream>
#include <glad/glad.h>

// MAIN //

struct Texture_2D
{
    unsigned int id = 0; // 0 means not created //

    Texture_2D(const char* texture_file, GLenum texture_type = GL_UNSIGNED_BYTE);
    ~Texture_2D();

    void Bind(GLint unit)
    {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, id);
    };
};