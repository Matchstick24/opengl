// INCLUDES //

#include "mesh_type.h"

// MAIN //

MeshType::MeshType(std::vector<Vertex_Data_Type> vertices, 
                std::vector<unsigned int> indices ) 
                : meshtype_vertices(std::move(vertices)), 
                  meshtype_indices(std::move(indices))
{

    // the meshtype _vertices and _indices are useless for now as they are only used here, but keep them for now //

    glCreateVertexArrays(1, &meshtype_vao);

    glCreateBuffers(1, &meshtype_vbo);
    glNamedBufferStorage(
        meshtype_vbo,
        meshtype_vertices.size() * sizeof(Vertex_Data_Type),
        meshtype_vertices.data(),
        0 // static //
    );

    glCreateBuffers(1, &meshtype_ebo);
    glNamedBufferStorage(
        meshtype_ebo,
        meshtype_indices.size() * sizeof(unsigned int),
        meshtype_indices.data(),
        0
    );

    glVertexArrayVertexBuffer(
        meshtype_vao,
        0,          // binding index
        meshtype_vbo,
        0,          // offset
        sizeof(Vertex_Data_Type)
    );

    glVertexArrayElementBuffer(meshtype_vao, meshtype_ebo);

    glEnableVertexArrayAttrib(meshtype_vao, 0); // position //
    //glEnableVertexArrayAttrib(meshtype_vao, 1); // uv //

    // LOOK AT BOTTOM OF FILE FOR EXAMPLE //

    glVertexArrayAttribFormat(
        meshtype_vao,
        0,                      // attribute index
        3,                      // data size
        GL_FLOAT,
        GL_FALSE,
        offsetof(Vertex_Data_Type, position)
    );
    glVertexArrayAttribBinding(meshtype_vao, 0, 0);

    // glVertexArrayAttribFormat(
    //     meshtype_vao,
    //     1,                                  // attribute index
    //     3,                                  // data size
    //     GL_FLOAT,
    //     GL_FALSE,
    //     offsetof(Vertex_Data_Type, uv)
    // );
    // glVertexArrayAttribBinding(meshtype_vao, 1, 0);  // attribute 1 also uses binding 0

    /* EXAMPLE FOR ADDING ATTRIBUTES(position, normal, etc):

        // --- Enable attributes ---
        glEnableVertexArrayAttrib(vao, 0); // position
        glEnableVertexArrayAttrib(vao, 1); // normal

        // --- Attribute 0: position ---
        glVertexArrayAttribFormat(
            vao,
            0,                                  // attribute index
            3,                                  // vec3
            GL_FLOAT,
            GL_FALSE,
            offsetof(Vertex_Data_Type, position)
        );
        glVertexArrayAttribBinding(vao, 0, 0);  // attribute 0 uses binding 0

        // --- Attribute 1: normal ---
        glVertexArrayAttribFormat(
            vao,
            1,                                  // attribute index
            3,                                  // vec3
            GL_FLOAT,
            GL_FALSE,
            offsetof(Vertex_Data_Type, normal)
        );
        glVertexArrayAttribBinding(vao, 1, 0);  // attribute 1 also uses binding 0

    */

}

MeshType::~MeshType()
{
    glDeleteVertexArrays(1, &meshtype_vao);
    glDeleteBuffers(1, &meshtype_vbo);
    glDeleteBuffers(1, &meshtype_ebo);
}
