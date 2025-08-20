#version 460 core
in vec4 FragPos;

uniform vec3 lightPos;
uniform float far_plane;

void main() {
    // Calcular distancia lineal desde la luz
    float lightDistance = length(FragPos.xyz - lightPos);
    
    // Mapear al rango [0, 1]
    lightDistance = lightDistance / far_plane;
    
    // Escribir la profundidad
    gl_FragDepth = lightDistance;
}