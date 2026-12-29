#include "mesh.h"
#include "ShaderClass.h"
#include "PrimitiveMeshFactory.h"
#include "Universe.h"
#include "CelestialBody.h"
#include"SolarSystemFactory.h"
#include"TrailRenderer.h"
#include "Camera.h"
#include"Constants.h"
#include"SimulationState.h"
#include"SandBoxUI.h"
#include"SimulationSettings.h"
#include"SkySphere.h"
#include"PostProcessor.h"
#include"imgui.h"
#include"backends/imgui_impl_glfw.h"
#include"backends/imgui_impl_opengl3.h"
#include<algorithm>


// size of the window
const GLint width = 1920, height = 1080;
Universe universe;
SimulationState simulationState = SimulationState::Running;
SimulationSettings simulationsettings;




void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
	// Forward scroll events to ImGui because registering this callback after ImGui init replaces ImGui's own callback.
	ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
	if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantCaptureMouse) {
		return;
	}

	Camera* camera = static_cast<Camera*>(glfwGetWindowUserPointer(window));
	if (camera != nullptr) {
		camera->ProccessScroll(yoffset);
	}
}

void FramebufferSizeCallback(GLFWwindow* window, int newWidth, int newHeight) {
	glViewport(0, 0, newWidth, newHeight);
	Camera* camera = static_cast<Camera*>(glfwGetWindowUserPointer(window));
	if (camera != nullptr) {
		camera->width = newWidth;
		camera->height = newHeight;
	}
}

