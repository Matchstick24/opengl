#pragma once

#include "glad/glad.h"
#include <vector>
#include "Utils/math.h"
#include "mesh_import.h"
#include <cstdint>

// RENDER_GROUP allows you to create a vector of objects with the same mesh, texture, etc and then you can just change the position, it is instanced making it fast. //

struct Instance_Data
{
    glm::mat4 transform = glm::mat4(1.0f);
    glm::vec3 colour = glm::vec3(1.0f);
};

class Render_Group
{
    public:

        Render_Group(Mesh_Data &mesh_data);
        ~Render_Group();

        void draw();
        void change_instances_vector(std::vector<Instance_Data> &new_instance_data); // delete and make a different size instance vector
        
    private:
        
        uint32_t indices_count;
        uint32_t ssbo;
        uint32_t vao;
        uint32_t vbo;
        uint32_t ebo;
        
        std::vector<Instance_Data> instance_data;
        
};
