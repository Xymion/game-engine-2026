#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <memory>
//#include <nlohmann/json_fwd.hpp>
#include "../Renderer/Camera.hpp"
#include "GameObject.hpp"


class Scene
{
public:
	Scene();
	Scene(const std::filesystem::path& filePath);

	~Scene();
	Scene(const Scene&) = delete;
	Scene operator=(const Scene&) = delete;

public:

	inline auto& GetName() const { return name; }
	inline auto& GetCamera() const { return camera; }
	inline auto& GetCamera() { return camera; }
	auto Start() -> void;
	auto Update(float deltaTime) -> void;
	auto Draw() const -> void;
	auto Clear() -> void;
	auto CreateGameObject() -> void;
	auto OnWindowResize(uint32_t width, uint32_t height) -> void;
	const std::vector<GameObject*>& GetGameObjects() const;
	//void SpawnProjectile(const glm::vec3& position, GameObject* target);
	//const std::vector<glm::vec3>& GetEnemyPath() const;
	//void OnEnemyReachedBase(GameObject* enemy);
	//void OnEntityKilled(GameObject* entity);


private:
	Camera camera;
	std::string name;
	std::vector<std::unique_ptr<GameObject>> gameObjects;

	//auto LoadFromFile(const std::filesystem::path& filePath) -> void;
	//auto Deserialize(const nlohmann::json& data) -> void;
};