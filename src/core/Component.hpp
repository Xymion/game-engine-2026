#pragma once

class GameObject;
class Camera;
namespace gep::renderer { class renderer_2d; }

// Base class of every component.
//
// A component is created and owned by its GameObject (GameObject::AddComponent,
// stored as std::unique_ptr). The owner pointer is non-owning: the GameObject
// controls the component's lifetime, so a component never outlives its owner
// and must never be deleted manually.
class IComponent
{
public:
	virtual ~IComponent() = default;

	IComponent(const IComponent&) = delete;
	IComponent& operator=(const IComponent&) = delete;

	// Called once before the first update (when the owning object is started by a Scene).
	virtual void Start() {}
	// Called every frame through the owning GameObject.
	virtual void Update(float deltaTime) {}

	// The GameObject this component is attached to (non-owning).
	inline GameObject* GetOwner() const { return owner; }

protected:
	explicit IComponent(GameObject* owner) : owner(owner) {}
	GameObject* owner; // non-owning
};

// A component that renders something. Drawables are sorted by layer before drawing
// (lower layers are drawn first, i.e. appear behind higher layers).
class IDrawableComponent : public IComponent
{
public:
	virtual void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const = 0;
	virtual int GetLayer() const { return 0; }

protected:
	explicit IDrawableComponent(GameObject* owner) : IComponent(owner) {}
};
