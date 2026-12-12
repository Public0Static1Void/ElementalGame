#include "ObjectCollisions.h"
#include "Object.h"

bool ObjectCollisions::CheckCollision(const Object& A, const Object& B)
{
	ObjectTransform transformA = A.objectTransform, transformB = B.objectTransform;
	return (
		transformA.position.x < transformB.position.x + transformB.size.x
		&& transformA.position.x + transformA.size.x > transformB.position.x
		&& transformA.position.y < transformB.position.y + transformB.size.y
		&& transformA.position.y + transformA.size.y > transformB.position.y
		);
}

void ObjectCollisions::ResolveCollision(Object& A, const Object& B)
{
	// Store if A has physics
	bool AhasPhysics = A.physics != nullptr;
	bool BhasPhysics = B.physics != nullptr;

	Vector2 diff = (B.objectTransform.position + B.objectTransform.size / 2.0f) - (A.objectTransform.position + A.objectTransform.size / 2.0f);
	// Calculate the horizontal and vertical penetration
	float penetration_x = std::min(A.objectTransform.position.x + A.objectTransform.size.x, B.objectTransform.position.x + B.objectTransform.size.x) - std::max(A.objectTransform.position.x, B.objectTransform.position.x);
	float penetration_y = std::min(A.objectTransform.position.y + A.objectTransform.size.y, B.objectTransform.position.y + B.objectTransform.size.y) - std::max(A.objectTransform.position.y, B.objectTransform.position.y);

	Vector2 collision_dir{};

	// Now resolve for the shortest path to avoid the collision
		// Resolve horizontally
	if ((AhasPhysics && !BhasPhysics) || (!AhasPhysics && !BhasPhysics)) {
		if (penetration_x < penetration_y) {
			// The object is at the left
			if (A.objectTransform.position.x < B.objectTransform.position.x) {
				A.objectTransform.position.x -= penetration_x;
				collision_dir.x = 1;
			}
			else {
				A.objectTransform.position.x += penetration_x;
				collision_dir.x = -1;
			}
		}
		// Resolve vertically
		else {
			// The object is above
			if (A.objectTransform.position.y < B.objectTransform.position.y) {
				A.objectTransform.position.y -= penetration_y;
				collision_dir.y = 1;
			}
			else {
				A.objectTransform.position.y += penetration_y;
				collision_dir.y = -1;
			}
		}
	}
	

	if (AhasPhysics) {
		float bounced_speed_x = collision_dir.x * (A.physics->velocity.x * -A.physics->m_bounciness);
		float bounced_speed_y = -A.physics->m_bounciness * collision_dir.y * (A.physics->velocity.y > 0.2f ? A.physics->velocity.y : 0.0f);

		if (std::abs(A.physics->velocity.x) > 0.1f && collision_dir.x != 0) {
			A.physics->velocity.x = bounced_speed_x;
		}
		if (std::abs(A.physics->velocity.y) > 0.1f && collision_dir.y != 0) {
			A.physics->velocity.y = bounced_speed_y;
		}
	}
}