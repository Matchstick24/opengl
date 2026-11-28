#include "render_group.h"
#include <iostream>

// PUBLIC //

Render_Group::Render_Group(Mesh_Data &mesh_data) : indices_count(mesh_data.indices.size())
{
    glCreateVertexArrays(1, &vao);

    glCreateBuffers(1, &vbo);
    glNamedBufferStorage(
        vbo,
        mesh_data.vertices.size() * sizeof(Vertex_Data),
        mesh_data.vertices.data(),
        0 // static //
    );

    glCreateBuffers(1, &ebo);
    glNamedBufferStorage(
        ebo,
        mesh_data.indices.size() * sizeof(uint32_t),
        mesh_data.indices.data(),
        0
    );

    glVertexArrayVertexBuffer(
        vao,
        0,          // binding index
        vbo,
        0,          // offset
        sizeof(Vertex_Data)
    );

    glVertexArrayElementBuffer(vao, ebo);

    glEnableVertexArrayAttrib(vao, 0); // position //
    glEnableVertexArrayAttrib(vao, 1); // uv //

    // LOOK AT BOTTOM OF FILE FOR EXAMPLE //

    glVertexArrayAttribFormat(
        vao,
        0,                      // attribute index
        3,                      // data size
        GL_FLOAT,
        GL_FALSE,
        offsetof(Vertex_Data, position)
    );

    glVertexArrayAttribBinding(vao, 0, 0);

    glVertexArrayAttribFormat(
        vao,
        1,                                  // attribute index
        2,                                  // data size
        GL_FLOAT,
        GL_FALSE,
        offsetof(Vertex_Data, uv)
    );

    glVertexArrayAttribBinding(vao, 1, 0);  // attribute 1 also uses binding 0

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

Render_Group::~Render_Group()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);

    if (ssbo != 0)
    {
        glUnmapNamedBuffer(ssbo);
        glDeleteBuffers(1, &ssbo);
    }
}

void Render_Group::draw()
{
    glBindVertexArray(vao);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo); // binding point 0 //

    /* Example in shader :
    
        layout(std430, binding = 0) buffer InstanceBuffer 
        {
            InstanceData instances[];
        };
    
    */

    //std::printf("%i, %i\n", instance_data.size(), 23);

    glDrawElementsInstanced(
        GL_TRIANGLES,
        indices_count,
        GL_UNSIGNED_INT,
        0,
        instance_data.size()
    );
}

void Render_Group::change_instances_vector(std::vector<Instance_Data> &new_instance_data)
{
    instance_data.clear();
    instance_data = new_instance_data;

    if (ssbo != 0)
    {
        glUnmapNamedBuffer(ssbo);
        glDeleteBuffers(1, &ssbo);
    }

    glCreateBuffers(1, &ssbo);

    std::printf("%i", sizeof(Instance_Data));

    glNamedBufferStorage(
        ssbo,
        instance_data.size() * sizeof(Instance_Data),
        (const void*) instance_data.data(),
        GL_MAP_WRITE_BIT |
        GL_MAP_PERSISTENT_BIT |
        GL_MAP_COHERENT_BIT
    );
}

// PRIVATE //