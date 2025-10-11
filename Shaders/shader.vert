/** 
 * @file shader.vert
 * @brief Annotated GLSL shader. Professional comments added without changing logic.
 *
 * @details
 *  - Spaces: object→world→view→clip (vertex), then framebuffer (fragment).
 *  - Matrices are column-major (GL default). Vectors are column vectors.
 *  - Assumes linear color input; apply gamma at the end if your pipeline is sRGB.
 */

#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
