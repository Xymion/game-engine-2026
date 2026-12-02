#pragma once
#include <memory>
//#include <nlohmann/json_fwd.hpp>
#include <glm/fwd.hpp>
#include "Texture.hpp"
#include "../Core/Component.hpp"

class shader;
class Camera;
class GameObject;


class SpriteRenderer : public IDrawableComponent
{
public:
	SpriteRenderer(
		GameObject* owner,
		glm::vec3 spriteColor,
		glm::vec2 size);

	void Draw(const Camera& camera) const override;
	//void Deserialize(const nlohmann::json& serializedData) override;

	auto SetTexture(std::shared_ptr<Texture> tex) -> void;
	auto SetSize(glm::vec2 size) -> void;
	inline auto SetColor(glm::vec3 spriteColor) { color = spriteColor; }

private:
	unsigned int flatVao;
	unsigned int texVao;
	std::shared_ptr<Texture> texture;
	std::shared_ptr<shader> _shader;

	glm::vec3 color;
	glm::vec2 size;

	auto InitRenderer() -> void;
	auto InitFlatColorShader() -> void;
	auto InitTextureShader() -> void;
};