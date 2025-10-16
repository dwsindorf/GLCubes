#include "GLShaders.h"
#include <fstream>
#include <sstream>
#include <iostream>

//************************************************************
// ShaderProgram Implementation
//************************************************************

extern GLuint LoadTextureFromFile(const std::string& filename);

ShaderProgram::ShaderProgram() 
    : programID(0), vertexShaderID(0), fragmentShaderID(0) {}

ShaderProgram::~ShaderProgram() {
    if (vertexShaderID) glDeleteShader(vertexShaderID);
    if (fragmentShaderID) glDeleteShader(fragmentShaderID);
    if (programID) glDeleteProgram(programID);
}

std::string ShaderProgram::loadShaderFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open shader file: " << filename << std::endl;
        return "";
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    return content;
}

GLuint ShaderProgram::compileShader(const std::string& source, GLenum shaderType) {
    GLuint shader = glCreateShader(shaderType);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);
    
    // Check compilation status
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cerr << "Shader compilation failed:\n" << infoLog << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    
    return shader;
}

bool ShaderProgram::loadFromFiles(const std::string& vertexFile, 
                                   const std::string& fragmentFile) {
    // Load shader sources
    std::string vertexSource = loadShaderFile(vertexFile);
    std::string fragmentSource = loadShaderFile(fragmentFile);
    
    if (vertexSource.empty() || fragmentSource.empty()) {
        return false;
    }
    
    // Compile shaders
    vertexShaderID = compileShader(vertexSource, GL_VERTEX_SHADER);
    fragmentShaderID = compileShader(fragmentSource, GL_FRAGMENT_SHADER);
    
    if (!vertexShaderID || !fragmentShaderID) {
        return false;
    }
    
    // Create program and link
    programID = glCreateProgram();
    glAttachShader(programID, vertexShaderID);
    glAttachShader(programID, fragmentShaderID);
    glLinkProgram(programID);
    
    // Check linking status
    GLint success;
    glGetProgramiv(programID, GL_LINK_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetProgramInfoLog(programID, 512, NULL, infoLog);
        std::cerr << "Shader linking failed:\n" << infoLog << std::endl;
        return false;
    }
    
    std::cout << "Shaders compiled and linked successfully!" << std::endl;
    return true;
}

void ShaderProgram::use() {
    glUseProgram(programID);
}

void ShaderProgram::unuse() {
    glUseProgram(0);
}

GLint ShaderProgram::getUniformLocation(const std::string& name) {
    return glGetUniformLocation(programID, name.c_str());
}

GLint ShaderProgram::getAttributeLocation(const std::string& name) {
    return glGetAttribLocation(programID, name.c_str());
}

void ShaderProgram::setUniform(const std::string& name, float value) {
    glUniform1f(getUniformLocation(name), value);
}

void ShaderProgram::setUniform(const std::string& name, const float* values, int count) {
    GLint loc = getUniformLocation(name);
    if (count == 3) {
        glUniform3fv(loc, 1, values);
    } else if (count == 16) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, values);
    } else if (count == 9) {
        glUniformMatrix3fv(loc, 1, GL_FALSE, values);
    }
}

void ShaderProgram::setUniform(const std::string& name, int value) {
    glUniform1i(getUniformLocation(name), value);
}

bool ShaderProgram::loadTexture(const std::string& name, const std::string& filename) {
    GLuint texID = LoadTextureFromFile(filename);
    if (texID == 0) {
        return false;
    }
    textures[name] = texID;
    return true;
}

void ShaderProgram::bindTexture(const std::string& name, int textureUnit) {
    auto it = textures.find(name);
    if (it != textures.end()) {
        glActiveTexture(GL_TEXTURE0 + textureUnit);
        glBindTexture(GL_TEXTURE_2D, it->second);
    }
}

ComputeShader::ComputeShader() : program(0), computeShader(0) {}

ComputeShader::~ComputeShader() {
    if (computeShader) glDeleteShader(computeShader);
    if (program) glDeleteProgram(program);
}

bool ComputeShader::loadFromFile(const std::string& computePath) {
    std::ifstream file(computePath);
    if (!file.is_open()) {
        std::cerr << "Failed to open compute shader: " << computePath << std::endl;
        return false;
    }
    
    std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const char* src = source.c_str();
    
    computeShader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(computeShader, 1, &src, nullptr);
    glCompileShader(computeShader);
    
    GLint success;
    glGetShaderiv(computeShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(computeShader, 512, nullptr, log);
        std::cerr << "Compute shader compilation failed:\n" << log << std::endl;
        return false;
    }
    
    program = glCreateProgram();
    glAttachShader(program, computeShader);
    glLinkProgram(program);
    
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, 512, nullptr, log);
        std::cerr << "Compute program linking failed:\n" << log << std::endl;
        return false;
    }
    
    std::cout << "Compute shader loaded successfully!" << std::endl;
    return true;
}

void ComputeShader::use() {
    glUseProgram(program);
}

void ComputeShader::unuse() {
    glUseProgram(0);
}

void ComputeShader::setUniform(const std::string& name, float value) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc >= 0) glUniform1f(loc, value);
}

void ComputeShader::setUniform(const std::string& name, int value) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc >= 0) glUniform1i(loc, value);
}

void ComputeShader::setUniform(const std::string& name, const float* value, int count) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc >= 0) {
        if (count == 3) glUniform3fv(loc, 1, value);
        else if (count == 16) glUniformMatrix4fv(loc, 1, GL_FALSE, value);
    }
}

void ComputeShader::dispatch(int x, int y, int z) {
	 glDispatchCompute(x, y, z);
	 glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

}

