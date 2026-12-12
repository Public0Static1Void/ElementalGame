#include "Player.h"
#include <raylib.h>

Object::Action Player::Decide() {
	Action ac{};
	Vector2 dir{ 0, 0 };

	bool isMoving = false;

	if (IsKeyDown(KEY_A)) {
		physics->velocity.x -= 0.05f;
		isMoving = true;
	}
	else if (IsKeyDown(KEY_D)) {
		physics->velocity.x += 0.05f;
		isMoving = true;
	}
		// Set if the object has an active input
	SetMoving(isMoving);

	dir.x = physics->velocity.x;
	dir.y = physics->velocity.y;

	ac = { Object::Action::Type::MOVE, dir };
	SetCurrentAction(ac);
	return ac;
}