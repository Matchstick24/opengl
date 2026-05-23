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
#include "Render/mesh_type.h"
#include "Render/mesh_render.h"
#include "Render/mesh_import.h"
#include "Render/raycast.h"
#include "Utils/ECS/ecs.h"

#include "Render/camera.h"

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow *window);

const unsigned int SCR_WIDTH = 900;
const unsigned int SCR_HEIGHT = 900;
const char* APP_NAME = "Deferred Renderer";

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

    DEBUG_RENDER debug_render;
    Camera camera(get_perspective(SCR_WIDTH, SCR_HEIGHT),  window);

    /*

    std::vector<Vertex_Data_Type> cube_vertices =
    {
        {glm::vec3(-0.5f, -0.5f, -0.5f)}, // 0
        {glm::vec3( 0.5f, -0.5f, -0.5f)}, // 1
        {glm::vec3( 0.5f,  0.5f, -0.5f)}, // 2
        {glm::vec3(-0.5f,  0.5f, -0.5f)}, // 3
        {glm::vec3(-0.5f, -0.5f,  0.5f)}, // 4
        {glm::vec3( 0.5f, -0.5f,  0.5f)}, // 5
        {glm::vec3( 0.5f,  0.5f,  0.5f)}, // 6
        {glm::vec3(-0.5f,  0.5f,  0.5f)}  // 7
    };

    std::vector<unsigned int> cube_indices = 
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

    */
   
    ECS::Manager manager;
   
    Shader fill_shader("Resources/Shaders/fill_shader.vs", "Resources/Shaders/fill_shader.fs");
   
    Mesh_Import::MeshData mesh_data;
    Mesh_Import::SetMeshData("Resources/Models/Monkey.obj", mesh_data);
   
    MeshType meshtype_cube(mesh_data.vertices, mesh_data.indices);
    MeshRenderer cube_renderer(meshtype_cube.get_vao(), meshtype_cube.get_indices_size(), &meshtype_cube);
    
    for (float x = 0.0f; x < 200.0f; x += 3.0f)
    {
        for (float z = 0.0f; z < 200.0f; z += 3.0f)
        {
            glm::mat4 transform = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.0f, z));
            
            TransformComponent transform_comp = {.transform = transform};
            ColourComponent colour_comp = {.colour = glm::vec4(1.0f, 1.0f, 0.5f, 1.0f)};
            RenderMeshComponent render_mesh_comp = {.mesh_type = &meshtype_cube};
            
            manager.createEntity(transform_comp, colour_comp, render_mesh_comp);
        }
    }
    
    // raycast //
    
    Raycast::Mesh_Type mesh_bvh;
    mesh_bvh.make_from_meshdata(mesh_data.vertices, mesh_data.indices);
    mesh_bvh.bvh.build();
    
    Raycast::Scene_BVH scene_bvh;

    manager.each<RenderMeshComponent, TransformComponent, ColourComponent>([&]
    (   ECS::EntityID entity,
        RenderMeshComponent& render_mesh_comp,
        TransformComponent& transform_comp,
        ColourComponent& colour_comp
    ){
        Raycast::Instance object;
        object.mesh = &mesh_bvh;
        object.set_transform(transform_comp.transform);
        
        scene_bvh.instances.push_back(object);
    });
        
    scene_bvh.build();
   
    // LOOP //
   
    float i = 0.01f;
    double last = glfwGetTime();
    double debounce_hit = 0.0f;
    
    // glm::vec3 start_pos = glm::vec3(0.0f, 0.0f, 0.0f);
    // glm::vec3 end_pos = glm::vec3(1.0f, 1.0f, 1.0f);
    
    // glm::vec3 hit_position = glm::vec3(-1000.0f);
    // glm::vec3 hit_from_position = glm::vec3(-1000.0f);
    
    // emhash8::HashMap<INSTANCE_ID::id_type, bool> coloured_hits;

    struct HIT_INFO
    {
        glm::vec3 hit_point;
        glm::vec3 hit_from;
    };
    
    
    std::vector<HIT_INFO> hits;

    while (!glfwWindowShouldClose(window))
    {    
        // OPENGL //

        processInput(window);
        
        // Delta Time //
        
        double now = glfwGetTime();
        float dt = (double)(now - last);
        last = now;

        debounce_hit += dt;

        if ((glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) and (debounce_hit > 0.005f))
        {
            debounce_hit = 0.0f;

            Raycast::Ray ray;

            ray.origin = camera.Position;
            ray.dir    = Math::GetForwardVector(camera.Transform);

            Raycast::Hit hit;

            if (scene_bvh.intersect(ray, hit, true)) 
            {
                glm::vec3 hit_point = ray.origin + (ray.dir * hit.t);
                hits.push_back({hit_point, ray.origin});
            }
        }

        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        {
            hits.clear();
        }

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
        
        cube_renderer.Update_All_Instances(manager);
        cube_renderer.Draw();
        
        manager.each<RenderMeshComponent, TransformComponent, ColourComponent>([&]
        (   ECS::EntityID entity,
            RenderMeshComponent& render_mesh_comp,
            TransformComponent& transform_comp,
            ColourComponent& colour_comp
        ){
            if (render_mesh_comp.mesh_type != cube_renderer.mesh_type_ptr)
            {
                return;
            }

            glm::vec3 position = Math::GetPosition(transform_comp.transform);

            colour_comp.colour = (glm::vec4(0.6f, 0.2f, 0.1f, 1.0f) * (float)sin(last)) + glm::vec4(0.2f, 0.3f, 0.3f, 1.0f);
            transform_comp.transform = glm::translate(glm::mat4(1.0f), glm::vec3(position.x, sin(last + position.x * 2.0f) * 1.5f, position.z));
            
        });

        for (HIT_INFO& hit : hits)
        {
            glm::mat4 transform = glm::translate(glm::mat4(1.0f), hit.hit_point);
            transform = glm::scale(transform, glm::vec3(0.2f));

            debug_render.DrawSphere(transform, camera.View, camera.Projection, glm::vec3(0.839, 0.18, 0.902), false);
            debug_render.DrawArrow(hit.hit_from, hit.hit_point, camera.View, camera.Projection, glm::vec3(0.478, 0.69, 0.859), false);
        }
        
        // for (Instance_Data& instance : instances)
        // {
        //     glm::vec3 position = Math::GetPosition(instance.transform);
            
        //     if (coloured_hits.find(instance.id) != coloured_hits.end()) // valid //
        //     {
        //         instance.colour = (glm::vec4(0.3f, 0.5f, 0.6f, 1.0f) * (float)sin(last * 2.0f)) + glm::vec4(0.2f, 0.3f, 0.3f, 1.0f);
        //     } else 
        //     {
        //         instance.colour = (glm::vec4(0.6f, 0.2f, 0.1f, 1.0f) * (float)sin(last)) + glm::vec4(0.2f, 0.3f, 0.3f, 1.0f);
        //     }

        //     instance.transform = glm::translate(glm::mat4(1.0f), glm::vec3(position.x, sin(last + position.x * 2.0f) * 1.5f, position.z));
            
        //     glm::vec3 new_position = Math::GetPosition(instance.transform);
        //     float length = glm::length(new_position - position);
        //     glm::vec3 dir = glm::normalize(new_position - position);

            
        //     //debug_render.DrawArrow(position, position + (dir * length * 120.0f), camera.View, camera.Projection, glm::vec3(position.x / 100.0f, position.y / 100.0f, position.z / 100.0f), false);
        // }
        
        // for (size_t i = 0; i < instances.size(); i++)
        // {
        //     scene_bvh.instances[i].set_transform(instances[i].transform);
        // }

        // scene_bvh.build();

        // if ((glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) or (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS))
        // {
        //     Raycast::Ray ray;

        //     ray.origin = camera.Position;
        //     ray.dir    = Math::GetForwardVector(camera.Transform);

        //     Raycast::Hit hit;

        //     if (scene_bvh.intersect(ray, hit, true)) 
        //     {
        //         glm::vec3 hit_point = ray.origin + (ray.dir * hit.t);
                
        //         hit_position = hit_point;
        //         hit_from_position = ray.origin;

        //         INSTANCE_ID::id_type id = scene_bvh.instances[hit.instance_index].id;

        //         auto it = coloured_hits.find(id);

        //         if (it == coloured_hits.end())
        //         {
        //             coloured_hits[id] = true;
        //         } 
        //     }
        // }

        // if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        // {
        //     coloured_hits.clear();
        // }

        // glm::mat4 transform = glm::translate(glm::mat4(1.0f), hit_position);
        // float distance = glm::length(hit_position - hit_from_position);

        // transform = glm::scale(transform, glm::min(glm::vec3(20.0f, 20.0f, 20.0f), glm::vec3(0.02, 0.02, 0.02) * distance));

        // debug_render.DrawSphere(transform, camera.View, camera.Projection, glm::vec3(1.0f, 0.2, 0.9f), false);
        // debug_render.DrawArrow(hit_from_position, hit_position, camera.View, camera.Projection, glm::vec3(0.7f, 0.2, 0.8f), false);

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