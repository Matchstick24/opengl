// INCLUDES //

#include "texture.h"

// STRUCTS //

struct TextureFormatInfo 
{
    GLenum internalFormat;
    GLenum format;
    GLenum type;

    int channels;
};

// MAIN //

TextureFormatInfo ChooseTextureFormat(int channels) 
{
    TextureFormatInfo info;
    info.channels = channels;
    info.type     = GL_UNSIGNED_BYTE;

    switch (channels) 
    {
        case 1:

            info.internalFormat = GL_R8;
            info.format = GL_RED;
            break;

        case 2:

            info.internalFormat = GL_RG8;
            info.format = GL_RG;
            break;

        case 3:

            info.internalFormat = GL_RGB8;
            info.format = GL_RGB;
            break;

        case 4:

            info.internalFormat = GL_RGBA8;
            info.format = GL_RGBA;
            break;

        default:

            info.internalFormat = GL_RGBA8;
            info.format = GL_RGBA;
            break;
    }

    return info;
}

Texture_2D::Texture_2D(const char* texture_file, GLenum texture_type)
{

    int width, height, nrChannels;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(texture_file, &width, &height, &nrChannels, 0);

    if (!data)
    {
        std::cout << "Failed to load texture, try again" << std::endl;
        return;
    }

    TextureFormatInfo format = ChooseTextureFormat(nrChannels);

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D
    (
        GL_TEXTURE_2D,
        0,
        format.internalFormat,
        width,
        height,
        0,
        format.format,
        format.type,
        data
    );

    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);
}

Texture_2D::~Texture_2D()
{
    glDeleteTextures(1, &id);
}