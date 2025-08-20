#version 460 
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D gAlbedo;

void main()
{
    vec3 albedo = texture(gAlbedo, TexCoords).rgb;
    FragColor = vec4(albedo, 1.0);
}