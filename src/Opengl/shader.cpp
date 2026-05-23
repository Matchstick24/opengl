// INCLUDES //

#include "shader.h"

// MAIN //

Shader::Shader(const char* vs_file_path, const char* fs_file_path)
{
    // VS //

    std::ifstream vs_File(vs_file_path);

    if (!vs_File.is_open()) {
        std::cerr << "Failed To Open VS Shader File: " << vs_file_path << std::endl;
        return;
    }

    vs_data << vs_File.rdbuf();

    // FS //

    std::ifstream fs_File(fs_file_path);

    if (!fs_File.is_open()) {
        std::cerr << "Failed To Open FS Shader File: " << fs_file_path << std::endl;
        return;
    }

    fs_data << fs_File.rdbuf();

    // CLEANUP //

    vs_File.close();
    fs_File.close();

    // Compile //

    Compile();
}

Shader::Shader(const std::string& vs_source, const std::string& fs_source)
{
    vs_data << vs_source;
    fs_data << fs_source;

    Compile();
}

Shader::~Shader()
{
    glDeleteProgram(id);
}

// Functions //

void Shader::Use()
{
    glUseProgram(id);
}

void Shader::Compile()
{
    std::string vs_str = vs_data.str();
    std::string fs_str = fs_data.str();
    const char* vertSource = vs_str.c_str();
    const char* fragSource = fs_str.c_str();

    // Vertex shader //

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertSource, nullptr);
    glCompileShader(vertexShader);

    GLint success;
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
        std::cerr << "Vertex shader compilation failed:\n" << infoLog << std::endl;
    }

    // Fragment shader //

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragSource, nullptr);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
        std::cerr << "Fragment shader compilation failed:\n" << infoLog << std::endl;
    }

    // Shader program // 
    
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader program linking failed:\n" << infoLog << std::endl;
    }

    // Cleanup
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    id = shaderProgram;
}

// UNIFORMS // 

void Shader::Set_UniformMat4(const char* name, glm::mat4 value)
{
    GLint loc = glGetUniformLocation(id, name);
    if (loc == -1) {
        std::cerr << "Warning: uniform '" << name << "' not found or unused in shader.\n";
        return;
    }
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::Set_UniformFloat4(const char* name, glm::vec4 value)
{
    glUniform4f(
        glGetUniformLocation(id, name), 
        value.x,
        value.y,
        value.z,
        value.w
    );
}

void Shader::Set_UniformFloat3(const char* name, glm::vec3 value)
{
    glUniform3f(
        glGetUniformLocation(id, name), 
        value.x,
        value.y,
        value.z
    );
}

void Shader::Set_UniformFloat2(const char* name, glm::vec2 value)
{
    glUniform2f(
        glGetUniformLocation(id, name), 
        value.x,
        value.y
    );
}

void Shader::Set_UniformFloat1(const char* name, float value)
{
    glUniform1f(
        glGetUniformLocation(id, name), 
        value
    );
}

void Shader::Set_UniformInt1(const char* name, int value)
{
    glUniform1i(
        glGetUniformLocation(id, name), 
        value
    );
}