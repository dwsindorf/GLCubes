/*
 * GLShaders.h
 *
 *  Created on: Oct 7, 2025
 *      Author: deans
 */

#ifndef SRC_GLSHADERS_H_
#define SRC_GLSHADERS_H_

#include <iostream>
#include <string>

#include <string>
#include <iostream>

// CRITICAL: Include GLEW first, before any other GL headers!
#ifdef _WIN32
#define GLEW_STATIC
#include <GL/glew.h>
#include <windows.h>
#endif

#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif
#include <map>

class ComputeShader {
private:
    GLuint program;
    GLuint computeShader;
    
public:
    ComputeShader();
    ~ComputeShader();
    
    bool loadFromFile(const std::string& computePath);
    void use();
    void unuse();
    void setUniform(const std::string& name, float value);
    void setUniform(const std::string& name, int value);
    void setUniform(const std::string& name, const float* value, int count);
    void dispatch(int x, int y, int z);
    GLuint getProgram() const { return program; }
};

// Add this before GLCanvas class definition
class ShaderProgram {
private:
    GLuint programID;
    GLuint vertexShaderID;
    GLuint fragmentShaderID;
    std::map<std::string, GLuint> textures;
    
    std::string loadShaderFile(const std::string& filename);
    GLuint compileShader(const std::string& source, GLenum shaderType);
    
public:
    ShaderProgram();
    ~ShaderProgram();
    
    bool loadFromFiles(const std::string& vertexFile, const std::string& fragmentFile);
    void use();
    void unuse();
    
    GLint getUniformLocation(const std::string& name);
    GLint getAttributeLocation(const std::string& name);
    
    void setUniform(const std::string& name, float value);
    void setUniform(const std::string& name, const float* values, int count);
    void setUniform(const std::string& name, int value);
    
    bool loadTexture(const std::string& name, const std::string& filename);
    void bindTexture(const std::string& name, int textureUnit);
    
    GLuint getProgramID() const { return programID; }
};



#endif /* SRC_GLSHADERS_H_ */
