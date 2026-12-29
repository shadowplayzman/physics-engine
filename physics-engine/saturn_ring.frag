#version 330 core

out vec4 FragColor;

in vec3 crntPos;
in vec3 Normal;
in vec2 texCoord;

uniform vec3 lightPos;
uniform vec4 lightColor;
uniform vec3 planetPos;
uniform float planetRadius;

// Computes a soft shadow factor in [0, 1] where 0 = fully shadowed by Saturn, 1 = fully sunlit.
float computePlanetShadow(vec3 fragPos, vec3 lightDir, vec3 center, float radius)
{
    vec3 oc = fragPos - center;
    float b = dot(oc, lightDir);

    // Only cast shadow on the side of the ring facing away from the Sun.
    if (b >= 0.0)
        return 1.0;

    float closestDistSq = dot(oc, oc) - b * b;
    float rSq = radius * radius;

    // Slight soft penumbra around the edge of Saturn's shadow.
    return smoothstep(rSq * 0.96, rSq * 1.04, closestDistSq);
}

void main()
{
    // CreateRing maps texCoord.x from 0.0 (inner edge) to 1.0 (outer edge).
    float r = texCoord.x;

    // Softly fade the very inner and outer borders so the ring has no harsh polygon edges.
    float edgeFade = smoothstep(0.0, 0.04, r) * (1.0 - smoothstep(0.95, 1.0, r));

    // Base band densities matching Saturn's main rings (normalized radial positions).
    float cRing = smoothstep(0.00, 0.06, r) * (1.0 - smoothstep(0.18, 0.24, r)) * 0.28;
    float bRing = smoothstep(0.20, 0.26, r) * (1.0 - smoothstep(0.54, 0.58, r)) * 0.88;
    float aRing = smoothstep(0.62, 0.66, r) * (1.0 - smoothstep(0.92, 0.97, r)) * 0.62;

    // Narrow Encke Gap inside the outer A Ring.
    float enckeGap = 1.0 - smoothstep(0.845, 0.855, r) * (1.0 - smoothstep(0.865, 0.875, r)) * 0.90;

    // Layered concentric ringlet ripples for fine visual detail.
    float fineBands = 0.86
        + 0.08 * sin(r * 140.0)
        + 0.04 * sin(r * 310.0 + 1.2)
        + 0.02 * sin(r * 520.0 + 0.4);

    float alpha = (cRing + bRing + aRing) * enckeGap * fineBands * edgeFade;

    // Tiny Cassini Division dust so the gap reads as nearly transparent space.
    if (alpha < 0.01)
        discard;

    // Blend realistic ice/dust colors across C (dusky), B (warm cream), and A (cooler tan) rings.
    vec3 cColor = vec3(0.45, 0.42, 0.37);
    vec3 bColor = vec3(0.86, 0.79, 0.64);
    vec3 aColor = vec3(0.69, 0.66, 0.59);

    vec3 ringColor = mix(cColor, bColor, smoothstep(0.18, 0.28, r));
    ringColor = mix(ringColor, aColor, smoothstep(0.56, 0.68, r));
    ringColor *= (0.90 + 0.12 * sin(r * 190.0));
    // Convert hand-picked sRGB ring colors to linear space for the HDR pipeline.
    ringColor = pow(max(ringColor, vec3(0.0)), vec3(2.2));

    // Two-sided illumination so thin icy particles stay softly lit from above and below.
    vec3 lightVec = lightPos - crntPos;
    float lightDist = length(lightVec);
    vec3 lightDir = (lightDist > 0.0001) ? (lightVec / lightDist) : vec3(0.0, 1.0, 0.0);
    vec3 normal = normalize(Normal);

    float diffuse = 0.65 + 0.35 * abs(dot(normal, lightDir));
    float shadow = computePlanetShadow(crntPos, lightDir, planetPos, planetRadius);
    float lighting = mix(0.12, diffuse, shadow);

    FragColor = vec4(ringColor * lightColor.rgb * lighting, clamp(alpha, 0.0, 0.95));
}
