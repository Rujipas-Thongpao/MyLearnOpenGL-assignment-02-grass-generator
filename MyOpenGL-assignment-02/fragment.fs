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
uniform vec3 grassTipColor;

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
}; 
  
uniform Material material;

void main()
{    
    vec3 ambient = material.ambient * 0.5;
  	
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPosition);
    float ndotl = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = lightColor * (ndotl * material.diffuse);
    vec3 result = ambient + diffuse;

    result = mix(result, grassTipColor, PositionWS.y);

    FragColor = vec4(result, 1.0);
}
