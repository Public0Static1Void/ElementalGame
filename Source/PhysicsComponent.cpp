#include "PhysicsComponent.h"
#include "PhysicsSettings.h"
#include "Object.h"

#include <iostream>

PhysicsComponent::PhysicsComponent(Object* vinculed_object) : m_vinculed_object(vinculed_object)
{}
PhysicsComponent::~PhysicsComponent() {
	m_vinculed_object = nullptr;
}

void PhysicsComponent::UpdatePhysics(float deltaTime) {
	if (!m_onGround) {
		velocity.y += PhysicsSettings::GRAVITY * deltaTime;
	}
	else {
		// Apply friction only when the object doesn't have an active input if it's vinculed to an object
		if (m_vinculed_object) {
			if (!m_vinculed_object->IsMoving()) {
				velocity.x *= m_ground_friction;
			}
		}
		else {
			velocity.x *= m_ground_friction;
		}
			
	}
}