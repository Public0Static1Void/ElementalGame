#pragma once
#include <iostream>
#include <raylib.h>

#include "Scene.h"
#include "Player.h"
#include "ObjectRenderer.h"
#include "ObjectCollisions.h"
#include "ObjectHandler.h"

// Inherits from public so it can use the Scene methods
class TestScene : public Scene {
public:
	~TestScene() override {
	}

	bool Start() override {
		std::cout << "Scene inited" << std::endl;

		objectHandler.PrepareSpawn<Player>(Vector2{ 220, 220 }, Vector2{ 20, 20 }, GREEN);
		// Floor
		objectHandler.PrepareSpawn<Block>(Vector2{ 0, 300 }, Vector2{ 480, 20 }, GRAY, Vector2{ 0, 0 });

		objectHandler.PrepareSpawn<Block>(Vector2{ 160, 100 }, Vector2{ 40, 20 }, GRAY, Vector2{ 1, 0.1f });
		objectHandler.PrepareSpawn<Block>(Vector2{ 360, 100 }, Vector2{ 40, 20 }, GRAY, Vector2{ -1,0.1f });
		objectHandler.PrepareSpawn<Block>(Vector2{ 260, 100 }, Vector2{ 20, 20 }, GRAY, Vector2{ 0, 0.1f });

		objectHandler.SpawnPendingObjects();

		return true;
	}

	void Update(float deltaTime) override {
		const auto& objects = objectHandler.GetObjects();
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

	void Render() {
		for (auto& ob : objectHandler.GetObjects()) {
			ObjectRenderer::DrawObject(*ob);
		}
	}

private:

	ObjectHandler objectHandler;
};