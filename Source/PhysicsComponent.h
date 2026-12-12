#pragma once
#include <raylib.h>

class Object;

class PhysicsComponent {
public:
	PhysicsComponent(Object* vinculed_object);
	~PhysicsComponent();

	void SetGroundFriction(float v) { m_ground_friction = v; }

	void UpdatePhysics(float deltaTime);

	void SetGrounded(bool v) { m_onGround = v; }
	const bool OnGround() const { return m_onGround; }

	Vector2 velocity{};

	float m_ground_friction = 0.95f;
	float m_bounciness = 0.5f;
private:
	Object* m_vinculed_object;

	bool m_onGround = false;
};