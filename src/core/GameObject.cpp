#include "GameObject.hpp"
#include "../Renderer/Camera.hpp"
#include "../Renderer/Renderer_2d.hpp"

auto GameObject::Start() -> void
{
	if (started)
	{
		return;
	}
	started = true;
	for (const auto& component : components)
	{
		component->Start();
	}
}

auto GameObject::Update(float deltaTime) -> void
{
	if (!started)
	{
		Start();
	}
	for (const auto& component : components)
	{
		component->Update(deltaTime);
	}
}

auto GameObject::Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const -> void
{
	for (const auto* drawableComponent : drawableComponents)
	{
		drawableComponent->Draw(renderer, camera);
	}
}
