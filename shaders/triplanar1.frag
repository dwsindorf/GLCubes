#version 120

// Inputs from vertex shader
varying vec3 fragPosition;
varying vec3 fragNormal;
varying vec3 worldPosition;

// Uniforms
uniform vec3 lightPosition;
uniform vec3 lightAmbient;
uniform vec3 lightDiffuse;
uniform vec3 lightSpecular;
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform float materialShininess;

uniform sampler2D rockTexture;
uniform float textureScale;  // How many times to tile the texture

vec3 triplanarMapping(vec3 worldPos, vec3 normal) {
    // Take absolute value of normal for blending
    vec3 blending = abs(normal);
    
    // Force blending weights to sum to 1.0
    blending = normalize(max(blending, 0.00001));
    float b = (blending.x + blending.y + blending.z);
    blending /= vec3(b, b, b);
    
    // Texture coordinates for each axis
    vec2 xaxis = worldPos.yz * textureScale;
    vec2 yaxis = worldPos.xz * textureScale;
    vec2 zaxis = worldPos.xy * textureScale;
    
    // Sample texture from each axis
    vec3 xColor = texture2D(rockTexture, xaxis).rgb;
    vec3 yColor = texture2D(rockTexture, yaxis).rgb;
    vec3 zColor = texture2D(rockTexture, zaxis).rgb;
    
    // Blend the results
    return xColor * blending.x + yColor * blending.y + zColor * blending.z;
}

void main() {
    // Normalize the interpolated normal
    vec3 N = normalize(fragNormal);
    
    // Get triplanar mapped texture color
    vec3 texColor = triplanarMapping(worldPosition, N);
    
    // Calculate light direction
    vec3 L = normalize(lightPosition - fragPosition);
    
    // Calculate view direction
    vec3 V = normalize(-fragPosition);
    
    // Calculate reflection direction
    vec3 R = reflect(-L, N);
    
    // Ambient component (modulated by texture)
    vec3 ambient = lightAmbient * materialAmbient * texColor;
    
    // Diffuse component (modulated by texture)
    float diffuseStrength = max(dot(N, L), 0.0);
    vec3 diffuse = lightDiffuse * materialDiffuse * texColor * diffuseStrength;
    
    // Specular component (not modulated by texture for more realism)
    float specularStrength = 0.0;
    if (diffuseStrength > 0.0) {
        specularStrength = pow(max(dot(R, V), 0.0), materialShininess);
    }
    vec3 specular = lightSpecular * materialSpecular * specularStrength * 0.3;  // Reduced for terrain
    
    // Combine all components
    vec3 finalColor = ambient + diffuse + specular;
    
    gl_FragColor = vec4(finalColor, 1.0);
}