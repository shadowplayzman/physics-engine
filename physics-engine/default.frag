#version 330 core

out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec3 color;
in vec2 texCoord;

uniform sampler2D diffuse0;
uniform sampler2D specular0;

uniform vec4 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;

uniform bool materialEmissive;
uniform float materialEmissionStrength;
uniform vec3 materialDiffuseColor;
uniform vec3 materialSpecularColor;
uniform float materialShininess;
uniform vec3 materialAtmosphereColor;
uniform float materialAtmosphereStrength;

uniform float ambientStrength;
uniform float globalAtmosphereStrength;

uniform bool hasDiffuseTexture;
uniform bool hasSpecularTexture;

vec3 srgbToLinear(vec3 c)
{
    return pow(max(c, vec3(0.0)), vec3(2.2));
}

void main()
{
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(camPos - crntPos);
    float NdotV = max(dot(normal, viewDir), 0.0);

    // Diffuse textures are already linearized via GL_SRGB; untextured colors need manual conversion.
    vec4 diffuseColor = hasDiffuseTexture
        ? texture(diffuse0, texCoord)
        : vec4(srgbToLinear(materialDiffuseColor), 1.0);

    if (materialEmissive)
    {
        // Slight bright core and fiery golden limb tint make the Sun feel dynamic through HDR bloom.
        float rim = pow(1.0 - NdotV, 2.5);
        vec3 limbTint = vec3(1.0, 0.55, 0.15);
        vec3 sunColor = mix(diffuseColor.rgb, diffuseColor.rgb * limbTint * 1.4, rim * 0.45);
        float coreBoost = mix(1.15, 0.90, rim);
        FragColor = vec4(sunColor * materialEmissionStrength * coreBoost, 1.0);
        return;
    }

    vec3 lightVec = lightPos - crntPos;
    float dist = length(lightVec);
    // Avoid normalize(vec3(0)) -> NaN if a fragment sits right at the Sun's center.
    vec3 lightDir = (dist > 0.0001) ? (lightVec / dist) : vec3(0.0, 1.0, 0.0);

    float NdotL = dot(normal, lightDir);
    // Gentle soft terminator so the day/night transition wraps smoothly around planets.
    float diffuse = smoothstep(-0.08, 0.18, NdotL) * max(NdotL * 0.85 + 0.15, 0.0);

    // Analytical limb ambient occlusion subtly grounds the silhouette of each sphere.
    float limbAO = mix(0.60, 1.0, pow(NdotV, 0.35));

    // Cool, subtle space-fill ambient on the night side so dark hemispheres still show faint detail.
    vec3 ambientColor = diffuseColor.rgb * ambientStrength * limbAO * vec3(0.82, 0.90, 1.10);

    // Blinn-Phong specular highlight (smoother grazing reflections than classic Phong reflect()).
    float specMap = hasSpecularTexture ? texture(specular0, texCoord).r : 1.0;
    vec3 halfDir = normalize(lightDir + viewDir);
    float specAmount = pow(max(dot(normal, halfDir), 0.0), max(materialShininess, 1.0));
    float litMask = smoothstep(-0.05, 0.25, NdotL);
    vec3 specular = specAmount * 0.45 * specMap * materialSpecularColor * lightColor.rgb * litMask;

    // Slight warm scatter right along the day/night terminator.
    float terminator = exp(-pow((NdotL - 0.04) * 5.5, 2.0)) * 0.12;
    vec3 scatter = diffuseColor.rgb * vec3(1.0, 0.65, 0.38) * terminator * materialAtmosphereStrength;

    // Fresnel atmospheric rim glow (strongest near edges and on the sunlit side of the planet).
    float fresnel = pow(1.0 - NdotV, 3.2);
    float sunWrap = smoothstep(-0.25, 0.55, NdotL);
    vec3 atmoLinear = srgbToLinear(materialAtmosphereColor);
    vec3 atmosphere = atmoLinear * fresnel * sunWrap * materialAtmosphereStrength * globalAtmosphereStrength * 1.15;

    vec3 finalColor = diffuseColor.rgb * lightColor.rgb * (diffuse * 1.35)
        + ambientColor
        + specular
        + scatter
        + atmosphere;

    FragColor = vec4(finalColor, diffuseColor.a);
}
