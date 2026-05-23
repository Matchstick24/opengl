// INCLUDES //

#include "debug.h"

// SHADERS //

static const char* DebugEdge_VS = R"(
#version 460 core
layout(location = 0) in vec3 aPos;

out vec3 vLocalPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() 
{
    vLocalPos = aPos;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

static const char* DebugEdge_FS = R"(
#version 460 core

in vec3 vLocalPos;
out vec4 FragColor;

uniform vec3 colour;
uniform float line_width;

void main() 
{
    float x = abs(vLocalPos.x);
    float y = abs(vLocalPos.y);
    float z = abs(vLocalPos.z);

    float dx = 0.5 - x;
    float dy = 0.5 - y;
    float dz = 0.5 - z;

    bool edge =
        (dx < line_width && dy < line_width) ||
        (dx < line_width && dz < line_width) ||
        (dy < line_width && dz < line_width);

    if (!edge)
    {
        FragColor = vec4(1.0f, 0.0f, 0.0f, 1.0f);
        discard;
    }

    FragColor = vec4(colour, 1.0f);
}
)";

static const char* DebugFill_VS = R"(
#version 460 core
layout(location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() 
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

static const char* DebugFill_FS = R"(
#version 460 core

out vec4 FragColor;
uniform vec3 colour;

void main() 
{
    FragColor = vec4(colour, 1.0f);
}
)";

// MAIN //

DEBUG_RENDER::DEBUG_RENDER() :   
    debug_edge_shader(std::string(DebugEdge_VS), std::string(DebugEdge_FS)),
    debug_fill_shader(std::string(DebugFill_VS), std::string(DebugFill_FS))
{ 
    GenerateCube();
    GenerateSphere();
    GenerateArrow();
}

