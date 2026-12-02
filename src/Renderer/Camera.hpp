#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "../core/Transform.hpp"

// Orthographic 2D camera. One world unit equals one pixel at the configured resolution;
// the camera position is the center of the view.
class Camera
{
public:
	Camera(glm::vec2 resolution, glm::vec2 frustum);
	auto GetProjectionMatrix() const -> glm::mat4;
	auto GetViewMatrix() const -> glm::mat4;
	inline auto* GetTransform() { return &transform; }
	inline auto* GetTransform() const { return &transform; }
	inline auto SetResolution(glm::vec2 resolution) { currentResolution = resolution; }
	inline auto GetResolution() const { return currentResolution; }
	inline auto SetPosition(glm::vec2 position) { transform.Position.x = position.x; transform.Position.y = position.y; }
	inline auto GetPosition() const { return glm::vec2(transform.Position); }

	static Camera DefaultCamera()
	{
		Camera camera(glm::vec2(640.0f, 480.0f), glm::vec2(-100.0f, 100.0f));
		camera.transform.Position = glm::vec3(0.f, 0.f, -1.f);
		return camera;
	}

private:
	Transform transform;
	glm::vec2 currentResolution{ 0.f };
	glm::vec2 currentFrustum{ 0.f };
};
