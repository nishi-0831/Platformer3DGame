#pragma once
#include <mtgb.h>

class SeaPlane : public GameObject
{
  public:
	SeaPlane(EntityId _id);
	~SeaPlane();
	void Update() override;
	void SetConstantBuffer();

  private:
	Transform* pTransform_;
	MeshRenderer* pMeshRenderer_;
	Collider* pCollider_;
	static unsigned int generateCounter_;
	float time_;
};