#pragma once
#include <mtgb.h>

namespace mtgb
{
	class Box3D : public GameObject
	{
	  public:
		Box3D(EntityId _id);
		~Box3D();

		void Update() override;
		void ShowImGui() override;
		void Start() override;

	  private:
		Transform* pTransform_;
		MeshRenderer* pMeshRenderer_;
		Collider* pCollider_;
		static unsigned int generateCounter_;
	};
} // namespace mtgb