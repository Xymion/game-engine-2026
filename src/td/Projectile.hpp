#pragma once
#include <glm/glm.hpp>
#include "../core/Component.hpp"

namespace td
{
	class TowerDefenseGame;

	// A projectile flies in a straight line (as in the tutorial) and damages the first
	// unit it touches. It is removed when it hits something or has flown too far.
	class Projectile : public IComponent
	{
	public:
		Projectile(GameObject* owner, TowerDefenseGame& game, glm::vec2 pos, glm::vec2 directionNormal, int damage);

		void Update(float dT) override;
		bool IsFinished() const { return collisionOccurred; }

	private:
		static constexpr float Speed = 10.f;            // tiles per second
		static constexpr float Size = 0.2f;             // tiles
		static constexpr float DistanceTraveledMax = 12.f;

		TowerDefenseGame& game;
		glm::vec2 pos, directionNormal;
		int damage;
		float distanceTraveled = 0.f;
		bool collisionOccurred = false;
	};
}
