#pragma once
#include <raylib.h>
#include <vector>
#include <iostream>
#include <memory>

#include "ObjectTransform.h"
#include "PhysicsComponent.h"

class Object {
public:
	struct Action {
		enum Type { MOVE, LAST_NO_USE };
		Type type = Type::LAST_NO_USE;

		Vector2 dir{};
	};

	Object(Vector2 position, Vector2 size, Color col);
	virtual ~Object() = default;

	virtual Action Decide() = 0;
	void Act(Action action, float deltaTime);

	Vector2 GetPosition() const { return objectTransform.position; }
	Vector2 GetSize() const { return objectTransform.size; }
	Color GetColor() const { return m_base_color; }

	void SetCurrentAction(Action new_action) {
		m_current_action = new_action;
	}

	void SetObjectId(size_t new_id) { m_id = new_id; }
	const size_t GetObjectID() const { return m_id; }
	/// <summary>
	/// Set if the object is affected with input
	/// </summary>
	void SetMoving(bool v) { m_isMoving = v; }
	const bool IsMoving() const { return m_isMoving; }

	ObjectTransform objectTransform;
	PhysicsComponent* physics = nullptr;

private:
	Color m_base_color;

	Action m_current_action{};

	size_t m_id = static_cast<size_t>(-1);

	bool m_isMoving = false;
};