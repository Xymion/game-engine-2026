#pragma once
#include <string>
#include <glm/glm.hpp>
#include "../core/Component.hpp"

class Scene;
class SpriteRenderer;

// Short-lived visual feedback. Each effect is a GameObject in the Scene that removes
// itself through Scene::RemoveGameObject once its lifetime is over.
namespace td
{
	// Rotates the owner continuously (spawn portal, runner enemies).
	class Spinner : public IComponent
	{
	public:
		Spinner(GameObject* owner, float radiansPerSecond) : IComponent(owner), speed(radiansPerSecond) {}
		void Update(float deltaTime) override;

	private:
		float speed;
	};

	// Animates the owner's first SpriteRenderer: moves with a velocity, interpolates the
	// size, fades the alpha to zero, then removes the owner from the scene.
	class Effect : public IComponent
	{
	public:
		struct Params
		{
			float lifetime = 0.4f;
			glm::vec2 velocity{ 0.f };
			float startSize = 10.f;
			float endSize = 10.f;
			float spin = 0.f;
			float drag = 0.f; // velocity damping per second (0..)
		};

		Effect(GameObject* owner, Scene& scene, const Params& params);
		void Start() override;
		void Update(float deltaTime) override;

	private:
		Scene& scene;
		Params params;
		SpriteRenderer* sprite = nullptr;
		glm::vec4 baseColor{ 1.f };
		float age = 0.f;
	};

	// Text that rises and fades (gold rewards, lost lives). Drawn with the bitmap font.
	class FloatingText : public IDrawableComponent
	{
	public:
		FloatingText(GameObject* owner, Scene& scene, std::string text, glm::vec4 color, float scale = 2.f, float lifetime = 0.9f);
		void Update(float deltaTime) override;
		void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const override;
		int GetLayer() const override;

	private:
		Scene& scene;
		std::string text;
		glm::vec4 color;
		float scale;
		float lifetime;
		float age = 0.f;
	};
}
