#pragma once

class Object;

namespace ObjectCollisions {
	bool CheckCollision(const Object& A, const Object& B);
	void ResolveCollision(Object& A, const Object& B);
}