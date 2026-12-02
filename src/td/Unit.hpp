#pragma once
#include <glm/glm.hpp>
#include "../core/Component.hpp"
#include "Timer.hpp"

class SpriteRenderer;

namespace td
{
	class TowerDefenseGame;

	// Enemy types. Both use the same Unit component; only these numbers differ.
	struct UnitType
	{
		const char* name;
		int healthMax;
		float speed;      // tiles per second
		float size;       // in tiles
		int reward;       // gold for killing it
		int livesCost;    // lives lost when it reaches the target
		glm::vec4 color;
		const char* texture; // nullptr = plain colored square
	};

	inline const UnitType UnitSoldier{ "SOLDIER", 5, 1.8f, 0.45f, 4, 1, { 0.85f, 0.25f, 0.2f, 1.f }, nullptr };
	inline const UnitType UnitTank{ "TANK", 30, 1.0f, 0.7f, 12, 3, { 1.f, 0.85f, 0.6f, 1.f }, "assets/awesomeface.png" };

	// An enemy unit (the tutorial's Unit class as a component). Follows the level's flow
	// field to the target, waits instead of walking into the unit in front of it, and turns
	// red for a moment when hurt.
	class Unit : public IComponent
	{
	public:
		Unit(GameObject* owner, TowerDefenseGame& game, const UnitType& type);

		void Start() override;
		void Update(float dT) override;

		bool IsAlive() const { return healthCurrent > 0; }
		bool ReachedTarget() const { return reachedTarget; }
		bool CheckOverlap(glm::vec2 posOther, float sizeOther) const;
		void RemoveHealth(int damage);

		glm::vec2 GetPos() const { return pos; }
		float GetHealthFraction() const { return static_cast<float>(healthCurrent) / type.healthMax; }
		const UnitType& GetType() const { return type; }

	private:
		TowerDefenseGame& game;
		const UnitType& type;
		SpriteRenderer* sprite = nullptr;

		glm::vec2 pos;              // tile units
		int healthCurrent;
		bool reachedTarget = false;
		Timer timerJustHurt{ 0.15f };
	};
}
