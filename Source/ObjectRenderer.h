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

/// <summary>
/// This renderer is used for the pixel world simulation, and avoids making a draw call for every pixel, enabling bigger pixel maps
/// </summary>
class WorldRenderer {
public:
	/*
	Without explicit this constructor can be used with implicit conversions, with the chance that the conversion returns invalid data
	Explicit makes the type be PixelWorld or it won't compile
	*/
	explicit WorldRenderer(const PixelWorld& pixelWorld) {
		PixelWorld::WorldBounds bounds = pixelWorld.GetBounds();
		m_pixelColors.resize(bounds.height * bounds.width);

		Image img = GenImageColor(bounds.width, bounds.height, BLANK);
		m_texture = LoadTextureFromImage(img);
		UnloadImage(img);
	}
	~WorldRenderer() {
		// Unloads the texture when the class is deleted
		UnloadTexture(m_texture);
	}

	// As the class has a texture, it must be disallowed that the class can be copied, as a copy can try to unload the same texture twice
	WorldRenderer(const WorldRenderer&) = delete;
	WorldRenderer& operator=(const WorldRenderer&) = delete;

	void Draw(const PixelWorld& pixelWorld) {
		// With static this variable gets created only once at the first call, avoiding recreating it every time the function will be called
		static const Color colors[] = { GRAY, BROWN, YELLOW, BLUE, RED, LIGHTGRAY, BLANK };

		PixelWorld::WorldBounds bounds = pixelWorld.GetBounds();
		for (size_t y = 0; y < bounds.height; y++) {
			for (size_t x = 0; x < bounds.width; x++) {
				m_pixelColors[y * bounds.width + x] = pixelWorld.GetData(pixelWorld.At(x, y).material).color;
			}
		}

		// Data returns the pointer to the vector, this works because Vector guarantees that the elements are contiguous in memory (memory1 | memory2 | ...)
		// In conclusion, it tells raylib where the colors start
		UpdateTexture(m_texture, m_pixelColors.data());

		Rectangle src{ 0, 0, (float)m_texture.width, (float)m_texture.height };
		Rectangle dst{ 0, 0, (float)m_texture.width * pixelWorld.GetPixelSize(), (float)m_texture.height * pixelWorld.GetPixelSize() };

		DrawTexturePro(m_texture, src, dst, {0, 0}, 0.0f, WHITE);

		int chunk_size = pixelWorld.CHUNK_SIZE * pixelWorld.GetPixelSize();
		for (int y = 0; y < pixelWorld.m_chunkSize.height; y++) {
			for (int x = 0; x < pixelWorld.m_chunkSize.width; x++) {	
				Color col = RED;
				if (pixelWorld.m_activeChunks[y * pixelWorld.m_chunkSize.width + x] != 0) {
					col = GREEN;
				}
				DrawRectangleLines(x * chunk_size, y * chunk_size, chunk_size, chunk_size, col);
			}
		}
	}

private:
	std::vector<Color> m_pixelColors;
	Texture2D m_texture{};
};