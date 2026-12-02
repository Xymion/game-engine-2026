#pragma once
//#include <nlohmann/json_fwd.hpp>

class GameObject;
class Camera;

class IComponent
{
public:
	virtual ~IComponent() = default;
	virtual void Start() {}
	virtual void Update(float deltaTime) {}
	//virtual void Deserialize(const nlohmann::json& serializedData) = 0;

protected:
	IComponent(GameObject* owner) : owner(owner) {}
	GameObject* owner;
};

class IDrawableComponent : public IComponent
{
public:
	virtual void Draw(const Camera& camera) const = 0;

protected:
	IDrawableComponent(GameObject* owner) : IComponent(owner) {}
};