#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../Renderer/Camera.hpp"
#include "GameObject.hpp"

namespace gep::renderer { class renderer_2d; }

// Owns a set of GameObjects and an orthographic Camera, and updates / renders them.
//
// Objects added or removed while the scene is updating are applied after the
// update loop finishes, so components may safely spawn or destroy objects.
class Scene
{
public:
	explicit Scene(std::string name = "Scene");
	~Scene();
	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	inline auto& GetName() const { return name; }

	// Camera ---------------------------------------------------------------------
	inline auto& GetCamera() const { return camera; }
	inline auto& GetCamera() { return camera; }
	auto SetCamera(const Camera& newCamera) -> void { camera = newCamera; }
	auto OnWindowResize(uint32_t width, uint32_t height) -> void;

	// GameObjects ----------------------------------------------------------------
	auto CreateGameObject(const std::string& objectName) -> GameObject*;
	auto AddGameObject(std::unique_ptr<GameObject> gameObject) -> GameObject*;
	// Destroys the object (deferred to the end of Update if called during Update).
	auto RemoveGameObject(GameObject* gameObject) -> bool;
	auto RemoveGameObject(const std::string& objectName) -> bool;
	auto FindGameObject(const std::string& objectName) const -> GameObject*;
	inline auto& GetGameObjects() const { return gameObjects; }
	inline auto GetGameObjectCount() const { return gameObjects.size(); }
	auto Clear() -> void;

	// Lifecycle ------------------------------------------------------------------
	auto Start() -> void;
	auto Update(float deltaTime) -> void;
	// Renders every SpriteRenderer / drawable of the active objects, sorted by layer.
	auto Draw(const gep::renderer::renderer_2d& renderer) const -> void;

private:
	std::string name;
	Camera camera;
	std::vector<std::unique_ptr<GameObject>> gameObjects;
	std::vector<std::unique_ptr<GameObject>> pendingAdd;
	std::vector<GameObject*> pendingRemove;
	bool started = false;
	bool updating = false;

	auto FlushPending() -> void;
	auto Destroy(GameObject* gameObject) -> bool;
};
