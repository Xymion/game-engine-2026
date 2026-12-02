#include "Scene.hpp"
#include <algorithm>
#include <utility>
#include "../Renderer/Renderer_2d.hpp"

Scene::Scene(std::string sceneName)
	: name(std::move(sceneName)),
	camera(Camera::DefaultCamera())
{
}

Scene::~Scene()
{
	Clear();
}

auto Scene::OnWindowResize(uint32_t width, uint32_t height) -> void
{
	camera.SetResolution(glm::vec2(static_cast<float>(width), static_cast<float>(height)));
}

auto Scene::CreateGameObject(const std::string& objectName) -> GameObject*
{
	return AddGameObject(std::make_unique<GameObject>(objectName));
}

auto Scene::AddGameObject(std::unique_ptr<GameObject> gameObject) -> GameObject*
{
	if (!gameObject)
	{
		return nullptr;
	}

	GameObject* ptr = gameObject.get();
	if (updating)
	{
		pendingAdd.push_back(std::move(gameObject));
	}
	else
	{
		// Not started here: the caller usually adds components after creating the object.
		// GameObject::Update starts it lazily on its first update.
		gameObjects.push_back(std::move(gameObject));
	}
	return ptr;
}

auto Scene::RemoveGameObject(GameObject* gameObject) -> bool
{
	if (gameObject == nullptr)
	{
		return false;
	}

	if (updating)
	{
		if (std::find(pendingRemove.begin(), pendingRemove.end(), gameObject) == pendingRemove.end())
		{
			pendingRemove.push_back(gameObject);
		}
		return true;
	}
	return Destroy(gameObject);
}

auto Scene::RemoveGameObject(const std::string& objectName) -> bool
{
	return RemoveGameObject(FindGameObject(objectName));
}

auto Scene::FindGameObject(const std::string& objectName) const -> GameObject*
{
	for (const auto& gameObject : gameObjects)
	{
		if (gameObject->GetName() == objectName)
		{
			return gameObject.get();
		}
	}
	return nullptr;
}

auto Scene::Clear() -> void
{
	gameObjects.clear();
	pendingAdd.clear();
	pendingRemove.clear();
}

auto Scene::Start() -> void
{
	started = true;
	for (const auto& gameObject : gameObjects)
	{
		gameObject->Start();
	}
}

auto Scene::Update(float deltaTime) -> void
{
	if (!started)
	{
		Start();
	}

	updating = true;
	for (const auto& gameObject : gameObjects)
	{
		if (gameObject->IsActive())
		{
			gameObject->Update(deltaTime);
		}
	}
	updating = false;

	FlushPending();
}

auto Scene::Draw(const gep::renderer::renderer_2d& renderer) const -> void
{
	std::vector<const IDrawableComponent*> drawables;
	for (const auto& gameObject : gameObjects)
	{
		if (!gameObject->IsActive())
		{
			continue;
		}
		for (const auto* drawable : gameObject->GetDrawables())
		{
			drawables.push_back(drawable);
		}
	}

	// Lower layers first; objects on the same layer keep their insertion order.
	std::stable_sort(drawables.begin(), drawables.end(),
		[](const IDrawableComponent* a, const IDrawableComponent* b) { return a->GetLayer() < b->GetLayer(); });

	for (const auto* drawable : drawables)
	{
		drawable->Draw(renderer, camera);
	}
}

auto Scene::FlushPending() -> void
{
	for (auto* gameObject : pendingRemove)
	{
		// The object may still be waiting in pendingAdd if it was added and removed in the same frame.
		auto it = std::find_if(pendingAdd.begin(), pendingAdd.end(),
			[gameObject](const auto& p) { return p.get() == gameObject; });
		if (it != pendingAdd.end())
		{
			pendingAdd.erase(it);
		}
		else
		{
			Destroy(gameObject);
		}
	}
	pendingRemove.clear();

	auto toAdd = std::move(pendingAdd);
	pendingAdd.clear();
	for (auto& gameObject : toAdd)
	{
		AddGameObject(std::move(gameObject));
	}
}

auto Scene::Destroy(GameObject* gameObject) -> bool
{
	auto it = std::find_if(gameObjects.begin(), gameObjects.end(),
		[gameObject](const auto& p) { return p.get() == gameObject; });
	if (it == gameObjects.end())
	{
		return false;
	}
	gameObjects.erase(it);
	return true;
}
