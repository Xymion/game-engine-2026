#pragma once

class GameObject;
class Camera;
namespace gep::renderer { class renderer_2d; }

class IComponent
{
public:
	virtual ~IComponent() = default;
	virtual void Start() {}
	virtual void Update(float deltaTime) {}

	inline auto* GetOwner() const { return owner; }

protected:
	IComponent(GameObject* owner) : owner(owner) {}
	GameObject* owner;
};

// A component that renders something. Drawables are sorted by layer before drawing
// (lower layers are drawn first, i.e. appear behind higher layers).
class IDrawableComponent : public IComponent
{
public:
	virtual void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const = 0;
	virtual int GetLayer() const { return 0; }

protected:
	IDrawableComponent(GameObject* owner) : IComponent(owner) {}
};
