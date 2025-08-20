#version 460 
layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gAlbedoSpec;

in vec2 TexCoords;
in vec3 FragPos;
in vec3 Normal;

layout(binding = 0) uniform sampler2D texture_diffuse1;
layout(binding = 1) uniform sampler2D texture_specular1;
uniform int has_diffuse_tex;
uniform int has_specular_tex;

void main()
{
    // Guardar posición en espacio mundial
    gPosition = vec4(FragPos, 1.0);
    
    // Guardar datos de normal
    gNormal = vec4(normalize(Normal), 1.0);
    
    // Guardar color difuso (albedo)
    vec4 albedo = texture(texture_diffuse1, TexCoords);
    if (has_diffuse_tex == 1) {
        gAlbedoSpec.rgb = albedo.rgb;
    }else{
        albedo = vec4(1.0, 0.0, 0.5, 1.0); // Color base si no hay textura
    }
    // Guardar datos especulares
    // Si no hay textura especular disponible, usar un valor por defecto
    if(has_specular_tex == 1) 
    {
        gAlbedoSpec.a = texture(texture_specular1,TexCoords).r;
    }else{
        gAlbedoSpec.a = 1.0;
    }

}