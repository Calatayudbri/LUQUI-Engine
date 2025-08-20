#version 460

out vec4 FragColor;
in vec2 TexCoords;

// G-buffer textures
layout (binding = 0) uniform sampler2D gPosition;
layout (binding = 1) uniform sampler2D gNormal;
layout (binding = 2) uniform sampler2D gAlbedoSpec;
layout(binding = 10)uniform sampler2D shadowMap;
layout(binding = 11)uniform samplerCube shadowCubemap;
uniform vec3 viewPos;

struct Light {
    int type;           // 0 = Directional, 1 = Point, 2 = Spot
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float radius;
    float cutoff;        
    float outerCutoff;   
    
    // Shadow maps
    float farPlane;           
    mat4 lightSpaceMatrix;     
};


uniform Light lights;

uniform float far_plane;

float ShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightPos,vec3 fragPos)
{
 // perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;
    // get closest depth value from light's perspective (using [0,1] range fragPosLight as coords)
    float closestDepth = texture(shadowMap, projCoords.xy).r;
    // get depth of current fragment from light's perspective
    float currentDepth = projCoords.z;
    // calculate bias (based on depth map resolution and slope)
    vec3 normal_ = normalize(normal);
    vec3 lightDir;
    lightDir = normalize(lightPos - fragPos);
    //vec3 lightDir = normalize(dirLight.direction);
    float bias = max(0.05 * (1.0 - dot(normal_, lightDir)), 0.005);
    // check whether current frag pos is in shadow
    // float shadow = currentDepth - bias > closestDepth  ? 1.0 : 0.0;
    // PCF
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - bias > pcfDepth  ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;

    // keep the shadow at 0.0 when outside the far_plane region of the light's frustum.
    if(projCoords.z > 1.0)
        shadow = 0.0;

    return shadow;

}


float DirShadowCalculation(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    float closestDepth = texture(shadowMap, projCoords.xy).r;

    float currentDepth = projCoords.z;

    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.005);

    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            if(currentDepth - bias > pcfDepth)
                shadow += 1.0;
        }
    }
    shadow /= 9.0;

    if(projCoords.z > 1.0)
        shadow = 0.0;

    return shadow;
}



float ShadowCalculationPoint(vec3 fragPos, vec3 normal, vec3 lightPos) 
{
    vec3 fragToLight = fragPos - lightPos;
    
    float currentDepth = length(fragToLight);

    float bias = 0.15;
    float samples = 4.0;
    float offset = 0.1;
    
    float shadow = 0.0;
    for(float x = -offset; x < offset; x += offset / (samples * 0.5)) 
    {
        for(float y = -offset; y < offset; y += offset / (samples * 0.5)) 
        {
            for(float z = -offset; z < offset; z += offset / (samples * 0.5)) 
            {
                float closestDepth = texture(shadowCubemap, fragToLight + vec3(x, y, z)).r;
                closestDepth *= far_plane;  
                shadow += currentDepth - bias > closestDepth ? 1.0 : 0.0;
            }
        }
    }
    
    shadow /= (samples * samples * samples);
    
    if(currentDepth > far_plane)
        shadow = 0.0;
        
    return shadow;
}

vec3 CalculateDirectionalLight(Light light, vec3 fragPos, vec3 normal, vec3 albedo, float specular, vec3 viewDir) {
    // Dirección de la luz (normalizada y negada para que vaya hacia la fuente)
    vec3 lightDir = normalize(-light.direction);
    
    // Cálculo de la componente difusa
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * albedo * light.color;
    
    // Cálculo de sombras
    float shadow = DirShadowCalculation(light.lightSpaceMatrix * vec4(fragPos, 1.0), normal, lightDir);
    
    // Resultado final: iluminación difusa atenuada por sombras
    return (1.0 - shadow) * diffuse * light.intensity;
}


vec3 CalculatePointLight(Light light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo, float specular)
{
    // Calcular la dirección de la luz
    vec3 lightDir = normalize(light.position - fragPos);

    // Calcular la intensidad de la luz basada en el ángulo entre la normal y la dirección de la luz
    float diff = max(dot(normal, lightDir), 0.0); // Producto punto entre la normal y la dirección de la luz
    vec3 diffuse = diff * albedo * light.color;

    // Calcular la reflexión especular
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specularColor = light.color * spec * specular;

    // Calcular la atenuación de la luz puntual
    float distance = length(light.position - fragPos);
    float attenuation = clamp(1.0f - (distance * distance)/(light.radius * light.radius), 0.0f, 1.0f);

    // Aplicar la atenuación
    diffuse *= attenuation;
    specularColor *= attenuation;

    // Combinar componentes difusa y especular
    vec3 finalColor = diffuse + specularColor * light.intensity;
    
    // Calcular sombras
    float shadow = ShadowCalculationPoint(fragPos, normal, light.position);
    
    // Aplicar la sombra al resultado final
    return finalColor * (1.0 - shadow);
}


vec3 CalculateSpotLight(Light light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo, float specular)
 {
    vec3 lightDir = normalize(light.position - fragPos);
    vec3 diffuse = vec3(0);
    // Diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    diffuse = diff * albedo;
   
    
    // Attenuation
    float distance = length(light.position - fragPos);
    float SpotLightMaxDistance = light.radius;
    float att = clamp(1.0f - (distance * distance)/(SpotLightMaxDistance * SpotLightMaxDistance), 0.0f, 1.0f);

    // Spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutoff - light.outerCutoff;
    float intensity = clamp((theta - light.outerCutoff) / epsilon, 0.0, 1.0);
    
    diffuse *= att * intensity; 

    float shadow = 0.0f;
    int castShadows = 0;
    if(castShadows == 1){
        // shadow = SpotShadowCalculation(FragPosLightSpaceVert, normal, fragPos);
    }
    shadow = ShadowCalculation(light.lightSpaceMatrix * vec4(fragPos,1.0),normal,light.position,fragPos);
    // Combine results
    return (1.0 - shadow) * (light.color * (diffuse)); 
}

void main()
{
    vec3 FragPos = texture(gPosition, TexCoords).rgb;
    vec3 Normal = texture(gNormal, TexCoords).rgb;
    vec3 Albedo = texture(gAlbedoSpec, TexCoords).rgb;
    float Specular = texture(gAlbedoSpec, TexCoords).r;
    
    vec3 lighting = Albedo * 0.3; // Componente ambiental básica
    
    vec3 viewDir = normalize(viewPos - FragPos);
    
   
    if(lights.type == 0) // Directional Light
    {
        lighting = CalculateDirectionalLight(lights, FragPos, Normal, Albedo, Specular, viewDir);
    }
    else if(lights.type == 1) // Point Light
    {
        lighting = CalculatePointLight(lights, Normal, FragPos, viewDir, Albedo, Specular);
    }
    else if(lights.type == 2) // Spot Light
    {
        lighting = CalculateSpotLight(lights, Normal, FragPos, viewDir, Albedo, Specular);
    }
    
    // Output final
    FragColor = vec4(lighting, 1.0);
    // FragColor = vec4(Albedo, 1.0);
}