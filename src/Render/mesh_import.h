#pragma once

// INCLUDES //

#include <iostream>

#include "mesh_type.h"
#include "Opengl/tiny_obj_loader.h"

// MAIN //

namespace Mesh_Import
{

// STRUCTS //

struct MeshData
{
    std::vector<Vertex_Data_Type> vertices;
    std::vector<unsigned int> indices;
};

// FUNCTIONS //

void SetMeshData(const char* file, MeshData& mesh_data);

}