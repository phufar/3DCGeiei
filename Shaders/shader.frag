/** 
 * @file shader.frag
 * @brief Annotated GLSL shader. Professional comments added without changing logic.
 *
 * @details
 *  - Spaces: object→world→view→clip (vertex), then framebuffer (fragment).
 *  - Matrices are column-major (GL default). Vectors are column vectors.
 *  - Assumes linear color input; apply gamma at the end if your pipeline is sRGB.
 */

#version 330 core

in vec4 vCol;
in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

out vec4 colour;

uniform vec3 lightColour;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform sampler2D texture2D;

// ================================
// Default lighting strengths (can be overridden from C++)
// ================================
uniform float ambientStrength = 0.2f;   // tone around
uniform float diffuseStrength = 0.8f;   // diffuse light
uniform float specularStrength = 0.8f;  // reflection light
uniform float rimStrength = 0.3f;      // rim light
uniform float fogStrength = 1.5f;       // fog effect

// ===== Ambient =====
vec3 ambientLight()
{
    vec3 dreamTint = vec3(0.8, 0.85, 1.0); // soft blue-white tint
    return dreamTint * ambientStrength;
}

// ===== Diffuse =====
vec3 diffuseLight()
{
    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 norm = normalize(Normal);
    float diff = max(dot(norm, lightDir), 0.0f);
    vec3 softLight = mix(vec3(1.0, 0.9, 0.8), vec3(0.7, 0.8, 1.0), 0.5);
    return softLight * diff * diffuseStrength;
}

// ===== Specular =====
vec3 specularLight()
{
    float shininess = 32.0f; // softer highlight
    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0f), shininess);
    vec3 glowTone = vec3(1.0, 0.95, 0.85);
    return glowTone * spec * specularStrength;
}

// ===== Rim (halo glow) =====
vec3 rimLight()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    float rim = pow(1.0 - max(dot(viewDir, norm), 0.0), 3.0);
    vec3 rimColor = vec3(0.9, 0.95, 1.0); // soft white-blue edge
    return rimColor * rim * rimStrength;
}

// ===== Fog (dream haze) =====
vec3 fogEffect(vec3 baseColor)
{
    float dist = length(viewPos - FragPos);
    float fogFactor = smoothstep(2.0, 9.0, dist);

    vec3 fogColor = vec3(0.6, 0.7, 0.9); // light blue-white fog
    vec3 blended = mix(baseColor, fogColor, fogFactor * fogStrength);
    return blended;
}

void main()
{
    vec3 texColor = texture(texture2D, TexCoord).rgb;

    vec3 lighting =
        ambientLight() +
        diffuseLight() +
        specularLight() +
        rimLight();

    // Add soft bloom-like effect (simple fake)
    lighting += rimLight() * 0.3;

    vec3 result = texColor * lighting;

    // Fog overlay
    result = fogEffect(result);

    colour = vec4(result, 1.0);
}
