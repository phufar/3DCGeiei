#version 330 core

in vec2 TexCoord;
in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

uniform sampler2D texture_shade; // adult_shaded.png
uniform vec3 lightPos;
uniform vec3 lightColour;
uniform vec3 viewPos;

void main()
{
    vec3 shade = texture(texture_shade, TexCoord).rgb;

    // คำนวณเฉพาะ diffuse + ambient เบา ๆ
    vec3 N = normalize(Normal);
    vec3 L = normalize(lightPos - FragPos);
    float diff = max(dot(N, L), 0.0);

    vec3 ambient = 0.3 * shade;   // แสงพื้น
    vec3 diffuse = diff * shade;  // แสงตกกระทบโดยตรง

    vec3 color = (ambient + diffuse) * lightColour;

    FragColor = vec4(color, 1.0);
    float fogDensity = 0.25;
    float distance = length(viewPos - FragPos);
    float fogFactor = exp(-pow(distance * fogDensity, 2.0));
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    vec3 fogColor = vec3(0.95, 0.95, 0.98);
    vec3 finalColor = mix(fogColor, vec3(FragColor), fogFactor);
    FragColor = vec4(finalColor, 1.0);

}