int main() {

	//intinialize GLFW
	if (!glfwInit()) {
		std::cout << "glfw failed to intinialize";
		glfwTerminate();
		return 1;
	}

	//set up window properties
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

	// create window
	GLFWwindow* window = glfwCreateWindow(width, height, "Physics Engine", NULL, NULL);

	if (!window) {
		std::cout << "failed to create window" << "\n";
		glfwTerminate();
		return 1;
	}

	//Get frame buffer size
	int bufferwidth = 1200, bufferheight = 1200;
	glfwGetFramebufferSize(window, &bufferwidth, &bufferheight);

	//set context
	glfwMakeContextCurrent(window);
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GLFW_TRUE);

	glfwSwapInterval(1);

	// Initialize GLAD to load OpenGL 3.3 Core function pointers from GLFW.
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
		std::cout << "GLAD failed to initialize\n";
		glfwDestroyWindow(window);
		glfwTerminate();
		return 1;
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();
	(void)io;

	ImGui::StyleColorsDark();

	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");


	//viewport
	glViewport(0, 0, bufferwidth, bufferheight);


	//running the shaderprogram function
	Shader shaderProgram("default.vert", "default.frag");;

	//running the shaders for the trails
	Shader trailShader("trail.vert", "trail.frag");

	// Dedicated procedural shader for Saturn's rings (bands, gaps, and planet shadow).
	Shader ringShader("saturn_ring.vert", "saturn_ring.frag");

	//creating an object to use trailRender
	TrailRenderer trailRenderer;

	// Offscreen HDR framebuffer + bloom blur + depth-based AO + ACES tone mapping pipeline.
	PostProcessor postProcessor(bufferwidth, bufferheight);

	//defining the color position for the lights
	glm::vec4 lightColor = glm::vec4(1.0f, 0.98f, 0.94f, 1.0f);
	glm::vec3 lightPos = glm::vec3(0.5f, 0.5f, 0.5f);
	glm::mat4 lightmodel = glm::mat4(1.0f);
	lightmodel = glm::translate(lightmodel, lightPos);

	//creating a mesh to render all the the spheres
	Mesh sphereMesh = PrimitiveMeshFactory::CreateSphere(1.0f, 32, 32);
	Mesh saturnRingMesh = PrimitiveMeshFactory::CreateRing(1.25f, 2.35f, 128);

	//getiing the location of the uniforms for light pos and colour
	shaderProgram.Activate();
	glUniform4f(glGetUniformLocation(shaderProgram.ID, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
	glUniform3f(glGetUniformLocation(shaderProgram.ID, "lightPos"), lightPos.x, lightPos.y, lightPos.z);

	Texture sunTexture("sun.png", "diffuse", 0);
	Texture mercuryTexture("mercury.png", "diffuse", 0);
	Texture venusTexture("venus.png", "diffuse", 0);
	Texture earthTexture("earth.png", "diffuse", 0);
	Texture marsTexture("mars.png", "diffuse", 0);
	Texture jupiterTexture("jupiter.png", "diffuse", 0);
	Texture saturnTexture("saturn.png", "diffuse", 0);
	Texture uranusTexture("uranus.png", "diffuse", 0);
	Texture neptuneTexture("neptune.png", "diffuse", 0);

	PlanetTextures textures{
	sunTexture,
	mercuryTexture,
	venusTexture,
	earthTexture,
	marsTexture,
	jupiterTexture,
	saturnTexture,
	uranusTexture,
	neptuneTexture
	};

	// Empty material placeholder used when invoking Mesh::Draw with the procedural ring shader.
	Material saturnRingMaterial;


	//enabled this to allow opengl to render objects with depth
	glEnable(GL_DEPTH_TEST);
	// Enable alpha blending so translucent orbit trails render with their shader alpha.
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	Camera camera(bufferwidth, bufferheight, glm::vec3(0.0f, 0.0f, 150.0f));
	//allow us to scroll to zoom in and out and resize the viewport properly
	glfwSetWindowUserPointer(window, &camera);
	glfwSetScrollCallback(window, ScrollCallback);
	glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

	SandBoxUI ui;

	SkySphere skysphere;

	//calling the function to create the solar sytem
	SolarSystemFactory::CreateSolarSystem(universe, sphereMesh,textures);

	size_t currentTargetIndex = 0;
	bool tabWasPressed = false;

	//allows to orbit the camera around an object in the universe class
	camera.SetTarget(universe.GetBody(currentTargetIndex));

	double lastFrame = glfwGetTime();
	//main loop

	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		ui.DrawSimulationWindow(simulationsettings, simulationState, universe, camera);
		ui.DrawPlanetWindow(simulationsettings,simulationState,universe,camera);
		ui.DrawPlanetSpawner(simulationsettings, simulationState,universe,camera,sphereMesh);
		//get and handle user inputs
		bool tabPressed = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;

		if (tabPressed && !tabWasPressed && universe.BodyCount() > 0) {
			currentTargetIndex = (currentTargetIndex + 1) % universe.BodyCount();
			camera.SetTarget(universe.GetBody(currentTargetIndex));
			simulationState = SimulationState::CameraTranstion;
		}
		tabWasPressed = tabPressed;

		// Clamp raw frame delta so window drags or lag spikes don't fling planets out of orbit.
		double currentFrame = glfwGetTime();
		double rawDt = std::min(currentFrame - lastFrame, 0.05);
		double dt = rawDt * simulationsettings.TimeScale;
		lastFrame = currentFrame;
		// Render the entire 3D scene into the HDR framebuffer (kept separate from ImGui).
		postProcessor.Resize(camera.width, camera.height);
		postProcessor.BeginScene();
		skysphere.Draw(camera);

		//updating the universe to all ohysics
		camera.Inputs(window);
		bool resumeSimulation = false;
		if (simulationState == SimulationState::CameraTranstion && !camera.IsTranstioning()) {
			resumeSimulation = true;
		}
		if (!simulationsettings.paused && simulationState == SimulationState::Running) {
			universe.Update(dt);
			simulationsettings.SimulationTime += dt;
		}
		if (resumeSimulation) {
			simulationState = SimulationState::Running;
		}

		const float nearPlane = 0.1f;
		const float farPlane = 100000.0f;
		camera.updateMatrix(90.0f, nearPlane, farPlane);
		if (simulationsettings.ResetRequested) {
			universe.Clear();

			SolarSystemFactory::CreateSolarSystem(universe, sphereMesh, textures);

			currentTargetIndex = 0;
			camera.SetTarget(universe.GetBody(0));

			simulationsettings.SimulationTime = 0.0;
			simulationsettings.ResetRequested = false;
		}
		shaderProgram.Activate();

		// Keep lightPos synced to the Sun's live rendered position so planets are lit accurately.
		glm::vec3 sunRenderPos(0.0f);
		for (CelestialBody* body : universe.bodies) {
			if (body->Name == "Sun") {
				sunRenderPos = glm::vec3(body->transform.position / Constants::Rendering::DistanceScale);
				break;
			}
		}
		glUniform3f(glGetUniformLocation(shaderProgram.ID, "lightPos"), sunRenderPos.x, sunRenderPos.y, sunRenderPos.z);
		glUniform1f(glGetUniformLocation(shaderProgram.ID, "ambientStrength"), simulationsettings.lighting.ambientStrength);
		glUniform1f(glGetUniformLocation(shaderProgram.ID, "globalAtmosphereStrength"), simulationsettings.lighting.atmosphereStrength);

		//geting each body from the universe and rendering it also rendering its trail
		for (CelestialBody* body : universe.bodies) {
			body->renderable.Draw(shaderProgram, camera, body->transform, body->radius);
			trailRenderer.Draw(*body, trailShader, camera);

			if (body->Name == "Saturn") {
				// Draw Saturn's translucent procedural rings with depth-write disabled
				// so transparent gaps don't hide stars, trails, or planets behind them.
				double renderRadius = Renderable::CalculateRenderRadius(body->radius);
				glm::vec3 saturnRenderPos = glm::vec3(body->transform.position / Constants::Rendering::DistanceScale);

				Transform ringTransform;
				glm::quat tilt = glm::angleAxis(glm::radians(26.7f), glm::vec3(0.0f, 0.0f, 1.0f));

				ringTransform.position = saturnRenderPos;
				ringTransform.rotation = body->transform.rotation * tilt;
				// CreateRing(1.25f, 2.35f) already stores radii relative to Saturn's radius, so scale by renderRadius directly.
				ringTransform.scale = glm::vec3(renderRadius);

				ringShader.Activate();
				glUniform3f(glGetUniformLocation(ringShader.ID, "lightPos"), sunRenderPos.x, sunRenderPos.y, sunRenderPos.z);
				glUniform4f(glGetUniformLocation(ringShader.ID, "lightColor"), lightColor.x, lightColor.y, lightColor.z, lightColor.w);
				glUniform3f(glGetUniformLocation(ringShader.ID, "planetPos"), saturnRenderPos.x, saturnRenderPos.y, saturnRenderPos.z);
				glUniform1f(glGetUniformLocation(ringShader.ID, "planetRadius"), static_cast<float>(renderRadius));

				glDepthMask(GL_FALSE);
				saturnRingMesh.Draw(
					ringShader,
					camera,
					ringTransform.GetMatrix(),
					ringTransform.position,
					ringTransform.rotation,
					ringTransform.scale,
					saturnRingMaterial);
				glDepthMask(GL_TRUE);

				// Restore the main planet shader for subsequent bodies in the loop.
				shaderProgram.Activate();
			}
		}
		// Apply bloom, depth-based AO, exposure, ACES tone mapping, and gamma correction to the screen.
		postProcessor.EndSceneAndDraw(simulationsettings.lighting, nearPlane, farPlane);

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);

	}




	//cleanup
	universe.Clear();
	postProcessor.Delete();
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	shaderProgram.Delete();
	trailShader.Delete();
	ringShader.Delete();
	sunTexture.Delete();
	mercuryTexture.Delete();
	venusTexture.Delete();
	earthTexture.Delete();
	marsTexture.Delete();
	jupiterTexture.Delete();
	saturnTexture.Delete();
	uranusTexture.Delete();
	neptuneTexture.Delete();
	glfwDestroyWindow(window);
	glfwTerminate();

	return 0;

}