#version 330 core

out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D sceneColor;
uniform sampler2D sceneDepth;
uniform sampler2D bloomTexture;

uniform bool bloomEnabled;
uniform float bloomIntensity;
uniform float exposure;

uniform bool aoEnabled;
uniform float aoStrength;
uniform float nearPlane;
uniform float farPlane;

// Converts non-linear OpenGL depth [0, 1] into linear view-space distance.
float linearizeDepth(float d)
{
    float z = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) / max(farPlane + nearPlane - z * (farPlane - nearPlane), 0.0001);
}

// Lightweight screen-space ambient occlusion from the scene depth buffer.
// Darkens crevices where nearby objects overlap (subtle in deep space, stronger near rings/clusters).
float computeDepthAO(vec2 uv)
{
    float centerDepth = texture(sceneDepth, uv).r;
    // Skip empty skybox pixels so deep space never gets darkened.
    if (centerDepth >= 0.99995)
        return 1.0;

    float centerDist = linearizeDepth(centerDepth);
    // Fade AO out far away where 24-bit depth precision gets coarse.
    float distanceFade = 1.0 - smoothstep(120.0, 900.0, centerDist);
    if (distanceFade <= 0.001)
        return 1.0;

    vec2 texelSize = 1.0 / vec2(textureSize(sceneDepth, 0));
    float radiusPixels = clamp(90.0 / max(centerDist, 1.0), 3.0, 18.0);
    float rangeLimit = max(0.35, centerDist * 0.08);
    float bias = max(0.015, centerDist * 0.0025);

    const int sampleCount = 12;
    const float goldenAngle = 2.39996323;

    float occlusion = 0.0;
    for (int i = 0; i < sampleCount; ++i)
    {
        float angle = float(i) * goldenAngle;
        float ring = sqrt((float(i) + 0.5) / float(sampleCount));
        vec2 offset = vec2(cos(angle), sin(angle)) * texelSize * radiusPixels * ring;

        float sampleDepth = texture(sceneDepth, clamp(uv + offset, 0.001, 0.999)).r;
        float sampleDist = linearizeDepth(sampleDepth);
        float diff = centerDist - sampleDist;

        // Only count geometry that is genuinely closer and within local range.
        if (diff > bias && diff < rangeLimit)
        {
            float weight = smoothstep(rangeLimit, bias, diff);
            occlusion += weight;
        }
    }

    float normalized = occlusion / float(sampleCount);
    return clamp(1.0 - normalized * aoStrength * distanceFade * 1.8, 0.25, 1.0);
}

// ACES Filmic tone mapping (keeps bright highlights colorful instead of clipping flat white).
vec3 acesToneMap(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 hdrColor = texture(sceneColor, TexCoord).rgb;

    if (aoEnabled)
    {
        float ao = computeDepthAO(TexCoord);
        // Never darken self-lit emissive sources like the Sun.
        float lum = dot(hdrColor, vec3(0.2126, 0.7152, 0.0722));
        float emissiveProtect = smoothstep(0.95, 1.8, lum);
        hdrColor *= mix(ao, 1.0, emissiveProtect);
    }

    if (bloomEnabled)
    {
        vec3 bloom = texture(bloomTexture, TexCoord).rgb;
        hdrColor += bloom * bloomIntensity;
    }

    // Apply camera exposure and ACES Filmic tone mapping.
    vec3 mapped = acesToneMap(hdrColor * exposure);

    // Subtle cinematic vignette (softly frames the viewport).
    vec2 centered = TexCoord * 2.0 - 1.0;
    float vignette = 1.0 - dot(centered, centered) * 0.12;
    mapped *= clamp(vignette, 0.75, 1.0);

    // Convert linear HDR result back to sRGB for display.
    vec3 srgb = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgb, 1.0);
}
