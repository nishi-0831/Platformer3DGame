#pragma once
#include <mtgb.h>

class MovingFloor : public GameObject
{
  public:
	MovingFloor(EntityId _id);
	void Update() override;
	void ShowImGui() override;

  private:
	void OnCollisionEnter(EntityId _entityId);
	void OnCollisionExit(EntityId _entityId);
	// ©g‚ÉÚ’n‚µ‚Ä‚¢‚éEntity‚ÌId
	EntityId groundedEntity_;
	Transform* pTransform_;
	MeshRenderer* pMeshRenderer_;
	Collider* pCollider_;
	RigidBody* pRigidBody_;
	Interpolator* pInterpolator_;
	static unsigned int generateCounter_;
};