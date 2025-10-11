/** 
 * @file lightShader.frag
 * @brief Annotated GLSL shader. Professional comments added without changing logic.
 *
 * @details
 *  - Spaces: object→world→view→clip (vertex), then framebuffer (fragment).
 *  - Matrices are column-major (GL default). Vectors are column vectors.
 *  - Assumes linear color input; apply gamma at the end if your pipeline is sRGB.
 */

#version 330 core

out vec4 colour;

uniform vec3 lightColour;

void main()
{
    colour = vec4(lightColour, 1.0);
}