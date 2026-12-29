#version 330 core

out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D sceneColor;
uniform float bloomThreshold;

void main()
{
    vec3 color = texture(sceneColor, TexCoord).rgb;

    // Measure perceptual brightness so the glowing Sun extracts cleanly without blooming dark stars.
    float brightness = dot(color, vec3(0.2126, 0.7152, 0.0722));

    // Soft knee transition prevents harsh flickering edges around the threshold.
    float knee = 0.25;
    float soft = clamp((brightness - bloomThreshold + knee) / (2.0 * knee), 0.0, 1.0);
    soft = soft * soft * knee;

    float contribution = max(brightness - bloomThreshold, soft) / max(brightness, 0.0001);
    FragColor = vec4(color * max(contribution, 0.0), 1.0);
}
