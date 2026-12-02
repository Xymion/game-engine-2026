#include "Turret.hpp"
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include "../core/GameObject.hpp"
#include "TowerDefenseGame.hpp"

namespace td
{
	Turret::Turret(GameObject* owner, TowerDefenseGame& game, const TurretType& type, glm::ivec2 tile, GameObject* barrel)
		: IComponent(owner), game(game), type(type), tile(tile), pos(Level::TileCenter(tile.x, tile.y)),
		  barrel(barrel), timerWeapon(type.reloadTime)
	{
		UpdateBarrel();
	}

	void Turret::Update(float dT)
	{
		timerWeapon.CountDown(dT);

		// Forget the target if it is gone, dead or out of range.
		if (unitTarget && (!game.IsUnitActive(unitTarget) || glm::length(unitTarget->GetPos() - pos) > type.range))
			unitTarget = nullptr;

		if (!unitTarget)
			unitTarget = FindEnemyUnit();

		// Shoot when the barrel points at the target and the weapon has reloaded.
		if (UpdateAngle(dT) && timerWeapon.TimeIsZero())
		{
			glm::vec2 direction(std::cos(angle), std::sin(angle));
			game.AddProjectile(pos + direction * 0.4f, direction, type.damage);
			timerWeapon.ResetToMax();
		}
		UpdateBarrel();
	}

	Unit* Turret::FindEnemyUnit() const
	{
		// The closest unit within range.
		Unit* closest = nullptr;
		float distanceClosest = 0.f;
		for (Unit* unit : game.GetUnits())
		{
			float distance = glm::length(unit->GetPos() - pos);
			if (unit->IsAlive() && distance <= type.range && (!closest || distance < distanceClosest))
			{
				closest = unit;
				distanceClosest = distance;
			}
		}
		return closest;
	}

	bool Turret::UpdateAngle(float dT)
	{
		// Rotate towards the target at turnSpeed; returns true when pointing at it.
		if (!unitTarget) return false;

		glm::vec2 toTarget = unitTarget->GetPos() - pos;
		float angleTarget = std::atan2(toTarget.y, toTarget.x);
		float angleDiff = std::remainder(angleTarget - angle, glm::two_pi<float>()); // -pi..pi
		float angleMove = type.turnSpeed * dT;
		if (std::abs(angleDiff) <= angleMove)
		{
			angle = angleTarget;
			return true;
		}
		angle += std::copysign(angleMove, angleDiff);
		return false;
	}

	void Turret::UpdateBarrel()
	{
		// Tile space has y down, world space y up: the world angle is -angle.
		glm::vec2 direction(std::cos(angle), std::sin(angle));
		barrel->GetTransform().Position = Level::TileToWorld(pos + direction * 0.25f);
		barrel->GetTransform().Rotation = glm::angleAxis(-angle, glm::vec3(0.f, 0.f, 1.f));
	}
}
