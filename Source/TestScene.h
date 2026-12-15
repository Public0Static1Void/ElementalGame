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
	TestScene() : m_worldSimulation(40, 40, 10) {}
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
		for (int j = 0; j < bounds.width; j++) {
			m_worldSimulation.At(j, 9).material = PixelWorld::Material::SMOKE;
		}
		for (int i = 1; i < 4; i++) {
			for (int j = 0; j < bounds.width; j++) {
				m_worldSimulation.At(j, i).material = PixelWorld::Material::WATER;
			}
		}
		for (int j = 0; j < bounds.width; j++) {
			m_worldSimulation.At(j, 5).material = PixelWorld::Material::STONE;
		}
		for (int j = 4; j < bounds.width; j++) {
			m_worldSimulation.At(j, 12).material = PixelWorld::Material::WOOD;
		}
		for (int i = 13; i < bounds.height; i++) {
			for (int j = 7; j < bounds.width; j++) {
				m_worldSimulation.At(j, i).material = PixelWorld::Material::WOOD;
			}
		}

		m_worldSimulation.At(10, 16).material = PixelWorld::Material::FIRE;

		m_worldSimulation.At(5, 5).material = PixelWorld::Material::NONE;

		return true;
	}

	void Update(float deltaTime) override {
		const auto& objects = m_objectHandler.GetObjects();
		
		CheckObjectCollisions(objects, deltaTime);

		// Spawn the pending objects
		m_objectHandler.SpawnPendingObjects();

		// Update the world simulation
		if (m_physics_timer < PhysicsSettings::PHYSICS_COOLDOWN)
			m_physics_timer += deltaTime;
		else {
			m_worldSimulation.UpdateWorld(deltaTime);
			m_physics_timer = 0;
		}
		
	}

	void Render() {
		DrawFPS(0, 0);

		for (auto& ob : m_objectHandler.GetObjects()) {
			ObjectRenderer::DrawObject(*ob);
		}

		WorldRenderer::DrawWorldSimulation(m_worldSimulation);
	}

private:

	ObjectHandler m_objectHandler;

	PixelWorld m_worldSimulation;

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