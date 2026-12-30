#pragma once
#include <iostream>
#include <raylib.h>

#include "Scene.h"
#include "Player.h"
#include "ObjectRenderer.h"
#include "ObjectCollisions.h"
#include "ObjectHandler.h"
#include "PixelSimulation.h"
#include "PhysicsSettings.h"

// Inherits from public so it can use the Scene methods
class TestScene : public Scene {
public:
	TestScene() : m_worldSimulation(240, 240, 2), m_worldRenderer(m_worldSimulation) {
	}
	~TestScene() override {
	}

	bool Start() override {
		std::cout << "Scene inited" << std::endl;

		m_objectHandler.PrepareSpawn<Player>(Vector2{ 220, 220 }, Vector2{ 20, 20 }, GREEN);
		// Floor
		m_objectHandler.PrepareSpawn<Block>(Vector2{ 0, 300 }, Vector2{ 480, 20 }, GRAY, Vector2{ 0, 0 });

		m_objectHandler.PrepareSpawn<Block>(Vector2{ 160, 100 }, Vector2{ 40, 20 }, GRAY, Vector2{ 1, 0.1f });
		m_objectHandler.PrepareSpawn<Block>(Vector2{ 360, 100 }, Vector2{ 40, 20 }, GRAY, Vector2{ -1,0.1f });
		m_objectHandler.PrepareSpawn<Block>(Vector2{ 260, 100 }, Vector2{ 20, 20 }, GRAY, Vector2{ 0, 0.1f });

		m_objectHandler.SpawnPendingObjects();

		PixelWorld::WorldBounds bounds = m_worldSimulation.GetBounds();
		int w = (int)bounds.width;
		int h = (int)bounds.height;

		// Sand block
		for (int y = h / 20; y < h / 5; y++) {
			for (int x = w / 10; x < w * 3 / 10; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::SAND;
			}
		}
		// Stone ramp under the sand
		for (int i = 0; i < w / 4; i++) {
			for (int j = 0; j < 3; j++) {
				m_worldSimulation.At(w / 10 + i, h * 3 / 10 + i / 2 + j).material = PixelWorld::Material::STONE;
			}
		}

		// Pool: stone block, then water inside
		for (int y = h * 7 / 10; y < h * 9 / 10; y++) {
			for (int x = w / 10; x < w / 2; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::STONE;
			}
		}
		for (int y = h * 7 / 10; y < h * 9 / 10 - 4; y++) {
			for (int x = w / 10 + 4; x < w / 2 - 4; x++) {
				bool isWater = y > h * 8 / 10;
				m_worldSimulation.At(x, y).material = isWater ? PixelWorld::Material::WATER : PixelWorld::Material::NONE;
			}
		}

		// A bit of oil at the bottom of the pool, it should rise above the water
		for (int y = h * 9 / 10 - 8; y < h * 9 / 10 - 4; y++) {
			for (int x = w / 10 + 4; x < w / 2 - 4; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::OIL;
			}
		}

		// Water tank: stone block, then water inside
		for (int y = h / 10; y < h * 3 / 10; y++) {
			for (int x = w * 6 / 10; x < w * 9 / 10; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::STONE;
			}
		}
		for (int y = h / 10; y < h * 3 / 10 - 4; y++) {
			for (int x = w * 6 / 10 + 4; x < w * 9 / 10 - 4; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::WATER;
			}
		}

		// Oil in the left half of the tank
		for (int y = h / 10; y < h * 3 / 10 - 4; y++) {
			for (int x = w * 6 / 10 + 4; x < w * 3 / 4; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::OIL;
			}
		}
		// Hole in the tank, so it drips on the house
		for (int y = h * 3 / 10 - 4; y < h * 3 / 10; y++) {
			m_worldSimulation.At(w * 3 / 4, y).material = PixelWorld::Material::NONE;
		}

		// Wooden house: wood block, then empty inside
		for (int y = h / 2; y < h * 8 / 10; y++) {
			for (int x = w * 6 / 10; x < w * 9 / 10; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::WOOD;
			}
		}
		for (int y = h / 2 + 6; y < h * 8 / 10 - 6; y++) {
			for (int x = w * 6 / 10 + 6; x < w * 9 / 10 - 6; x++) {
				m_worldSimulation.At(x, y).material = PixelWorld::Material::NONE;
			}
		}

		// Fire in the left wall of the house
		m_worldSimulation.At(w * 6 / 10 + 3, h * 7 / 10).material = PixelWorld::Material::FIRE;

		return true;
	}

	void Update(float deltaTime) override {
		// Update the world simulation
		const int STEPS = 2;
		for (int i = 0; i < STEPS; i++) {
			m_worldSimulation.UpdateWorld(deltaTime / STEPS);
		}
		return;

		const auto& objects = m_objectHandler.GetObjects();
		
		CheckObjectCollisions(objects, deltaTime);

		// Spawn the pending objects
		m_objectHandler.SpawnPendingObjects();

		
		
	}

	void Render() {
		DrawFPS(0, 0);
		m_worldRenderer.Draw(m_worldSimulation);
		return;
		for (auto& ob : m_objectHandler.GetObjects()) {
			ObjectRenderer::DrawObject(*ob);
		}

		
	}

private:

	ObjectHandler m_objectHandler;

	PixelWorld m_worldSimulation;
	WorldRenderer m_worldRenderer;

	float m_physics_timer = 0;

	void CheckObjectCollisions(const std::vector<std::unique_ptr<Object>>& objects, float deltaTime) {
		for (auto& ob : objects) {
			ob->Act(ob->Decide(), deltaTime);

			bool any_grounded = false;
			for (size_t i = 0; i < objects.size(); i++) {
				if (i == ob->GetObjectID()) continue;
				size_t next = i % objects.size();

				if (ObjectCollisions::CheckCollision(*ob, *objects[next])) {
					any_grounded = true;
					//std::cout << "Collided " << ob->GetObjectID() << std::endl;
					ObjectCollisions::ResolveCollision(*ob, *objects[next]);
				}
			}

			if (ob->physics) {
				ob->physics->SetGrounded(any_grounded);
				ob->physics->UpdatePhysics(deltaTime);
			}
		}
	}
};