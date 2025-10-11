/** 
 * @file lightShader.vert
 * @brief Annotated GLSL shader. Professional comments added without changing logic.
 *
 * @details
 *  - Spaces: object→world→view→clip (vertex), then framebuffer (fragment).
 *  - Matrices are column-major (GL default). Vectors are column vectors.
 *  - Assumes linear color input; apply gamma at the end if your pipeline is sRGB.
 */

#version 330 core

layout (location = 0) in vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(pos, 1.0);
}