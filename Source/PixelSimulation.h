#pragma once

#include <vector>
#include <raylib.h>
#include "PhysicsSettings.h"

// Store the pixels color via struct, and simply changes the material of the cell position based on the cell behaviour
class PixelWorld {
public:
	enum Material { STONE, WOOD, SAND, WATER, FIRE, SMOKE, NONE };
	struct Position {
		int x = 0, y = 0;
	};
	struct Cell {
		Material material = Material::NONE;
		Color color{};
		bool updatedThisFrame = false;
		bool onFire = false;
		float lifeLeft = 0.5f;
	};
	struct WorldBounds {
		size_t width = 0, height = 0;
	};
	

	PixelWorld(int width, int height, int pixel_size) : m_width(width), m_height(height), m_pixelSize(pixel_size) {
		// Assign the necessary size
		m_cells.resize(width * height);
	}

	const WorldBounds GetBounds() const { return WorldBounds{ static_cast<size_t>(m_width), static_cast<size_t>(m_height) }; }
	const int GetPixelSize() const { return m_pixelSize; }

	// Instead of storing vector<vector<Cell>>, with this row-major order you can access all the pixels by order,
	// clamping the row size with multiplying y * width
	Cell& At(int x, int y) { return m_cells[y * m_width + x]; }
	const Cell& At(int x, int y) const { return m_cells[y * m_width + x]; }

	bool InWorldBounds(int x, int y) {
		return x >= 0 && x < m_width && y >= 0 && y < m_height;
	}
	bool IsEmpty(int x, int y) {
		return InWorldBounds(x, y) && (CellIsMaterial(m_cells[y * m_width + x], Material::NONE));
	}
	template <size_t N>
	bool CanMoveTo(int x, int y, Material (&materials)[N]) {
		return InWorldBounds(x, y) && CellIsMaterial(At(x, y), materials);
	}

	void Swap(int x1, int y1, int x2, int y2) {
		Cell& A = At(x1, y1);
		std::swap(A, At(x2, y2));
		At(x1, y1).updatedThisFrame = true;
		At(x2, y2).updatedThisFrame = true;
	}

