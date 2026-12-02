#pragma once
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>
#include "../core/Component.hpp"
#include "Definitions.hpp"
#include "Level.hpp"

class SpriteRenderer;

namespace td
{
	class GameSession;

	// ------------------------------------------------------------------ Health
	// Generic hit points. Knows nothing about enemies; Enemy decides what death means.
	class Health : public IComponent
	{
	public:
		Health(GameObject* owner, float maxHealth) : IComponent(owner), maxHealth(maxHealth), current(maxHealth) {}

		// Returns the damage actually applied.
		float TakeDamage(float amount);
		auto IsDead() const { return current <= 0.f; }
		auto GetCurrent() const { return current; }
		auto GetMax() const { return maxHealth; }
		auto GetFraction() const { return maxHealth > 0.f ? current / maxHealth : 0.f; }

	private:
		float maxHealth;
		float current;
	};

	// ------------------------------------------------------------ PathFollower
	// Moves the owner along a polyline of waypoints at `speed * speedMultiplier`
	// world units per second (frame-rate independent: uses delta time).
	class PathFollower : public IComponent
	{
	public:
		PathFollower(GameObject* owner, const std::vector<glm::vec2>& waypoints, float speed);

		void Update(float deltaTime) override;

		auto SetSpeedMultiplier(float multiplier) { speedMultiplier = multiplier; }
		auto HasReachedEnd() const { return reachedEnd; }
		// Distance travelled along the route; used by towers to target the leading enemy.
		auto GetProgress() const { return travelled; }
		auto GetDirection() const { return direction; }

	private:
		const std::vector<glm::vec2>& waypoints;
		float speed;
		float speedMultiplier = 1.f;
		std::size_t nextWaypoint = 1;
		float travelled = 0.f;
		glm::vec2 direction{ 1.f, 0.f };
		bool reachedEnd = false;
	};

	// ------------------------------------------------------------------- Enemy
	// Gameplay glue shared by all enemy types: applies damage and slows, gives visual
	// hit feedback and reports death / reaching the base to the GameSession.
	class Enemy : public IComponent
	{
	public:
		Enemy(GameObject* owner, GameSession& session, EnemyType type, std::uint32_t id);
		~Enemy() override;

		void Start() override;
		void Update(float deltaTime) override;

		void TakeDamage(float amount);
		void ApplySlow(float factor, float duration);

		// False once the enemy died or reached the base (it is then removed at frame end).
		auto IsActive() const { return !finished; }
		auto GetId() const { return id; }
		auto GetType() const { return type; }
		auto& GetDef() const { return GetEnemyDef(type); }
		auto GetPosition() const -> glm::vec2;
		auto GetProgress() const -> float;

	private:
		GameSession& session;
		EnemyType type;
		std::uint32_t id;
		Health* health = nullptr;
		PathFollower* follower = nullptr;
		SpriteRenderer* body = nullptr;
		glm::vec4 baseColor{ 1.f };
		float slowFactor = 1.f;
		float slowTimer = 0.f;
		float flashTimer = 0.f;
		bool finished = false;
	};

	// --------------------------------------------------------------- HealthBar
	// Draws a small health bar above the owner while it is damaged.
	class HealthBar : public IDrawableComponent
	{
	public:
		HealthBar(GameObject* owner, float width, float yOffset) : IDrawableComponent(owner), width(width), yOffset(yOffset) {}
		void Start() override;
		void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const override;
		int GetLayer() const override;

	private:
		const Health* health = nullptr;
		float width;
		float yOffset;
	};

	// ------------------------------------------------------------------- Tower
	// Shared tower behaviour: finds the enemy furthest along the route inside its range,
	// turns the barrel towards it and fires a projectile whenever the cooldown allows.
	class Tower : public IComponent
	{
	public:
		Tower(GameObject* owner, GameSession& session, TowerType type, TileCoord tile, SpriteRenderer* barrel);

		void Update(float deltaTime) override;

		auto GetType() const { return type; }
		auto& GetDef() const { return GetTowerDef(type); }
		auto GetTile() const { return tile; }
		auto GetSellValue() const { return static_cast<int>(GetDef().cost * SellRefundRatio); }

	private:
		GameSession& session;
		TowerType type;
		TileCoord tile;
		SpriteRenderer* barrel;
		float cooldown = 0.f;
		float recoil = 0.f;
		float aimAngle = 0.f;

		auto FindTarget() const -> Enemy*;
	};

	// -------------------------------------------------------------- Projectile
	// Flies towards its target (or the target's last known position if it died) and
	// asks the GameSession to resolve the hit on arrival.
	class Projectile : public IComponent
	{
	public:
		Projectile(GameObject* owner, GameSession& session, TowerType sourceType, std::uint32_t targetId, glm::vec2 targetPosition);
		void Update(float deltaTime) override;

	private:
		GameSession& session;
		TowerType sourceType;
		std::uint32_t targetId;
		glm::vec2 aimPoint;
	};
}
