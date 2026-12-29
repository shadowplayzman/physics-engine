#version 330 core

// Outputs colors in RGBA
out vec4 FragColor;
uniform vec3 trailColor;
void main()
{
	// Convert trail color to linear space so it stays true to color after tone mapping + gamma.
	vec3 linearColor = pow(max(trailColor, vec3(0.0)), vec3(2.2));
	FragColor = vec4(linearColor, 0.65);
}