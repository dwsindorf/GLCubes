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

//#ifdef __DARWIN__
//    #include <OpenGL/gl.h>
//    #include <OpenGL/glu.h>
//#else
//    #include <GL/gl.h>
//    #include <GL/glu.h>
//#endif
//
//#ifdef _WIN32
//#include <windows.h>
//#include <GL/gl.h>
//#include <GL/glext.h>

// Declare shader function pointers as extern (defined in MarchingCubesApp.cpp)
//extern PFNGLCREATESHADERPROC glCreateShader;
//extern PFNGLDELETESHADERPROC glDeleteShader;
//extern PFNGLSHADERSOURCEPROC glShaderSource;
//extern PFNGLCOMPILESHADERPROC glCompileShader;
//extern PFNGLGETSHADERIVPROC glGetShaderiv;
//extern PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
//extern PFNGLCREATEPROGRAMPROC glCreateProgram;
//extern PFNGLDELETEPROGRAMPROC glDeleteProgram;
//extern PFNGLATTACHSHADERPROC glAttachShader;
//extern PFNGLLINKPROGRAMPROC glLinkProgram;
//extern PFNGLGETPROGRAMIVPROC glGetProgramiv;
//extern PFNGLGETPROGRAMINFOLOGPROC glGetProgramInfoLog;
//extern PFNGLUSEPROGRAMPROC glUseProgram;
//extern PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
//extern PFNGLGETATTRIBLOCATIONPROC glGetAttribLocation;
//extern PFNGLUNIFORM1FPROC glUniform1f;
//extern PFNGLUNIFORM1IPROC glUniform1i;
//extern PFNGLUNIFORM3FVPROC glUniform3fv;
//extern PFNGLUNIFORMMATRIX3FVPROC glUniformMatrix3fv;
//extern PFNGLUNIFORMMATRIX4FVPROC glUniformMatrix4fv;
//extern PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray;
//extern PFNGLDISABLEVERTEXATTRIBARRAYPROC glDisableVertexAttribArray;
//extern PFNGLVERTEXATTRIBPOINTERPROC glVertexAttribPointer;
//
//void initShaderExtensions();


// Add this before GLCanvas class definition
class ShaderProgram {
private:
    GLuint programID;
    GLuint vertexShaderID;
    GLuint fragmentShaderID;
    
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
    
    GLuint getProgramID() const { return programID; }
};



#endif /* SRC_GLSHADERS_H_ */
