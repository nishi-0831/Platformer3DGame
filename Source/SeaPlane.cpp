#include "stdafx.h"
#include "SeaPlane.h"
#include <Graphics/ShaderManager.h>
unsigned int SeaPlane::generateCounter_ { 0 };

SeaPlane::SeaPlane(EntityId _id)
	: GameObject(_id)
	, pTransform_ { Component<Transform>() }
	, pMeshRenderer_ { Component<MeshRenderer>() }
	, pCollider_ { Component<Collider>() }
{
	pCollider_->colliderType_ = ColliderType::TYPE_AABB;
	pCollider_->isStatic_	  = false;
	pCollider_->isTrigger_	  = true;
	pCollider_->SetExtents(pTransform_->scale * 0.5f);
	pMeshRenderer_->meshFileName = "Model/SeaPlane.fbx";
	pMeshRenderer_->meshHandle	 = Fbx::Load(pMeshRenderer_->meshFileName);
	pMeshRenderer_->layer		 = AllLayer();
	pMeshRenderer_->shaderType	 = ShaderType::SEA;
	pMeshRenderer_->SetOnPreRenderCallback(
		[this]()
		{
			SetConstantBuffer();
		}
	);
	// 型情報に登録された名前を取得
	std::string typeName = Game::System<GameObjectTypeRegistry>().GetNameFromType(typeid(SeaPlane));
	name_				 = std::format("{} ({})", typeName, generateCounter_++);
}

SeaPlane::~SeaPlane() {}

void SeaPlane::Update()
{
	time_ += Time::DeltaTimeF();
}

void SeaPlane::SetConstantBuffer()
{
	auto cBuf = Game::System<ShaderManager>().GetShader(ShaderType::SEA).GetConstantBuffer("Time");
	if (cBuf != nullptr)
	{
		cBuf->SetVariable("g_time", time_);
		cBuf->ApplyChanges(DirectX11Draw::pContext_.Get());
	}
}
