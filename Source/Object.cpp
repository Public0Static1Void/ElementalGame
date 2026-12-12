#include "Object.h"

#include "PhysicsSettings.h"

#include <raylib.h>
#include <raymath.h>
#include <iostream>
#include <cmath>

Object::Object(Vector2 position, Vector2 size, Color col)
	: objectTransform{position, size}, m_base_color(col)
{}

void Object::Act(Action action, float deltaTime)
{
	switch (action.type) {
	case Object::Action::Type::MOVE:
		objectTransform.position += action.dir;
		break;
	}

	m_current_action = {};
}