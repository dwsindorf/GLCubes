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

#ifdef _WIN32
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#ifdef __DARWIN__
    #include <OpenGL/gl.h>
    #include <OpenGL/glu.h>
#else
    #include <GL/gl.h>
    #include <GL/glu.h>
#endif

#include <map>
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
