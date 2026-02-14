#version 330 core
out vec4 FragColor;
  
in vec3 Normal;
in vec2 TexCoord;
in vec3 PositionWS;
in float vNoise;

uniform sampler2D texture1;
uniform sampler2D texture2;
uniform vec3 lightPosition;
uniform vec3 lightColor;
uniform vec3 ViewDirWS;

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
}; 
  
uniform Material material;

void main()
{    
    // ambient
    vec3 ambient = lightColor * material.ambient;
  	
    // diffuse 
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPosition - PositionWS);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = lightColor * (diff * material.diffuse);
    
    // specular
    vec3 viewDir = normalize(ViewDirWS - PositionWS);
    vec3 reflectDir = reflect(-lightDir, norm);  
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 specular = lightColor * (spec * material.specular);  
        
    vec3 result = ambient + diffuse + specular;

    // apply per-instance tint using vNoise (example)
    float tint = 0.5 + 0.5 * vNoise;
    result *= mix(vec3(0.6, 0.8, 0.4), vec3(0.2, 1.0, 0.2), tint);

    FragColor = vec4(result, 1.0);
}