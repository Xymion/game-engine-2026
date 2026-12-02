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
	glm::mat4 model = owner->GetTransform().GetMatrix();
	if (localRotation != 0.0f)
	{
		model = glm::rotate(model, localRotation, glm::vec3(0.0f, 0.0f, 1.0f));
	}
	if (localOffset != glm::vec2(0.0f))
	{
		model = glm::translate(model, glm::vec3(localOffset, 0.0f));
	}
	return glm::scale(model, glm::vec3(size, 1.0f));
}

void SpriteRenderer::Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const
{
	if (!visible)
	{
		return;
	}
	renderer.draw_quad(texture.get(), GetModelMatrix(), color, camera);
}
