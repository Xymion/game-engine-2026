#pragma once
#include <string>
#include "../core/Component.hpp"
#include "../core/GameObject.hpp"

// Simple component used to demonstrate and verify the component system.
// Counts how often it was updated and how much time it accumulated.
class TestComponent : public IComponent
{
public:
	explicit TestComponent(GameObject* owner, std::string label = "Test")
		: IComponent(owner), label(std::move(label))
	{
		++liveInstances;
	}

	~TestComponent() override { --liveInstances; }

	void Update(float deltaTime) override
	{
		++updateCount;
		accumulatedTime += deltaTime;
	}

	auto GetUpdateCount() const { return updateCount; }
	auto GetAccumulatedTime() const { return accumulatedTime; }
	auto& GetLabel() const { return label; }

	// Number of TestComponents currently alive (used to show automatic destruction).
	static inline int liveInstances = 0;

private:
	std::string label;
	int updateCount = 0;
	float accumulatedTime = 0.f;
};

// A second, unrelated component type, used to show that one GameObject can hold
// several components of different types.
class HealthComponent : public IComponent
{
public:
	HealthComponent(GameObject* owner, int maxHealth) : IComponent(owner), health(maxHealth), maxHealth(maxHealth) {}

	void Update(float deltaTime) override
	{
		regenTimer += deltaTime;
		if (regenTimer >= 1.f && health < maxHealth)
		{
			++health;
			regenTimer = 0.f;
		}
	}

	auto TakeDamage(int amount) { health = health > amount ? health - amount : 0; }
	auto GetHealth() const { return health; }

private:
	int health;
	int maxHealth;
	float regenTimer = 0.f;
};
