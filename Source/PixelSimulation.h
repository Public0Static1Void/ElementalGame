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
		std::uint32_t lastComputedFrame = 0;
		bool onFire = false;
		float startLife = 0.5f;
		float lifeLeft = 0.5f;
	};
	struct WorldBounds {
		size_t width = 0, height = 0;
	};
	

	PixelWorld(int width, int height, int pixel_size) : m_width(width), m_height(height), m_pixelSize(pixel_size) {
		// Assign the necessary size
		m_cells.resize(width * height);
		std::cout << sizeof(PixelWorld::Cell) << " bytes\n";

		// Assign the chunks size
		m_chunkSize.width = (width + CHUNK_SIZE - 1) / CHUNK_SIZE;
		m_chunkSize.height = (height + CHUNK_SIZE - 1) / CHUNK_SIZE;
			// Start with all the chunks active
		m_activeChunks.assign(m_chunkSize.width * m_chunkSize.height, 1);
		m_nextChunks.assign(m_chunkSize.width * m_chunkSize.height, 1);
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
	/// <summary>
	/// Checks if the cell is water and if it was moved this frame
	/// </summary>
	bool CanPushWater(int x, int y) {
		return InWorldBounds(x, y) && CellIsMaterial(At(x, y), Material::WATER) && At(x, y).lastComputedFrame != m_currentFrame;
	}

	void Swap(int x1, int y1, int x2, int y2) {
		Cell& A = At(x1, y1);
		std::swap(A, At(x2, y2));
		At(x1, y1).lastComputedFrame = m_currentFrame;
		At(x2, y2).lastComputedFrame = m_currentFrame;
		WakeAround(x1, y1);
		WakeAround(x2, y2);
	}

	void UpdateWorld(float deltaTime) {
		double start = GetTime();

		std::swap(m_activeChunks, m_nextChunks);
		std::fill(m_nextChunks.begin(), m_nextChunks.end(), 0);

		// Scan the grid from the bottom right to aboid recalculating falling materials
		for (int y = m_height - 1; y >= 0; y--) {
			for (int chunk_x = m_chunkSize.width - 1; chunk_x >= 0; chunk_x--) {
				// Skip unactive chunks
				if (!m_activeChunks[(y / CHUNK_SIZE) * m_chunkSize.width + chunk_x])
					continue;

				// Only check the chunk row
				int startX = chunk_x * CHUNK_SIZE;
				int endX = std::min(startX + CHUNK_SIZE, m_width);
				for (int x = endX - 1; x >= startX; x--) {
					Cell& cell = At(x, y);
					if (cell.lastComputedFrame == m_currentFrame) continue;

					switch (cell.material) {
					case Material::WATER:	UpdateWater(x, y); break;
					case Material::SAND:	UpdateSand(x, y); break;
					case Material::SMOKE:	UpdateSmoke(x, y, deltaTime); break;
					case Material::FIRE:	UpdateFire(x, y, deltaTime); break;
					case Material::WOOD:	UpdateWood(x, y, deltaTime); break;
					default: break;
					}
				}
			}
			
		}
		m_currentFrame++;

		double simulationTime = GetTime() - start;
		std::cout
			<< "Simulation: " << simulationTime * 1000 << " ms\n";
	}

private:
	void UpdateSand(int x, int y) {
		Material can_pass[] = { Material::NONE, Material::FIRE, Material::SMOKE };

		// Straight down
		if (CanMoveTo(x, y + 1, can_pass) || CanPushWater(x, y + 1)) {
			Swap(x, y, x, y + 1);
			return;
		}
		
		// Diagonals
		bool submerged = At(x, y - 1).material == Material::WATER;
		int dir = GetRandomValue(0, 1) == 0 ? -1 : 1;
		for (int side : { dir, -dir }) {
			if (CanMoveTo(x + side, y + 1, can_pass) || (submerged && CanPushWater(x + side, y + 1))) {
				Swap(x, y, x + side, y + 1);
				return;
			}
		}
	}
	void UpdateWater(int x, int y) {
		Material can_pass[] = { Material::NONE, Material::FIRE, Material::SMOKE };
		if (CanMoveTo(x, y + 1, can_pass))			Swap(x, y, x, y + 1);
		else if (CanMoveTo(x - 1, y + 1, can_pass))	Swap(x, y, x - 1, y + 1);
		else if (CanMoveTo(x + 1, y + 1, can_pass))	Swap(x, y, x + 1, y + 1);
		else if (CanMoveTo(x - 1, y, can_pass))		Swap(x, y, x - 1, y);
		else if (CanMoveTo(x + 1, y, can_pass))		Swap(x, y, x + 1, y);
	}
	void UpdateSmoke(int x, int y, float deltaTime) {
		WakeAround(x, y);

		Material can_pass_vertically[] = { Material::NONE, Material::FIRE, Material::WATER };
		Material can_pass_horizontally[] = { Material::NONE, Material::FIRE }; // To avoid swaping with water when it can't go up

		bool leftFirst = GetRandomValue(0, 1) == 0;
		int rand_offset = GetRandomValue(-1, 1);

		if (CanMoveTo(x + rand_offset, y - 1, can_pass_vertically))				Swap(x, y, x + rand_offset, y - 1);
		else if (CanMoveTo(x + 1, y - 1, can_pass_vertically) && leftFirst)		Swap(x, y, x + 1, y - 1);
		else if (CanMoveTo(x - 1, y - 1, can_pass_vertically) && !leftFirst)	Swap(x, y, x - 1, y - 1);
		else if (CanMoveTo(x + 1, y - 1, can_pass_vertically))					Swap(x, y, x + 1, y - 1);
		else if (CanMoveTo(x - 1, y - 1, can_pass_vertically))					Swap(x, y, x - 1, y - 1);
		else if (CanMoveTo(x + 1, y, can_pass_horizontally) && leftFirst)		Swap(x, y, x + 1, y);
		else if (CanMoveTo(x - 1, y, can_pass_horizontally) && !leftFirst)		Swap(x, y, x - 1, y);
		else if (CanMoveTo(x + 1, y, can_pass_horizontally))					Swap(x, y, x + 1, y);
		else if (CanMoveTo(x - 1, y, can_pass_horizontally))					Swap(x, y, x - 1, y);
		
		Cell& smokeCell = At(x, y);
		smokeCell.lifeLeft -= deltaTime;
		if (smokeCell.lifeLeft <= 0) {
			smokeCell.lifeLeft = smokeCell.startLife;
			smokeCell.material = Material::NONE;
		}
	}
	void UpdateFire(int x, int y, float deltaTime) {
		WakeAround(x, y);

		int random_x_pos = GetRandomValue(-1, 1);
		int random_y_pos = GetRandomValue(-1, 1);

		Cell& fireCell = At(x, y);
		// Lits fire to nearby wood
		Position pos{ x + random_x_pos, y + random_y_pos };
		if (InWorldBounds(pos.x, pos.y)) {
			Cell& cell = At(x + random_x_pos, y + random_y_pos);
			// Only compute if the cell isn't on fire
			if (!cell.onFire && CellIsMaterial(cell, Material::WOOD)) {
				WakeAround(x + random_x_pos, y + random_y_pos);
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
					WakeAround(xPos, yPos); // Wake the chunk where the watrer turned into smoke
					break;
				}
			}
		}

		// Decrease lifetime during time
		fireCell.lifeLeft -= deltaTime;
			// 1 in 6 of producing smoke if the tile above is empty
		if (GetRandomValue(0, 5) == 0 && fireCell.lifeLeft > fireCell.startLife * 0.75f && IsEmpty(x, y - 1)) {
			At(x, y - 1).material = Material::SMOKE;
			WakeAround(x, y - 1);
		}
		if (fireCell.lifeLeft <= 0) {
			fireCell.lifeLeft = 0;
			fireCell.material = Material::NONE;
		}
	}
	void UpdateWood(int x, int y, float deltaTime) {
		Cell& cell = At(x, y);
		if (cell.onFire) {
			WakeAround(x, y);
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

	std::uint32_t m_currentFrame = 1;

	// Pixel stats
	struct FireStats {
		float lifeIncreaseByBurning = 0.25f;
	};

public:
	// =======================
	// ======= Chunks ========
	// This chunk system simply stops execution on unactive chunks, setting them up via the cells own code. If no cell performed an action or Swap it just shutts off to avoid unnecesary calculations
	static constexpr int CHUNK_SIZE = 32;
	WorldBounds m_chunkSize{ 0, 0 };

	std::vector<size_t> m_activeChunks; // Simulated this frame
	std::vector<size_t> m_nextChunks; // Woken the next frame

	/// <summary>
	/// Wake the 4 chunks around the coordinates
	/// </summary>
	void WakeAround(int x, int y) {
		WakeChunkAt(x - 1, y - 1);
		WakeChunkAt(x + 1, y - 1);
		WakeChunkAt(x - 1, y + 1);
		WakeChunkAt(x + 1, y + 1);
	}
	void WakeChunkAt(int x, int y) {
		if (!InWorldBounds(x, y)) return;
		// Clamps the x and y with CHUNK_SIZE to get the chunk index for that position
		m_nextChunks[(y / CHUNK_SIZE) * m_chunkSize.width + (x / CHUNK_SIZE)] = 1;
	}
};