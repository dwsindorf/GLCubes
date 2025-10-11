#version 120

// Vertex attributes
attribute vec3 position;
attribute vec3 normal;

// Uniforms
uniform mat4 modelViewMatrix;
uniform mat4 projectionMatrix;

// Outputs to fragment shader
varying vec3 fragPosition;
varying vec3 fragNormal;
varying vec3 worldPosition;

void main() {
    // Keep position in world space too
    fragPosition = position;  // Changed: don't transform to eye space
    
    // Normal in world space
    fragNormal = normal;
    
    // World position for texture projection
    worldPosition = position;
    
    // Only transform to eye space for final projection
    vec4 eyePosition = modelViewMatrix * vec4(position, 1.0);
    gl_Position = projectionMatrix * eyePosition;
}