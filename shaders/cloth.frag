#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;

uniform int   uRenderMode;
uniform vec3  uLightDir;
uniform vec3  uCameraPos;

out vec4 FragColor;

void main() {
    vec3 lightDir = normalize(uLightDir);
    vec3 normal = normalize(vNormal);

    if (uRenderMode == 0) {
        float lambert = max(dot(normal, lightDir), 0.0);
        vec3 viewDir = normalize(uCameraPos - vWorldPos);
        vec3 halfDir = normalize(lightDir + viewDir);
        float spec = pow(max(dot(normal, halfDir), 0.0), 32.0);

        vec3 ambient = vec3(0.3, 0.35, 0.45);
        vec3 diffuse = vec3(0.45, 0.6, 0.85) * lambert;
        vec3 specular = vec3(0.3, 0.3, 0.3) * spec;

        FragColor = vec4(ambient + diffuse + specular, 1.0);
    } else {
        FragColor = vec4(0.05, 0.08, 0.15, 1.0);
    }
}
