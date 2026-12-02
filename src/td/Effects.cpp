#include "Effects.hpp"
#include <algorithm>
#include "../core/GameObject.hpp"
#include "../core/Scene.hpp"
#include "../Renderer/BitmapFont.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "Layers.hpp"

namespace td
{
	void Spinner::Update(float deltaTime)
	{
		auto& rotation = owner->GetTransform().Rotation;
		rotation = glm::angleAxis(speed * deltaTime, glm::vec3(0.f, 0.f, 1.f)) * rotation;
	}

	Effect::Effect(GameObject* owner, Scene& scene, const Params& params)
		: IComponent(owner), scene(scene), params(params)
	{
	}

	void Effect::Start()
	{
		sprite = owner->GetComponent<SpriteRenderer>();
		if (sprite)
		{
			baseColor = sprite->GetColor();
			sprite->SetSize(glm::vec2(params.startSize));
		}
	}

	void Effect::Update(float deltaTime)
	{
		if (!sprite) Start();

		age += deltaTime;
		const float t = std::clamp(age / params.lifetime, 0.f, 1.f);

		auto& transform = owner->GetTransform();
		transform.Position += glm::vec3(params.velocity * deltaTime, 0.f);
		params.velocity *= std::max(0.f, 1.f - params.drag * deltaTime);
		if (params.spin != 0.f)
		{
			transform.Rotation = glm::angleAxis(params.spin * deltaTime, glm::vec3(0.f, 0.f, 1.f)) * transform.Rotation;
		}

		if (sprite)
		{
			const float size = params.startSize + (params.endSize - params.startSize) * t;
			sprite->SetSize(glm::vec2(size));
			sprite->SetColor(glm::vec4(glm::vec3(baseColor), baseColor.a * (1.f - t)));
		}

		if (age >= params.lifetime)
		{
			scene.RemoveGameObject(owner);
		}
	}

	FloatingText::FloatingText(GameObject* owner, Scene& scene, std::string text, glm::vec4 color, float scale, float lifetime)
		: IDrawableComponent(owner), scene(scene), text(std::move(text)), color(color), scale(scale), lifetime(lifetime)
	{
	}

	void FloatingText::Update(float deltaTime)
	{
		age += deltaTime;
		owner->GetTransform().Position.y += 40.f * deltaTime;
		if (age >= lifetime)
		{
			scene.RemoveGameObject(owner);
		}
	}

	void FloatingText::Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const
	{
		const float alpha = 1.f - std::clamp((age - lifetime * 0.5f) / (lifetime * 0.5f), 0.f, 1.f);
		const auto& position = owner->GetTransform().Position;
		gep::renderer::font::DrawTextCentered(renderer, camera, text, glm::vec2(position),
			scale, glm::vec4(glm::vec3(color), color.a * alpha), true);
	}

	int FloatingText::GetLayer() const
	{
		return Layer::FloatingText;
	}
}
