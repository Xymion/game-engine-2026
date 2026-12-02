#include "SpriteRenderer.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include "../core/ResourceManager.hpp"
#include "../core/GameObject.hpp"
#include "Renderer_2d.hpp"
#include "Camera.hpp"

SpriteRenderer::SpriteRenderer(GameObject* owner, glm::vec4 spriteColor, glm::vec2 spriteSize, int spriteLayer)
	: IDrawableComponent(owner),
	color(spriteColor),
	size(spriteSize),
	layer(spriteLayer)
{
}

auto SpriteRenderer::SetTexture(const std::string& path) -> bool
{
	auto loaded = ResourceManager::Instance().LoadTexture(path);
	if (!loaded)
	{
		return false;
	}
	texture = std::move(loaded);
	return true;
}

auto SpriteRenderer::GetModelMatrix() const -> glm::mat4
{
	return glm::scale(owner->GetTransform().GetMatrix(), glm::vec3(size, 1.0f));
}

void SpriteRenderer::Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const
{
	renderer.draw_quad(texture.get(), GetModelMatrix(), color, camera);
}
