#pragma once
#include <glm/glm.hpp>
#include "../core/Component.hpp"
#include "Timer.hpp"

namespace td
{
	class TowerDefenseGame;
	class Unit;

	// Turret types. Both use the same Turret component; only these numbers differ.
	struct TurretType
	{
		const char* name;
		int cost;
		int damage;           // per projectile
		float range;          // tiles
		float reloadTime;     // seconds between shots
		float turnSpeed;      // radians per second
		glm::vec4 color;
	};

	inline const TurretType TurretGun{ "GUN", 40, 1, 2.5f, 0.4f, 6.f, { 0.3f, 0.3f, 0.35f, 1.f } };
	inline const TurretType TurretCannon{ "CANNON", 90, 5, 4.f, 1.5f, 2.5f, { 0.55f, 0.3f, 0.15f, 1.f } };

	// A turret (the tutorial's Turret class as a component). It keeps the closest unit in
	// range as its target, turns its barrel towards it and shoots a projectile when it
	// points at the target and the reload timer has run out.
	class Turret : public IComponent
	{
	public:
		Turret(GameObject* owner, TowerDefenseGame& game, const TurretType& type, glm::ivec2 tile, GameObject* barrel);

		void Update(float dT) override;

		glm::ivec2 GetTile() const { return tile; }
		GameObject* GetBarrel() const { return barrel; }
		const TurretType& GetType() const { return type; }

	private:
		TowerDefenseGame& game;
		const TurretType& type;
		glm::ivec2 tile;
		glm::vec2 pos;                // tile units
		GameObject* barrel;           // separate object so it can rotate on its own
		float angle = 0.f;            // radians, in tile space (y down)
		Unit* unitTarget = nullptr;   // checked against the game's unit list every frame
		Timer timerWeapon;

		Unit* FindEnemyUnit() const;
		bool UpdateAngle(float dT);
		void UpdateBarrel();
	};
}
