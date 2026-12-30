#pragma once

#include <vector>
#include <algorithm>
#include <iostream>
#include <cmath>
#include <raylib.h>
#include "PhysicsSettings.h"

// Store the pixels color via struct, and simply changes the material of the cell position based on the cell behaviour
class PixelWorld {
public:
	enum Material { STONE, WOOD, SAND, WATER, OIL, FIRE, SMOKE, FLAMMABLE_GAS, NONE, LAST_NO_USE };
	struct Position {
		int x = 0, y = 0;
	};
	struct Cell {
		Material material = Material::NONE;
		std::uint32_t lastComputedFrame = 0;
		bool onFire = false;
		bool grounded = false;
		float startLife = 0.5f;
		float lifeLeft = 0.5f;
		Vector2 velocity{};
		//float velocity = 0.0f;
	};
	struct WorldBounds {
		size_t width = 0, height = 0;
	};

	enum class CellType : std::uint8_t { EMPTY, SOLID, POWDER, LIQUID, GAS, FIRE };
	struct MaterialData {
		CellType type;
		bool flammable = false;
		float density = 1.0f;
		Color color;
	};
	struct MaterialReaction {
		Material matA, matB;
		Material outA, outB; // What happens with them
		float probability = 1.0f;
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
	Cell& At(Position pos) { return m_cells[pos.y * m_width + pos.x]; }
	const Cell& At(int x, int y) const { return m_cells[y * m_width + x]; }

