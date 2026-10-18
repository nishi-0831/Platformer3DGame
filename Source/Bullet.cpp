#include "Bullet.h"

Bullet::Bullet(EntityId _id, EntityId _gunnerId)
	: GameObject(_id)
	, IActor(GetEntityId())
	, pRigidBody_ { Component<RigidBody>() }
	, pMeshRenderer_ { Component<MeshRenderer>() }
	, gunnerId_ { _gunnerId }
	, takeDamageAmount_ { 1 }
	, despawnTime_ { 3.0f }
{
	pMeshRenderer_->meshFileName = "Model/SpikeBall.fbx";
	pMeshRenderer_->SetMesh(Fbx::Load(pMeshRenderer_->meshFileName));
	pMeshRenderer_->shaderType = ShaderType::FBX_PARTS;

	// Žw’è‚µ‚½•b”Œã‚É”jŠü
	despawnTimerHandle_ = Timer::AddAram(
		despawnTime_,
		[this]()
		{
			DestroyMe();
		}
	);
}

Bullet::~Bullet() {}

void Bullet::OnStomped(IActor* _pOther)
{
	OnHit(_pOther);
}

void Bullet::OnHitSide(IActor* _pOther)
{
	OnHit(_pOther);
}

void Bullet::TakeDamage(int _damage) {}

void Bullet::OnHit(IActor* _pOther)
{
	if (_pOther == nullptr)
		return;

	// Ž©•ª‚ðŽËo‚µ‚½ƒKƒ“ƒi[‚É‚Íƒ_ƒ[ƒW‚ð—^‚¦‚È‚¢
	if (_pOther->GetId() == gunnerId_)
		return;

	// ÚG‚µ‚½ƒAƒNƒ^[‚Éƒ_ƒ[ƒW‚ð—^‚¦‚ÄAŽ©•ª‚ð”jŠü
	_pOther->TakeDamage(takeDamageAmount_);
	DestroyMe();
	Timer::Remove(despawnTimerHandle_);
}
