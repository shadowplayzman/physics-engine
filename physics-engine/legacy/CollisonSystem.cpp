#include"CollisonSystem.h"
#include"RigidBody.h"
#include"Collider.h"
#include"Transform.h"

#include"PhysicsWorld.h"

void CollisonSystem::Solve(Rigidbody* body) {
	// Verify pointers and collider type before downcasting to SphereCollider.
	if (body == nullptr || body->transform == nullptr || body->collider == nullptr || body->collider->type != ColliderType::Sphere) {
		return;
	}
	SphereCollider* sphere = static_cast<SphereCollider*>(body->collider);
	float groundHeight = -10.0f;

	float radius = sphere->radius;
	if (body->transform->position.y - radius < groundHeight) {
		body->transform->position.y = groundHeight + radius;
		body->velocity.y *= -0.5f;
	}
}