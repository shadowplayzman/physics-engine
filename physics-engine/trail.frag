#version 330 core

// Outputs colors in RGBA
out vec4 FragColor;
uniform vec3 trailColor;
void main()
{
	// With GL_BLEND enabled, 0.65 keeps trails softly translucent without disappearing.
	FragColor = vec4(trailColor, 0.65);
}