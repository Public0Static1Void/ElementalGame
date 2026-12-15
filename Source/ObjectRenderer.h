#pragma once
#include "Object.h"
#include "PixelSimulation.h"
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

namespace WorldRenderer {
	inline void DrawWorldSimulation(PixelWorld& worldSimulation) {
		int pixelSize = worldSimulation.GetPixelSize();
		PixelWorld::WorldBounds world_bounds = worldSimulation.GetBounds();
		for (size_t y = 0; y < world_bounds.height; y++) {
			for (size_t x = 0; x < world_bounds.width; x++) {
				Color col{};

				PixelWorld::Material mat = worldSimulation.At(x, y).material;
				switch (mat) {
				case PixelWorld::Material::STONE: col = GRAY; break;
				case PixelWorld::Material::WOOD: col = BROWN; break;
				case PixelWorld::Material::WATER: col = BLUE; break;
				case PixelWorld::Material::FIRE: col = RED; break;
				case PixelWorld::Material::SAND: col = YELLOW; break;
				case PixelWorld::Material::SMOKE: col = LIGHTGRAY; break;
				}

				DrawRectangle(x * pixelSize, y * pixelSize, pixelSize, pixelSize, col);
			}
		}
	}
}