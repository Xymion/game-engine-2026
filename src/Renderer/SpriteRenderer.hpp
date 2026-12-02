#pragma once
#include <memory>
#include <string>
#include <glm/glm.hpp>
#include "Texture.hpp"
#include "../core/Component.hpp"

class Camera;
class GameObject;

// Renders a rectangle (textured or flat colored) at the owning GameObject's Transform.
//
// Final on-screen size = size * Transform.Scale, so the sprite size and the
// GameObject scale are independent and both affect the result.
class SpriteRenderer : public IDrawableComponent
{
public:
	explicit SpriteRenderer(
		GameObject* owner,
		glm::vec4 color = glm::vec4(1.0f),
		glm::vec2 size = glm::vec2(1.0f, 1.0f),
		int layer = 0);

	void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const override;

	// Texture ------------------------------------------------------------------
	auto SetTexture(std::shared_ptr<Texture> tex) -> void { texture = std::move(tex); }
	// Loads (or reuses) the texture through the ResourceManager. Returns false on failure.
	auto SetTexture(const std::string& path) -> bool;
	auto RemoveTexture() -> void { texture.reset(); }
	auto HasTexture() const -> bool { return texture != nullptr; }
	auto& GetTexture() const { return texture; }

	// Tint color (RGBA). For untextured sprites this is the fill color.
	auto SetColor(glm::vec4 spriteColor) -> void { color = spriteColor; }
	auto SetColor(glm::vec3 spriteColor) -> void { color = glm::vec4(spriteColor, color.a); }
	auto GetColor() const { return color; }

	// Sprite dimensions in world units (pixels with the default camera), before Transform scale.
	auto SetSize(glm::vec2 newSize) -> void { size = newSize; }
	auto GetSize() const { return size; }

	// Rendering order: lower layers are drawn first (behind higher layers).
	auto SetLayer(int newLayer) -> void { layer = newLayer; }
	int GetLayer() const override { return layer; }

	// Model matrix used for rendering: owner Transform * sprite size.
	auto GetModelMatrix() const -> glm::mat4;

private:
	std::shared_ptr<Texture> texture;
	glm::vec4 color;
	glm::vec2 size;
	int layer;
};