void DEBUG_RENDER::DrawCube(const glm::mat4& transform, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, const float line_width, bool fill)
{
    glDisable(GL_CULL_FACE);
    
    if (fill)
    {
        debug_fill_shader.Use();
        
        debug_fill_shader.Set_UniformMat4("view", view);
        debug_fill_shader.Set_UniformMat4("projection", projection);
        debug_fill_shader.Set_UniformMat4("model", transform);
        debug_fill_shader.Set_UniformFloat3("colour", colour);
    } else
    {   
        debug_edge_shader.Use();
    
        debug_edge_shader.Set_UniformMat4("view", view);
        debug_edge_shader.Set_UniformMat4("projection", projection);
        debug_edge_shader.Set_UniformMat4("model", transform);
        debug_edge_shader.Set_UniformFloat3("colour", colour);
        debug_edge_shader.Set_UniformFloat1("line_width", line_width);
    }

    glBindVertexArray(cube_VAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glEnable(GL_CULL_FACE);
}

void DEBUG_RENDER::DrawSphere(const glm::mat4& transform, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, bool wireframe_mode)
{
    if (wireframe_mode)
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    glDisable(GL_CULL_FACE);

    debug_fill_shader.Use();

    debug_fill_shader.Set_UniformMat4("view", view);
    debug_fill_shader.Set_UniformMat4("projection", projection);
    debug_fill_shader.Set_UniformMat4("model", transform);
    debug_fill_shader.Set_UniformFloat3("colour", colour);

    glBindVertexArray(sphere_VAO);
    glDrawElements(GL_TRIANGLES, sphere_indices, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glEnable(GL_CULL_FACE);

    if (wireframe_mode)
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void DEBUG_RENDER::DrawArrow(const glm::vec3& start_pos, const glm::vec3& end_pos, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, bool wireframe_mode)
{
    // SETTINGS //

    constexpr float shaft_width_min = 0.2f;
    constexpr float tip_length_min = 0.5f;
    constexpr float tip_width_min  = 0.5f;
    
    constexpr float shaft_width_max = 0.5f;
    constexpr float tip_length_max = 2.5f;
    constexpr float tip_width_max  = 2.5f;

    constexpr float shaft_width_scale = 0.02f;
    constexpr float tip_length_scale = 0.04f;
    constexpr float tip_width_scale  = 0.04f;

    // MAIN //

    if (wireframe_mode)
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    glDisable(GL_CULL_FACE);
    
    glm::vec3 dir = end_pos - start_pos;
    float length = glm::length(dir);

    if (length < 0.0001f)
        return; 

    glm::vec3 forward = glm::normalize(dir);

    glm::vec3 camera_pos = glm::vec3(glm::inverse(view)[3]);
    glm::vec3 camera_dir = glm::normalize(camera_pos - start_pos);

    glm::vec3 right = glm::normalize(glm::cross(forward, camera_dir));

    if (glm::length(right) < 0.0001f)
        right = glm::normalize(glm::cross(forward, glm::vec3(1,0,0)));

    glm::vec3 up = glm::cross(right, forward);
    glm::mat4 rotation(1.0f);

    rotation[0] = glm::vec4(right,   0.0f);
    rotation[1] = glm::vec4(forward, 0.0f); 
    rotation[2] = glm::vec4(up,      0.0f);

    const float shaft_width = glm::clamp(shaft_width_scale * length, shaft_width_min, shaft_width_max);
    const float tip_width   = glm::clamp(tip_width_scale   * length, tip_width_min,   tip_width_max);
    const float tip_length  = glm::clamp(tip_length_scale  * length, tip_length_min,  tip_length_max);

    glm::mat4 shaft_transform = 
        glm::translate(glm::mat4(1.0f), start_pos + (forward * (length - tip_length) * 0.5f)) *
        rotation * 
        glm::scale(glm::mat4(1.0f), glm::vec3(shaft_width, length - tip_length, 1.0f));

    glm::mat4 tip_transform =
        glm::translate(glm::mat4(1.0f), (end_pos - (tip_length * forward)) + forward * (tip_length * 0.5f)) *
        rotation *
        glm::scale(glm::mat4(1.0f), glm::vec3(tip_width, tip_width, tip_length));

    debug_fill_shader.Use();

    debug_fill_shader.Set_UniformMat4("view", view);
    debug_fill_shader.Set_UniformMat4("projection", projection);
    debug_fill_shader.Set_UniformFloat3("colour", colour);

    debug_fill_shader.Set_UniformMat4("model", shaft_transform);
    glBindVertexArray(arrow_shaft_VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    debug_fill_shader.Set_UniformMat4("model", tip_transform);
    glBindVertexArray(arrow_tip_VAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);

    if (wireframe_mode)
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

DEBUG_RENDER::~DEBUG_RENDER()
{
    glDeleteVertexArrays(1, &cube_VAO);
    glDeleteBuffers(1, &cube_VBO);
    glDeleteBuffers(1, &cube_EBO);

    glDeleteVertexArrays(1, &sphere_VAO);
    glDeleteBuffers(1, &sphere_VBO);
    glDeleteBuffers(1, &sphere_EBO);
}

void DEBUG_RENDER::GenerateCube()
{
    const float vertices[] = 
    {
        -0.5f, -0.5f, -0.5f, // 0
        0.5f, -0.5f, -0.5f,  // 1
        0.5f,  0.5f, -0.5f,  // 2
        -0.5f,  0.5f, -0.5f, // 3
        -0.5f, -0.5f,  0.5f, // 4
        0.5f, -0.5f,  0.5f,  // 5
        0.5f,  0.5f,  0.5f,  // 6
        -0.5f,  0.5f,  0.5f  // 7
    };

    const unsigned int indices[] = 
    {
        // back face (z = -0.5)
        0, 2, 1,
        2, 0, 3,

        // front face (z = +0.5)
        5, 6, 4,
        7, 4, 6,

        // left face (x = -0.5)
        0, 7, 3,
        7, 0, 4,

        // right face (x = +0.5)
        1, 6, 5,
        6, 1, 2,

        // bottom face (y = -0.5)
        1, 5, 0,
        4, 0, 5,

        // top face (y = +0.5)
        3, 6, 2,
        6, 3, 7
    };

    glGenVertexArrays(1, &cube_VAO);
    glGenBuffers(1, &cube_VBO);
    glGenBuffers(1, &cube_EBO);

    glBindVertexArray(cube_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, cube_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cube_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

void DEBUG_RENDER::GenerateSphere()
{
    std::vector<glm::vec3> vertices;
    std::vector<unsigned int> indices;

    int x_segments = 12;
    int y_segments = 12;

    for (int y = 0; y <= y_segments; y++)
    {
        for (int x = 0; x <= x_segments; x++)
        {
            float xSegment = (float)x / x_segments;
            float ySegment = (float)y / y_segments;

            float xPos = cos(xSegment * 2.0f * M_PI) * sin(ySegment * M_PI);
            float yPos = cos(ySegment * M_PI);
            float zPos = sin(xSegment * 2.0f * M_PI) * sin(ySegment * M_PI);

            vertices.push_back(glm::vec3(xPos, yPos, zPos));
        }
    }

    for (int y = 0; y < y_segments; y++)
    {
        for (int x = 0; x < x_segments; x++)
        {
            int i0 = y * (x_segments + 1) + x;
            int i1 = i0 + x_segments + 1;

            indices.push_back(i1);
            indices.push_back(i0);
            indices.push_back(i1 + 1);

            indices.push_back(i1 + 1);
            indices.push_back(i0);
            indices.push_back(i0 + 1);
        }
    }

    sphere_indices = indices.size();

    glGenVertexArrays(1, &sphere_VAO);
    glGenBuffers(1, &sphere_VBO);
    glGenBuffers(1, &sphere_EBO);

    glBindVertexArray(sphere_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, sphere_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec3) * vertices.size(), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphere_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * indices.size(), indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

void DEBUG_RENDER::GenerateArrow()
{
    const float shaft_vertices[] = 
    {
        0.5, -0.5, 0.0,
        0.5, 0.5, 0.0,
        -0.5, 0.5, 0.0,

        -0.5, 0.5, 0.0,
        -0.5, -0.5, 0.0,
        0.5, -0.5, 0.0
    };

    const float tip_vertices[] = 
    {
        0.5, -0.5, 0.0,
        0.0, 0.5, 0.0,
        -0.5, -0.5, 0.0
    };

    // shaft //

    glGenVertexArrays(1, &arrow_shaft_VAO);
    glGenBuffers(1, &arrow_shaft_VBO);

    glBindVertexArray(arrow_shaft_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, arrow_shaft_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 18, shaft_vertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    // tip //

    glGenVertexArrays(1, &arrow_tip_VAO);
    glGenBuffers(1, &arrow_tip_VBO);

    glBindVertexArray(arrow_tip_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, arrow_tip_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 9, tip_vertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}