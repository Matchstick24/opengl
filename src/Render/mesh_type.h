#pragma once

// INCLUDES //

#include "glad/glad.h"
#include "Utils/math.h"

#include <vector>

// STRUCTS //

struct Vertex_Data_Type
{
    glm::vec3 position;
    glm::vec2 uv;
};

// MAIN //

class MeshType
{
    public:

        MeshType(std::vector<Vertex_Data_Type> vertices, std::vector<unsigned int> indices);
        ~MeshType();

        // FUNCTIONS //

        unsigned int get_indices_size()
        {
            return meshtype_indices.size();
        }

        unsigned int get_vao()
        {
            return meshtype_vao;
        }

        unsigned int get_vbo()
        {
            return meshtype_vbo;
        }

        unsigned int get_ebo()
        {
            return meshtype_ebo;
        }
    
    private:

        std::vector<Vertex_Data_Type> meshtype_vertices;
        std::vector<unsigned int> meshtype_indices;

        unsigned int meshtype_vao = 0;
        unsigned int meshtype_vbo = 0;
        unsigned int meshtype_ebo = 0;
};