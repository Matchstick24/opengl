#pragma once

// INCLUDES //

#include <iostream>

#include <fstream>
#include <sstream>

#include <glad/glad.h>
#include "Utils/math.h"

// STRUCTS / MAIN //

struct Shader
{
    public:

        unsigned int id = 0;

        std::stringstream vs_data; // use .str() to get std::string, same for fs_data
        std::stringstream fs_data; 

        Shader(const char* vs_file_path, const char* fs_file_path);
        Shader(const std::string& vs_source, const std::string& fs_source);
        ~Shader();

        // Functions //

        void Use();

        void Set_UniformMat4(const char* name, glm::mat4 value);

        void Set_UniformFloat4(const char* name, glm::vec4 value);
        void Set_UniformFloat3(const char* name, glm::vec3 value);
        void Set_UniformFloat2(const char* name, glm::vec2 value);
        void Set_UniformFloat1(const char* name, float value);

        void Set_UniformInt1(const char* name, int value);

    private:

        void Compile();
};
