#version 120

varying vec3 fragPosition;
varying vec3 fragNormal;
varying vec3 worldPosition;

uniform vec3 lightPosition;
uniform vec3 cameraPosition;  // Add this
uniform vec3 lightAmbient;
uniform vec3 lightDiffuse;
uniform vec3 lightSpecular;
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform float materialShininess;

uniform sampler2D rockTexture;
uniform float textureScale;
uniform float bumpScale;

// Sample texture intensity (for bump mapping)
float getTextureIntensity(vec2 uv) {
    vec3 color = texture2D(rockTexture, uv).rgb;
    return (color.r + color.g + color.b) / 3.0;
}

// Compute bumped normal from texture using numerical derivatives
vec3 computeBumpedNormalFromTexture(vec2 uv, vec3 tangent, vec3 bitangent, vec3 normal) {
    float texelSize = 1.0 / 1024.0;
    float scale = bumpScale * 0.1;
    
    float center = getTextureIntensity(uv);
    float right = getTextureIntensity(uv + vec2(texelSize, 0.0));
    float up = getTextureIntensity(uv + vec2(0.0, texelSize));
    
    float dx = (right - center) / texelSize;
    float dy = (up - center) / texelSize;
    
    vec3 perturbation = (tangent * dx + bitangent * dy) * scale;
    vec3 bumpedNormal = normalize(normal - perturbation);
    
    return bumpedNormal;
}

vec3 triplanarMapping(vec3 worldPos, vec3 normal, out vec3 bumpedNormal) {
    vec3 blending = abs(normal);
    blending = normalize(max(blending, 0.00001));
    float b = (blending.x + blending.y + blending.z);
    blending /= vec3(b, b, b);
    
    vec2 xaxis = worldPos.yz * textureScale;
    vec2 yaxis = worldPos.xz * textureScale;
    vec2 zaxis = worldPos.xy * textureScale;
    
    vec3 xColor = texture2D(rockTexture, xaxis).rgb;
    vec3 yColor = texture2D(rockTexture, yaxis).rgb;
    vec3 zColor = texture2D(rockTexture, zaxis).rgb;
    
    // Compute bumped normals for each projection
    vec3 xTangent = vec3(0, 0, 1);
    vec3 xBitangent = vec3(0, 1, 0);
    vec3 xBumped = computeBumpedNormalFromTexture(xaxis, xTangent, xBitangent, vec3(1, 0, 0));
   
    vec3 yTangent = vec3(1, 0, 0);
    vec3 yBitangent = vec3(0, 0, 1);
    vec3 yBumped = computeBumpedNormalFromTexture(yaxis, yTangent, yBitangent, vec3(0, 1, 0));
    
    vec3 zTangent = vec3(1, 0, 0);
    vec3 zBitangent = vec3(0, 1, 0);
    vec3 zBumped = computeBumpedNormalFromTexture(zaxis, zTangent, zBitangent, vec3(0, 0, 1));
    
    bumpedNormal = normalize(xBumped * blending.x + yBumped * blending.y + zBumped * blending.z);
    
    return xColor * blending.x + yColor * blending.y + zColor * blending.z;
}

void main() {
    vec3 N = normalize(fragNormal);
    
    vec3 bumpedN;
    vec3 texColor = triplanarMapping(worldPosition, N, bumpedN);
    
    vec3 L = normalize(lightPosition - fragPosition);
    vec3 V = normalize(cameraPosition - fragPosition);
    
    // === MACRO LIGHTING (terrain shape) ===
    vec3 R_macro = reflect(-L, N);
    
    vec3 ambient = lightAmbient * materialAmbient * texColor;
    
    float macroDiffuse = max(dot(N, L), 0.0);
    macroDiffuse = pow(macroDiffuse, 0.7);
    vec3 macroLight = lightDiffuse * materialDiffuse * texColor * macroDiffuse;
    
    float macroSpecular = 0.0;
    if (macroDiffuse > 0.0) {
        macroSpecular = pow(max(dot(R_macro, V), 0.0), materialShininess);
    }
    vec3 macroSpec = lightSpecular * materialSpecular * macroSpecular * 0.3;
    
    // === MICRO LIGHTING (bump detail) ===
    vec3 R_micro = reflect(-L, bumpedN);
    
    float microDiffuse = max(dot(bumpedN, L), 0.0);
    float microSpecular = 0.0;
    if (microDiffuse > 0.0) {
        microSpecular = pow(max(dot(R_micro, V), 0.0), materialShininess * 2.0);  // Sharper highlights
    }
    
    // Bump contribution (modulates the base lighting)
    float bumpStrength = 0.3;  // Adjust 0.1-0.5 for bump visibility
    float bumpModulation = mix(1.0, microDiffuse * 1.5, bumpStrength);
    
    // Combine: macro lighting modulated by bump detail
    vec3 finalDiffuse = macroLight * bumpModulation;
    vec3 finalSpecular = macroSpec + microSpecular * lightSpecular * materialSpecular * 0.2;
    
    gl_FragColor = vec4(ambient + finalDiffuse + finalSpecular, 1.0);
}