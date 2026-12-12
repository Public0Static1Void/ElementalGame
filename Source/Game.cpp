#include "Game.h"
#include <raylib.h>
#include <iostream>

Game::Game(int width, int height, const char* name)
{
	InitWindow(width, height, name);
	ChangeDirectory(GetApplicationDirectory());
	SetTargetFPS(60);
}

Game::~Game(){
	CloseWindow();
}

void Game::SetScene(std::unique_ptr<Scene> scene)
{
	m_current_scene = std::move(scene);
}

bool Game::Run()
{
	if (m_current_scene && !m_current_scene->Start())
		return false;
	
	while (m_current_scene && !WindowShouldClose()) {
		// Update the current scene logic
		m_current_scene->Update(GetFrameTime());

		// Render the scene objects
		BeginDrawing();
		ClearBackground(BLACK);
		m_current_scene->Render();
		EndDrawing();
	}

	return true;
}