	void UpdateWorld(float deltaTime) {
		for (Cell& cell : m_cells) {
			cell.updatedThisFrame = false;
		}
		// Scan the grid from the bottom right to aboid recalculating falling materials
		for (int y = m_height - 1; y >= 0; y--) {
			for (int x = m_width - 1; x >= 0; x--) {
				Cell& cell = At(x, y);
				if (cell.updatedThisFrame) continue;

				switch (cell.material) {
				case Material::WATER:	UpdateWater(x, y); break;
				case Material::SAND:	UpdateSand(x, y); break;
				case Material::SMOKE:	UpdateSmoke(x, y); break;
				case Material::FIRE:	UpdateFire(x, y, deltaTime); break;
				case Material::WOOD:	UpdateWood(x, y, deltaTime); break;
				default: break;
				}
			}
		}
	}

private:
	void UpdateSand(int x, int y) {
		Material can_pass[] = { Material::NONE, Material::FIRE, Material::WATER, Material::SMOKE };
		// Randomizes if the water will go left or right
		bool leftFirst = GetRandomValue(0, 1) == 0;

		if (CanMoveTo(x, y + 1, can_pass))							Swap(x, y, x, y + 1);
		else if (CanMoveTo(x - 1, y + 1, can_pass) && leftFirst)	Swap(x, y, x - 1, y + 1);
		else if (CanMoveTo(x + 1, y + 1, can_pass) && !leftFirst)	Swap(x, y, x + 1, y + 1);
		// If the positions aren't avaliable makes a fallback without randomization
		else if (CanMoveTo(x - 1, y + 1, can_pass)) Swap(x, y, x - 1, y + 1);
		else if (CanMoveTo(x + 1, y + 1, can_pass)) Swap(x, y, x + 1, y + 1);
	}
	void UpdateWater(int x, int y) {
		Material can_pass[] = { Material::NONE, Material::FIRE, Material::SMOKE };
		if (CanMoveTo(x, y + 1, can_pass))			Swap(x, y, x, y + 1);
		else if (CanMoveTo(x - 1, y + 1, can_pass))	Swap(x, y, x - 1, y + 1);
		else if (CanMoveTo(x + 1, y + 1, can_pass))	Swap(x, y, x + 1, y + 1);
		else if (CanMoveTo(x - 1, y, can_pass))		Swap(x, y, x - 1, y);
		else if (CanMoveTo(x + 1, y, can_pass))		Swap(x, y, x + 1, y);
	}
	void UpdateSmoke(int x, int y) {
		Material can_pass[] = { Material::NONE, Material::FIRE, Material::WATER };

		bool leftFirst = GetRandomValue(0, 1) == 0;

		if (CanMoveTo(x, y - 1, can_pass))							Swap(x, y, x, y - 1);
		else if (CanMoveTo(x + 1, y - 1, can_pass) && leftFirst)	Swap(x, y, x + 1, y - 1);
		else if (CanMoveTo(x - 1, y - 1, can_pass) && !leftFirst)	Swap(x, y, x - 1, y - 1);
		else if (CanMoveTo(x + 1, y - 1, can_pass))					Swap(x, y, x + 1, y - 1);
		else if (CanMoveTo(x - 1, y - 1, can_pass))					Swap(x, y, x - 1, y - 1);
		else if (CanMoveTo(x + 1, y, can_pass) && leftFirst)		Swap(x, y, x + 1, y);
		else if (CanMoveTo(x - 1, y, can_pass) && !leftFirst)		Swap(x, y, x - 1, y);
		else if (CanMoveTo(x + 1, y, can_pass))						Swap(x, y, x + 1, y);
		else if (CanMoveTo(x - 1, y, can_pass))						Swap(x, y, x - 1, y);
		
	}
	void UpdateFire(int x, int y, float deltaTime) {
		int random_x_pos = GetRandomValue(-1, 1);
		int random_y_pos = GetRandomValue(-1, 1);

		Cell& fireCell = At(x, y);
		// Lits fire to nearby wood
		Position pos{ x + random_x_pos, y + random_y_pos };
		if (InWorldBounds(pos.x, pos.y)) {
			Cell& cell = At(x + random_x_pos, y + random_y_pos);
			if (CellIsMaterial(cell, Material::WOOD)) {
				cell.onFire = true;
					// Augment lifetime if it lits wood
				fireCell.lifeLeft += FireStats{}.lifeIncreaseByBurning;
			}
		}

		Position dirs[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
		for (int i = 0; i < 4; i++) {
			int xPos = x + dirs[i].x;
			int yPos = y + dirs[i].y;
			if (InWorldBounds(xPos, yPos)) {
				Cell& cell = At(xPos, yPos);
				if (CellIsMaterial(cell, Material::WATER)) {
					fireCell.lifeLeft = 0;
					cell.material = Material::SMOKE;
					break;
				}
			}
		}

		// Decrease lifetime during time
		fireCell.lifeLeft -= deltaTime;
		if (fireCell.lifeLeft <= 0) {
			fireCell.lifeLeft = 0;
			fireCell.material = Material::NONE;
		}
	}
	void UpdateWood(int x, int y, float deltaTime) {
		Cell& cell = At(x, y);
		if (cell.onFire) {
			cell.lifeLeft -= deltaTime;
			if (cell.lifeLeft <= 0) {
				cell.lifeLeft = 1;
				cell.material = Material::FIRE;
			}
		}
	}

	// Compare methods
	bool CellIsMaterial(Cell& cell, Material mat) {
		return cell.material == mat;
	}
	template <size_t N>
	bool CellIsMaterial(const Cell& cell, const Material (&mats)[N]) {
		for (size_t i = 0; i < N; i++) {
			if (cell.material == mats[i])
				return true;
		}
		return false;
	}

	int m_width = -1, m_height = -1;
	int m_pixelSize = -1;
	// This will be used with row-major order
	std::vector<Cell> m_cells;

	// Pixel stats
	struct FireStats {
		float lifeIncreaseByBurning = 0.25f;
		float lifeDecreaseByWater = 0.25f;
	};
};