#pragma once 

// INCLUDES //

#include "Opengl/shader.h"
#include "Utils/math.h"

// MAIN //

class DEBUG_RENDER
{
    public:

        DEBUG_RENDER();     
        ~DEBUG_RENDER();    

        void DrawCube(const glm::mat4& transform, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, const float line_width, bool fill = false);
        void DrawSphere(const glm::mat4& transform, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, bool wireframe_mode);
        void DrawArrow(const glm::vec3& start_pos, const glm::vec3& end_pos, const glm::mat4& view, const glm::mat4& projection, const glm::vec3& colour, bool wireframe_mode);

        // VARIABLES //

        Shader debug_edge_shader; 
        Shader debug_fill_shader; 

    private:

        // FUNCTIONS //

        void GenerateCube();
        void GenerateSphere();
        void GenerateArrow();

        // VARIABLES //

        unsigned int cube_VAO = 0;
        unsigned int cube_VBO = 0;
        unsigned int cube_EBO = 0;
        
        unsigned int sphere_VAO = 0;
        unsigned int sphere_VBO = 0;
        unsigned int sphere_EBO = 0;
        unsigned int sphere_indices = 0;

        unsigned int arrow_shaft_VAO = 0;
        unsigned int arrow_shaft_VBO = 0;
        unsigned int arrow_tip_VAO = 0;
        unsigned int arrow_tip_VBO = 0;
};
