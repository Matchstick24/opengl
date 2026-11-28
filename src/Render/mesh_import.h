#pragma once

// INCLUDES //

#include <iostream>
#include "Opengl/tiny_obj_loader.h"
#include <cstdint>
#include "Utils/math.h"

// STRUCTS //

struct Vertex_Data
{
    glm::vec3 position;
    glm::vec2 uv; 
};

struct Mesh_Data
{
    std::vector<Vertex_Data> vertices;
    std::vector<uint32_t> indices;
};

// MAIN //

namespace Mesh_Import
{

// FUNCTIONS //

void set_mesh_data(const char* file, Mesh_Data& mesh_data);

}