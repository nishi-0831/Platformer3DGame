#pragma once
#include <mtgb.h>
#include "IActor.h"
#include "Editor/SpinBox.h"

namespace mtgb
{
	class BeltConveyor : public GameObject
	{
	  public:
		BeltConveyor(EntityId _id);
		~BeltConveyor();
		void Update() override;
		void ShowImGui() override;

		nlohmann::json SerializeProperties() const override;
		void DeserializeProperties(const nlohmann::json& _json) override;

	  private:
		void SetConstantBuffer() const;
		void OnCollisionEnter(EntityId _entityId);
		void OnCollisionExit(EntityId _entityId);
		// 自身に接地しているEntityのId
		EntityId groundedEntity_;
		Transform* pTransform_;
		MeshRenderer* pMeshRenderer_;
		Collider* pCollider_;
		RigidBody* pRigidBody_;

		IActor* pGrounedActor_;
		bool reverse_;
		static unsigned int generateCounter_;
		float time_;
		Vector2 scrollDir_;
		float scrollSpeed_;
		DictionarySpinBox speedSpinBox_;
	};
} // namespace mtgb