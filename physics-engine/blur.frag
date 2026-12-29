#version 330 core

out vec4 FragColor;
in vec2 TexCoord;

uniform sampler2D image;
uniform bool horizontal;

// Separable 9-tap Gaussian weights (symmetric around the center pixel).
const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(image, 0));
    vec3 result = texture(image, TexCoord).rgb * weights[0];

    if (horizontal)
    {
        for (int i = 1; i < 5; ++i)
        {
            vec2 offset = vec2(texelSize.x * float(i), 0.0);
            result += texture(image, TexCoord + offset).rgb * weights[i];
            result += texture(image, TexCoord - offset).rgb * weights[i];
        }
    }
    else
    {
        for (int i = 1; i < 5; ++i)
        {
            vec2 offset = vec2(0.0, texelSize.y * float(i));
            result += texture(image, TexCoord + offset).rgb * weights[i];
            result += texture(image, TexCoord - offset).rgb * weights[i];
        }
    }

    FragColor = vec4(result, 1.0);
}
