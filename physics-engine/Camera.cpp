#include"Camera.h"
#include"CelestialBody.h"
#include"Constants.h"
#include"Renderable.h"
#include"IMGUI/imgui.h"
#include"Universe.h"

//to give camera the data for the height and width of the window
Camera::Camera(int width, int height, glm::vec3 position) {
	Camera::width = width;
	Camera::height = height;
	glm::vec3 direction;
	direction.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
	direction.y = sin(glm::radians(Pitch));
	direction.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));

	Orientation = glm::normalize(direction);
	Position = Target - Orientation * Distance;
}

CelestialBody* Camera::GetTargetBody() const {
	return targetBody;
}

glm::mat4 Camera::GetViewMatrix()const {
	return glm::lookAt(Position, Target, Up);
}
glm::mat4 Camera::GetProjectionMatrix() const {
	// Guard against height == 0 (e.g. when the window is minimized) to avoid division by zero.
	float aspect = (height > 0) ? (float)width / (float)height : 1.0f;
	return glm::perspective(glm::radians(90.0f), aspect, 0.1f, 100000.0f);
}

//updates the matrix 
void Camera::updateMatrix(float FOVdeg, float nearPlane, float farPlane) {
	glm::mat4 view = glm::mat4(1.0f);
	glm::mat4 projection = glm::mat4(1.0f);

	float aspect = (height > 0) ? (float)width / (float)height : 1.0f;
	view = glm::lookAt(Position , Target, Up);
	projection = glm::perspective(glm::radians(FOVdeg), aspect, nearPlane, farPlane);
	camMatrix = projection * view;
}

void Camera::Matrix(Shader& shader, const char* uniform) {
	

	glUniformMatrix4fv(glGetUniformLocation(shader.ID, uniform), 1, GL_FALSE, glm::value_ptr(camMatrix));
}
//allows us to zoom in and out the camera
void Camera::ProccessScroll(double offset) {
	constexpr float MinZoom = 5.0f;
	constexpr float MaxZoom = 5000.0f;

	Distance -= offset *Distance* 0.1f;
	Distance = glm::clamp(Distance, MinZoom, MaxZoom);

	TransitionDistance = Distance;
}
//we can set target to which we want to revolve our camera around
void Camera::SetTarget(CelestialBody* body) {
	if (body == nullptr) {
		targetBody = nullptr;
		transitioning = false;
		return;
	}
	targetBody = body;
	TransitionTarget =glm::vec3(body->transform.position /Constants::Rendering::DistanceScale);
	double renderRadius = Renderable::CalculateRenderRadius(body->radius);
	TransitionDistance = static_cast<float>(renderRadius * 8.0);
	transitioning = true;

}

//takes all the inputs for the camera like moving,scrolling,etc
void Camera::Inputs(GLFWwindow* window) {
	constexpr float CameraSmoothness = 0.03f;
	if (targetBody != nullptr) {

		if (transitioning) {
			Target = glm::mix(Target, TransitionTarget, CameraSmoothness);
			Distance = glm::mix(Distance, TransitionDistance, CameraSmoothness);

			Position = Target - Orientation * Distance;
			if (glm::distance(Target, TransitionTarget) < 0.05f && std::abs(Distance - TransitionDistance) < 0.5f) {
				transitioning = false;
			}
		}
		else {
			Target = glm::vec3(targetBody->transform.position/Constants::Rendering::DistanceScale);
			Position = Target - Orientation * Distance;
		}

	}
	ImGuiIO& io = ImGui::GetIO();

	if (io.WantCaptureMouse || width <= 0 || height <= 0)
	{
		return;
	}
	//checks if it its the first click if yes it resets the camera back to orgin 
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
		double mousex, mousey;
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
		if (firstClick == true) {
			glfwSetCursorPos(window, (width / 2), (height / 2));
			firstClick = false;
		}
		glfwGetCursorPos(window, &mousex, &mousey);

		float rotx = sensitivity * (float)(mousey - (height / 2)) / height;
		float roty = sensitivity * (float)(mousex - (width / 2)) / height;

		Pitch -= rotx;
		Yaw -= roty;
		
		Pitch = glm::clamp(Pitch, -89.0f, 89.0f);

		glm::vec3 direction;
		direction.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
		direction.y = sin(glm::radians(Pitch));
		direction.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));

		Orientation = glm::normalize(direction);
		Position = Target - Orientation * Distance;

		glfwSetCursorPos(window, (width / 2), (height / 2));
	}
	else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE) {
		glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
		firstClick = true;
	}

}
bool Camera::IsTranstioning() const {
	return transitioning;
}