	bool InWorldBounds(int x, int y) {
		return x >= 0 && x < m_width && y >= 0 && y < m_height;
	}
	bool InWorldBounds(Position pos) {
		return pos.x >= 0 && pos.x < m_width && pos.y >= 0 && pos.y < m_height;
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

		bool rightToLeft = m_currentFrame % 2 == 0;

		// Scan the grid from the bottom right to aboid recalculating falling materials
		for (int y = m_height - 1; y >= 0; y--) {
			for (int c = 0; c < (int)m_chunkSize.width; c++) {
				int chunk_x = rightToLeft ? (int)m_chunkSize.width - 1 - c : c;
				// Skip unactive chunks
				if (!m_activeChunks[(y / CHUNK_SIZE) * m_chunkSize.width + chunk_x])
					continue;

				// Only check the chunk row
				int startX = chunk_x * CHUNK_SIZE;
				int endX = std::min(startX + CHUNK_SIZE, m_width);
				for (int i = 0; i < endX - startX; i++) {
					int x = rightToLeft ? endX - 1 - i : startX + i;
					Cell& cell = At(x, y);
					if (cell.lastComputedFrame == m_currentFrame) continue;

					if (cell.onFire) UpdateBurning(x, y, deltaTime);

					MaterialData data = GetData(cell.material);
					switch (data.type) {
					case CellType::POWDER: UpdatePowder(x, y, deltaTime); break;
					case CellType::LIQUID: UpdateLiquid(x, y, deltaTime); break;
					case CellType::GAS: UpdateGas(x, y, deltaTime); break;
					case CellType::FIRE: UpdateFire(x, y, deltaTime); break;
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

	/// <summary>
	/// Defines the data for all the materials. In the future this might be changed to be read by file instead of being hardcoded
	/// </summary>
	static const MaterialData& GetData(Material mat) {
		// With this the const variable is only calculated one time for every call, and with constexpr it's calculated at compile time,
		// avoiding checks that only const with static would have
		static constexpr MaterialData table[] = {
			{CellType::SOLID, false, 1, GRAY},				// STONE
			{CellType::SOLID, true, 1, BROWN},				// WOOD
			{CellType::POWDER, false, 1, YELLOW},			// SAND
			{CellType::LIQUID, false, 0.5f, BLUE},			// WATER
			{CellType::LIQUID, false, 0.25f, DARKBROWN},	// OIL
			{CellType::FIRE, true, 1, RED},					// FIRE
			{CellType::GAS, false, 0.75f, LIGHTGRAY},		// SMOKE
			{CellType::GAS, true, 0.75f, LIME},				// FLAMMABLE GAS
			{CellType::EMPTY, false, 0, BLANK},				// NONE
		};
		static_assert(sizeof(table) / sizeof(table[0]) == Material::LAST_NO_USE, "A material is missing from the table");
		return table[mat];
	}

	bool IsType(int x, int y, CellType type) {
		return InWorldBounds(x, y) && GetData(At(x, y).material).type == type;
	}
	bool IsType(Position pos, CellType type) {
		return InWorldBounds(pos) && GetData(At(pos).material).type == type;
	}

	bool CanRiseInto(int x, int y) {
		return IsType(x, y, CellType::EMPTY) || IsType(x, y, CellType::FIRE);
	}
	bool CanSinkInto(int x, int y, float density) {
		if (!InWorldBounds(x, y)) return false;
		const Cell& cell = At(x, y);
		const MaterialData& data = GetData(cell.material);

		switch (data.type) {
		case CellType::GAS:
		case CellType::FIRE:
		case CellType::EMPTY:
			return true;
		case CellType::LIQUID:
			return density > data.density && cell.lastComputedFrame != m_currentFrame;
		default:
			return false;
		}
	}
	bool PushLiquidAside(int x, int y) {
		const int MAX_DISTANCE = 12;
		bool leftOpen = true, rightOpen = true;
		for (int i = 0; i < MAX_DISTANCE; i++) {
			for (int d : { -1, 1 }) {
				bool& open = d < 0 ? leftOpen : rightOpen;
				if (!open) continue;
				int new_x = x + d * i, new_y = y - 1;
				if (IsType(new_x, new_y, CellType::EMPTY)) {
					Swap(x, y, x + d * i, y - 1);
					return true;
				}
				if (!InWorldBounds(new_x, new_y) || IsType(new_x, new_y, CellType::SOLID))
					open = false; // Mark that side as false so it isn't checked again
			}
		}
		return false;
	}

private:
	bool IsCellGrounded(int x, int y) {
		static int MAX_LOOK = 3;
		for (int i = 1; i <= MAX_LOOK; i++) {
			if (!InWorldBounds(x, y + i)) return true; // At a world border
			if (IsType(x, y + i, CellType::SOLID))
				return true; // On top of a solid
			if (IsType(x, y + i, CellType::POWDER))
				return At(x, y + i).grounded; // On top of a solid
		}
		return false;
	}
	int FindDrop(int x, int y, int dir, float density) {
		for (int i = 1; i <= MAX_LIQUID_SEARCH; i++) {
			if (!CanSinkInto(x + dir * i, y, density)) {
				bool follow = IsType(x + dir * i, y, CellType::LIQUID) && At(x + dir * i, y).velocity.x * dir > 0.0f;
				// If there's liquid above the gap don't pursue it, as that liquid will fill the gap
				if (IsType(x + dir, y - 1, CellType::LIQUID)) follow = false;
				return follow ? i - 1 : 0;
			}
			if (CanSinkInto(x + dir * i, y + 1, density)) return i;
		}
		return 0;
	}

	void UpdatePowder(int x, int y, float deltaTime) {
		float density = GetData(At(x, y).material).density;
		
		Cell& cell = At(x, y);
		cell.grounded = IsCellGrounded(x, y);
		// Try slides first when at the pile
		if (cell.grounded) {
			int dir = GetRandomValue(0, 1) == 0 ? -1 : 1;
			if (cell.velocity.x != 0.0f) dir = cell.velocity.x > 0.0f ? 1 : -1;

			bool submerged = IsType(x, y - 1, CellType::LIQUID);
			for (int d : { dir, -dir }) {
				// Don't swap with liquid at the sides when not submerged so it doesn't climb
				// Without this check the water would climb diagonally through the sand, as the sand can sink in that direction when not submerged
				if (!submerged && IsType(x + d, y + 1, CellType::LIQUID)) continue;
				if (!CanSinkInto(x + d, y + 1, density)) continue;
				if (submerged) cell.velocity = Vector2{};

				float speed = d == dir ? std::abs(cell.velocity.x) : 0.0f;
				speed = std::clamp(speed + 0.5f * deltaTime, 1.0f, 40.0f);
				cell.velocity.x = speed * d; // Store the speed with its sign

				int steps = 1;
				while (steps < (int)speed && IsType(x + d * (steps + 1), y + steps + 1, CellType::EMPTY))
					steps++;
				Swap(x, y, x + d * steps, y + steps);
				WakeAround(x, y);
				return;
			}
		}
		// Free fall
			// Is entering into a liquid
		else if (IsType(x, y + 1, CellType::LIQUID) && PushLiquidAside(x, y + 1)) {
			cell.velocity = Vector2{};
			Swap(x, y, x, y + 1);
			return;
		}
		if (CanSinkInto(x, y + 1, density)) {
			int vel_dir = cell.velocity.y >= 0 ? 1 : -1;
			float vel = cell.velocity.y;
			if (!cell.grounded)
				vel += PhysicsSettings::GRAVITY * deltaTime;
			else
				vel = 0.0f;
			vel = std::abs(vel);
			vel = std::min(vel, 4.0f);
			cell.velocity.y = vel * vel_dir;

			// Makes each grain fall a little different
			float fall = cell.velocity.y - GetRandomValue(0, 2);
			int target = y + 1;
			while (target - y < fall && IsType(x, target + 1, CellType::EMPTY))
				target++;
			Swap(x, y, x, target);
			return;
		}
		// No movement: at rest
		cell.velocity = {0.0f, 0.0f};
	}
	
	void UpdateLiquid(int x, int y, float deltaTime) {
		const float MAX_FALL = 4.0f, MAX_SPREAD = 100.0f, SPREAD_ACCELERATION = 100.5f;

		Cell& cell = At(x, y);
		float density = GetData(cell.material).density;
		// Free fall
		if (CanSinkInto(x, y + 1, density)) {
			float& vel = cell.velocity.y;
			vel += PhysicsSettings::GRAVITY * deltaTime;
			vel = std::min(vel, MAX_FALL);

			float fall = cell.velocity.y - GetRandomValue(0, 2);
			int target = y + 1;
			while (target - y < fall && IsType(x, target + 1, CellType::EMPTY))
				target++;
			Swap(x, y, x, target);
			WakeSurface(x, y);
			return;
		}
		cell.velocity.y = 0.0f;

		// Only move to the sides if there is some place to fall
		int leftDrop = FindDrop(x, y, -1, density);
		int rightDrop = FindDrop(x, y, 1, density);
		if (leftDrop == 0 && rightDrop == 0) {
			cell.velocity.x = 0.0f; // Set the drop at rest
			return;
		}
		
		// Go to the closest drop, if they are at the same distance keep the direction it had
		int dir = cell.velocity.x > 0.0f ? 1 : -1;
		if (rightDrop == 0 || (leftDrop != 0 && leftDrop < rightDrop)) dir = -1;
		else if (leftDrop == 0 || (rightDrop != 0 && rightDrop < leftDrop)) dir = 1;
		int dist = dir > 0 ? rightDrop : leftDrop;

		float speed = cell.velocity.x * dir > 0.0f ? std::abs(cell.velocity.x) : 0.0f;
		speed = std::clamp(speed + SPREAD_ACCELERATION * deltaTime, 1.0f, MAX_SPREAD);
		cell.velocity.x = speed * dir;
		int target = std::min(dist, (int)speed);

		Swap(x, y, x + dir * target, y);
		WakeSurface(x, y);
	}
	void UpdateGas(int x, int y, float deltaTime) {
		float density = GetData(At(x, y).material).density;
		int dir = GetRandomValue(0, 1) == 0 ? -1 : 1;
		// Look upwards
		if (CanRiseInto(x + dir, y - 1)) { Swap(x, y, x + dir, y - 1); return; }

		for (int d : { -dir, dir }) {
			// Look into the diagonals
			if (CanRiseInto(x + d, y - 1)) { Swap(x, y, x + d, y - 1); return; }
			// Look to the sides
			if (CanRiseInto(x + d, y)) { Swap(x, y, x + d, y); return; }
		}

		Cell& cell = At(x, y);
		cell.lifeLeft -= deltaTime;
		if (cell.lifeLeft <= 0.0f) {
			cell = Cell{};
			cell.material = Material::NONE;
		}
	}
	void UpdateFire(int x, int y, float deltaTime) {
		WakeAround(x, y);
		// Produce smoke
		if (GetRandomValue(0, 10) == 0) {
			if (IsType(x, y - 1, CellType::EMPTY)) {
				At(x, y - 1).material = Material::SMOKE;
			}
		}

		Cell& fireCell = At(x, y);
		fireCell.lifeLeft -= deltaTime;
		if (fireCell.lifeLeft <= 0.0f) {
			fireCell = Cell{}; // Reset the fire cell
			return;
		}
		// Lits a random position
		Position dirs[] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
		int random_pos = GetRandomValue(0, 3);
		Position dir = dirs[random_pos];
		Position pos{ x + dir.x, y + dir.y };
		if (!InWorldBounds(pos.x, pos.y)) return;

		Cell& cell = At(pos.x, pos.y);
		if (!cell.onFire && GetData(cell.material).flammable) {
			cell.onFire = true;
			fireCell.lifeLeft += FireStats{}.lifeIncreaseByBurning;
		}
	}
	// Any flammable material
	void UpdateBurning(int x, int y, float deltaTime) {
		WakeAround(x, y);

		Cell& cell = At(x, y);
		cell.lifeLeft -= deltaTime;
		if (cell.lifeLeft <= 0) {
			cell = Cell{};
			cell.material = Material::FIRE;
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

	static constexpr int MAX_LIQUID_SEARCH = 100; // How far the cell will look for a place to go down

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
	void WakeSurface(int x, int y) {
		for (int i = CHUNK_SIZE; i < MAX_LIQUID_SEARCH + CHUNK_SIZE; i += CHUNK_SIZE) {
			WakeChunkAt(x - i, y - 1);
			WakeChunkAt(x + i, y - 1);
		}
	}
	void WakeChunkAt(int x, int y) {
		if (!InWorldBounds(x, y)) return;
		// Clamps the x and y with CHUNK_SIZE to get the chunk index for that position
		m_nextChunks[(y / CHUNK_SIZE) * m_chunkSize.width + (x / CHUNK_SIZE)] = 1;
	}
};