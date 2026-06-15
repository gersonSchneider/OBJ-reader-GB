#version 330 core

out vec4 FragColor;

in vec3 Normal;    
in vec3 FragPos;   
in vec2 TexCoords; 

uniform vec3 lightPos;   
uniform vec3 lightColor; 
uniform vec3 viewPos;    

uniform vec3 ka;         
uniform vec3 kd;         
uniform vec3 ks;         
uniform float q;         

uniform sampler2D texture_diffuse1; 
uniform bool hasTexture;            

void main() {
    vec4 objectColor;
    if (hasTexture) {
        objectColor = texture(texture_diffuse1, TexCoords);
        if (objectColor.a < 0.1)
            discard;
    } else {
        objectColor = vec4(kd, 1.0);
    }

    vec3 ambient = ka * lightColor;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor; 

    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), q);
    vec3 specular = (ks * spec) * lightColor;

    vec3 result = (ambient + diffuse + specular) * objectColor.rgb;
    
    FragColor = vec4(result, objectColor.a);
}