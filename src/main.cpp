#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <string>
#include <fstream>
#include <time.h>

#include "Utils/math.h"

#include "Opengl/shader.h"
#include "Render/debug.h"
#include "Render/mesh_import.h"
#include "Render/render_group.h"
#include "Render/camera.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

const unsigned int SCR_WIDTH = 900;
const unsigned int SCR_HEIGHT = 900;
const char* APP_NAME = "WaveFunctionCollapse";

const glm::mat4 get_perspective(unsigned int width, unsigned int height)
{
    return glm::perspective
    (
        glm::radians(90.0f),        
        (float)width / height, 
        0.1f,                       
        5000.0f       

    );
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, APP_NAME, NULL, NULL);

    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGL())
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Camera camera(get_perspective(SCR_WIDTH, SCR_HEIGHT),  window);
   
    Shader fill_shader("Resources/Shaders/fill_shader.vs", "Resources/Shaders/fill_shader.fs");
   
    Mesh_Data mesh_data;
    Mesh_Import::set_mesh_data("Resources/Models/Monkey.obj", mesh_data);

    std::vector<Instance_Data> instance_data;
    
    for (int i = 0; i < 2; i++)
    {
        glm::mat4 trans = glm::mat4(1.0f);
        trans = glm::translate(trans,  glm::vec3(0.0f, 0.0f, 5.0f + (float)i * 5.0));

        Instance_Data data = 
        {
            .transform = trans,
            .colour = glm::vec3(float(i) * 3.0f, 1.0f, 1.0f) 
        };

        instance_data.push_back(data);
    }

    Render_Group group(mesh_data);
    group.change_instances_vector(instance_data);
    
    // LOOP //
   
    float i = 0.01f;
    double last = glfwGetTime();
    
    while (!glfwWindowShouldClose(window))
    {    
        // OPENGL //

        processInput(window);
        
        // Delta Time //
        
        double now = glfwGetTime();
        float dt = (double)(now - last);
        last = now;

        camera.Step(dt);
        
        // OPENGL //

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glEnable(GL_DEPTH_TEST);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        
        fill_shader.Use();
        
        fill_shader.Set_UniformMat4("view", camera.View);
        fill_shader.Set_UniformMat4("projection", camera.Projection);
        
        group.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
        
    }

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window)
{
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    Camera* camera = (Camera*)glfwGetWindowUserPointer(window);

    if (camera)
    {
        camera->Set_Projection(get_perspective(width, height));
    }

    glViewport(0, 0, width, height);
}