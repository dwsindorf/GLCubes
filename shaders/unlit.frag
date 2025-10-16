#version 120

varying vec3 worldPosition;

uniform sampler2D rockTexture;
uniform float textureScale;

void main() {
    vec3 normal = vec3(0, 1, 0);  // Dummy normal for blending
    
    vec3 blending = vec3(0.0, 1.0, 0.0);  // Just use Y projection for flat plane
    
    // Sample texture from XZ plane (top-down view)
    vec2 uv = worldPosition.xz * textureScale;
    vec3 color = texture2D(rockTexture, uv).rgb;
    
    gl_FragColor = vec4(color, 1.0);
}