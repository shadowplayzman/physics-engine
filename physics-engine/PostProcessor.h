#ifndef POST_PROCESSOR_H
#define POST_PROCESSOR_H

#include <glad/glad.h>
#include "ShaderClass.h"
#include "SimulationSettings.h"

class PostProcessor {
public:
	PostProcessor(int width, int height);

	// Recreates offscreen HDR and bloom buffers when the window changes size.
	void Resize(int newWidth, int newHeight);

	// Binds the HDR framebuffer so all 3D scene rendering goes into floating-point color + depth textures.
	void BeginScene();

	// Runs bloom extraction, Gaussian blur, depth-based AO, ACES tone mapping, and writes to the screen.
	void EndSceneAndDraw(const LightingSettings& settings, float nearPlane, float farPlane);

	void Delete();

private:
	int width = 0;
	int height = 0;

	GLuint sceneFBO = 0;
	GLuint sceneColorTex = 0;
	GLuint sceneDepthTex = 0;

	// Ping-pong framebuffers at half resolution for wide, fast Gaussian bloom blur.
	GLuint bloomFBO[2] = { 0, 0 };
	GLuint bloomTex[2] = { 0, 0 };

	GLuint quadVAO = 0;
	GLuint quadVBO = 0;

	Shader extractShader;
	Shader blurShader;
	Shader compositeShader;

	void createBuffers();
	void destroyBuffers();
	void createFullscreenQuad();
};

#endif // !POST_PROCESSOR_H
