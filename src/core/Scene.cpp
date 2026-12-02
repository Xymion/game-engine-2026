#include "Scene.hpp"
#include <cstdint>
#include <glm/fwd.hpp>
#include <fstream>
//#include "nlohmann/json.hpp"


Scene::Scene()
	: camera(Camera::DefaultCamera())
{

}

Scene::Scene(const std::filesystem::path& filePath)
	: camera(Camera::DefaultCamera())
{
	//LoadFromFile(filePath);
}

Scene::~Scene()
{
	Clear();
}

auto Scene::Start() -> void
{
	for (const auto& gameObject : gameObjects)
	{
		gameObject->Start();
	}
}

auto Scene::Update(float deltaTime) -> void
{
	for (const auto& gameObject : gameObjects)
	{
		gameObject->Update(deltaTime);
	}
}


auto Scene::Draw() const -> void
{
	for (const auto& gameObject : gameObjects)
	{
		gameObject->Draw(GetCamera());
	}
}

auto Scene::Clear() -> void
{
	gameObjects.clear();
}

auto Scene::OnWindowResize(uint32_t width, uint32_t height) -> void
{
	camera.SetResolution(glm::vec2(static_cast<float>(width), static_cast<float>(height)));
}

/*auto Scene::LoadFromFile(const std::filesystem::path& filePath) -> void
{
	std::ifstream file{ filePath };
	auto data = nlohmann::json::parse(file);
	Deserialize(data);
}

auto Scene::Deserialize(const nlohmann::json& data) -> void
{
	if (data.contains("camera"))
	{
		auto& position = data["camera"]["position"];
		camera.GetTransform()->Position = glm::vec3(
			position[0].get<float>(),
			position[1].get<float>(),
			position[2].get<float>()
		);
	}

	if (!data.contains("game_objects"))
	{
		return;
	}*/

	/*for (const auto& gameObjectData : data["game_objects"])
	{
		auto name = gameObjectData["name"].get<std::string>();
		gameObjects.emplace_back(std::make_unique<GameObject>(name));
		auto* gameObject = gameObjects.back().get();

		if (gameObjectData.contains("position"))
		{
			auto& position = gameObjectData["position"];
			gameObject->GetTransform().Position = glm::vec3(
				position[0].get<float>(),
				position[1].get<float>(),
				position[2].get<float>());
		}

		if (gameObjectData.contains("components"))
		{
			for (const auto& componentData : gameObjectData["components"])
			{
				std::string type = componentData["type"].get<std::string>();
				auto* component = ComponentRegistry::Instance().Create(type, gameObject);
				component->Deserialize(componentData);
			}
		}
	}*/
//}