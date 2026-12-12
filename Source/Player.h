#pragma once

#include "Object.h"

class Player : public Object {
public:
	Player(Vector2 position, Vector2 size, Color col) :
		Object(position, size, col), physicsComponent(this)
	{
		physics = &physicsComponent;
	}
	Action Decide() override;

private:
	PhysicsComponent physicsComponent;
};

class Block : public Object {
public:
	Block(Vector2 position, Vector2 size, Color col, Vector2 move_dir)
		: Object(position, size, col), m_move_dir(move_dir)
	{}
	Action Decide() override {
		Action ac{};

		ac.dir = m_move_dir;
		ac.type = Object::Action::Type::MOVE;

		return ac;
	};

private:
	Vector2 m_move_dir{};
};