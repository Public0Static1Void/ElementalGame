#pragma once
#include "Object.h"
#include <raylib.h>
#include <memory>
#include <vector>

namespace ObjectRenderer {
	inline void DrawObject(const Object& object) {
		Vector2 pos = object.GetPosition(), size = object.GetSize();
		DrawRectangle(static_cast<size_t>(pos.x), static_cast<size_t>(pos.y), static_cast<size_t>(size.x), static_cast<size_t>(size.y), object.GetColor());
	}

	inline void DrawMultipleObjects(const std::vector<std::unique_ptr<Object>>& objects) {
		for (auto& ob : objects)
			DrawObject(*ob);
	}
}