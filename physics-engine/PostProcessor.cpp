#include "PostProcessor.h"
#include <algorithm>
#include <iostream>

PostProcessor::PostProcessor(int width, int height)
	: width(std::max(width, 1)),
	  height(std::max(height, 1)),
	  extractShader("postprocess.vert", "bloom_extract.frag"),
	  blurShader("postprocess.vert", "blur.frag"),
	  compositeShader("postprocess.vert", "composite.frag")
{
	createFullscreenQuad();
	createBuffers();
}

void PostProcessor::createFullscreenQuad() {
	// Two triangles covering clip space [-1, 1] with matching UV coordinates [0, 1].
	const float quadVertices[] = {
		// pos        // uv
		-1.0f,  1.0f, 0.0f, 1.0f,
		-1.0f, -1.0f, 0.0f, 0.0f,
		 1.0f, -1.0f, 1.0f, 0.0f,

		-1.0f,  1.0f, 0.0f, 1.0f,
		 1.0f, -1.0f, 1.0f, 0.0f,
		 1.0f,  1.0f, 1.0f, 1.0f
	};

	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);
	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void PostProcessor::createBuffers() {
	// 1. Main HDR scene framebuffer (floating-point color + readable depth texture for AO).
	glGenFramebuffers(1, &sceneFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);

	glGenTextures(1, &sceneColorTex);
	glBindTexture(GL_TEXTURE_2D, sceneColorTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneColorTex, 0);

	glGenTextures(1, &sceneDepthTex);
	glBindTexture(GL_TEXTURE_2D, sceneDepthTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepthTex, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cout << "PostProcessor error: scene HDR framebuffer is incomplete!\n";
	}

	// 2. Half-resolution ping-pong framebuffers for separable Gaussian bloom blur.
	int bloomWidth = std::max(width / 2, 1);
	int bloomHeight = std::max(height / 2, 1);

	glGenFramebuffers(2, bloomFBO);
	glGenTextures(2, bloomTex);

	for (int i = 0; i < 2; ++i) {
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);
		glBindTexture(GL_TEXTURE_2D, bloomTex[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, bloomWidth, bloomHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTex[i], 0);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			std::cout << "PostProcessor error: bloom framebuffer " << i << " is incomplete!\n";
		}
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void PostProcessor::destroyBuffers() {
	if (sceneColorTex != 0) { glDeleteTextures(1, &sceneColorTex); sceneColorTex = 0; }
	if (sceneDepthTex != 0) { glDeleteTextures(1, &sceneDepthTex); sceneDepthTex = 0; }
	if (sceneFBO != 0) { glDeleteFramebuffers(1, &sceneFBO); sceneFBO = 0; }

	glDeleteTextures(2, bloomTex);
	glDeleteFramebuffers(2, bloomFBO);
	bloomTex[0] = bloomTex[1] = 0;
	bloomFBO[0] = bloomFBO[1] = 0;
}

void PostProcessor::Resize(int newWidth, int newHeight) {
	// Skip resizing when the window is minimized (0x0 framebuffer).
	if (newWidth <= 0 || newHeight <= 0) {
		return;
	}
	if (newWidth == width && newHeight == height) {
		return;
	}

	width = newWidth;
	height = newHeight;
	destroyBuffers();
	createBuffers();
}

void PostProcessor::BeginScene() {
	glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
	glViewport(0, 0, width, height);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void PostProcessor::EndSceneAndDraw(const LightingSettings& settings, float nearPlane, float farPlane) {
	// Post-process passes draw flat fullscreen quads, so depth test and blending stay off.
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	int bloomWidth = std::max(width / 2, 1);
	int bloomHeight = std::max(height / 2, 1);

	glBindVertexArray(quadVAO);

	if (settings.bloomEnabled) {
		// Pass 1: Extract pixels brighter than bloomThreshold into bloomFBO[0] (half-res).
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
		glViewport(0, 0, bloomWidth, bloomHeight);
		extractShader.Activate();
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, sceneColorTex);
		glUniform1i(glGetUniformLocation(extractShader.ID, "sceneColor"), 0);
		glUniform1f(glGetUniformLocation(extractShader.ID, "bloomThreshold"), settings.bloomThreshold);
		glDrawArrays(GL_TRIANGLES, 0, 6);

		// Pass 2: Ping-pong horizontal & vertical Gaussian blur for a smooth wide glow.
		blurShader.Activate();
		glUniform1i(glGetUniformLocation(blurShader.ID, "image"), 0);

		bool horizontal = true;
		const int blurPasses = 8;
		int lastTarget = 0;

		for (int i = 0; i < blurPasses; ++i) {
			int target = horizontal ? 1 : 0;
			int source = horizontal ? 0 : 1;

			glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[target]);
			glUniform1i(glGetUniformLocation(blurShader.ID, "horizontal"), horizontal ? 1 : 0);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, bloomTex[source]);
			glDrawArrays(GL_TRIANGLES, 0, 6);

			lastTarget = target;
			horizontal = !horizontal;
		}

		// Bind the final blurred bloom texture to unit 2 for the composite shader.
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, bloomTex[lastTarget]);
	} else {
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, bloomTex[0]);
	}

	// Pass 3: Combine scene HDR color + depth-based AO + bloom + ACES tone map -> screen.
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT);

	compositeShader.Activate();
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, sceneColorTex);
	glUniform1i(glGetUniformLocation(compositeShader.ID, "sceneColor"), 0);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, sceneDepthTex);
	glUniform1i(glGetUniformLocation(compositeShader.ID, "sceneDepth"), 1);

	glUniform1i(glGetUniformLocation(compositeShader.ID, "bloomTexture"), 2);
	glUniform1i(glGetUniformLocation(compositeShader.ID, "bloomEnabled"), settings.bloomEnabled ? 1 : 0);
	glUniform1f(glGetUniformLocation(compositeShader.ID, "bloomIntensity"), settings.bloomIntensity);
	glUniform1f(glGetUniformLocation(compositeShader.ID, "exposure"), settings.exposure);

	glUniform1i(glGetUniformLocation(compositeShader.ID, "aoEnabled"), settings.aoEnabled ? 1 : 0);
	glUniform1f(glGetUniformLocation(compositeShader.ID, "aoStrength"), settings.aoStrength);
	glUniform1f(glGetUniformLocation(compositeShader.ID, "nearPlane"), nearPlane);
	glUniform1f(glGetUniformLocation(compositeShader.ID, "farPlane"), farPlane);

	glDrawArrays(GL_TRIANGLES, 0, 6);

	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE0);

	// Restore standard 3D state cleanly before ImGui or subsequent passes.
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void PostProcessor::Delete() {
	destroyBuffers();
	if (quadVBO != 0) { glDeleteBuffers(1, &quadVBO); quadVBO = 0; }
	if (quadVAO != 0) { glDeleteVertexArrays(1, &quadVAO); quadVAO = 0; }
	extractShader.Delete();
	blurShader.Delete();
	compositeShader.Delete();
}
