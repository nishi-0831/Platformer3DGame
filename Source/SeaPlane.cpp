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

	waves_.resize(4);
	waveCount_ = 2;
	waves_[0].amplitude = 0.01f;
	waves_[0].length = 0.029f;
	waves_[0].speed = 0.01f;
	waves_[0].q_ratio = 0.01f;
	waves_[0].dir		= {1.0f,0.0f};

	waves_[1].amplitude = 0.02f;
	waves_[1].length	= 0.028f;
	waves_[1].speed		= 0.01f;
	waves_[1].q_ratio	= 0.1f;
	waves_[1].dir		= { 0.05f, 0.2f };
}

SeaPlane::~SeaPlane() {}

void SeaPlane::Update()
{
	time_ += Time::DeltaTimeF();
}

void SeaPlane::SetConstantBuffer()
{
	auto cBuf = Game::System<ShaderManager>().GetShader(ShaderType::SEA).GetConstantBuffer("Time");

	MTImGui::DirectShow(
		[this]()
		{
			for (int i = 0; i < waves_.size(); i++)
			{
				ImGui::Text("%d wave", i);
				ImGui::PushID(i);
				ImGui::DragFloat("amp", &waves_[i].amplitude, 0.01f);
				ImGui::DragFloat("len", &waves_[i].length, 0.001f);
				ImGui::DragFloat("speed", &waves_[i].speed, 0.01f);
				ImGui::DragFloat("ratio", &waves_[i].q_ratio, 0.01f);
				ImGui::DragFloat("dir X", &waves_[i].dir.x, 0.01f,0,1);
				ImGui::DragFloat("dir Y", &waves_[i].dir.y, 0.01f,0,1);
				ImGui::PopID();
			}
			ImGui::DragInt("wave count", &waveCount_, 1, 1, 4);
		},
		"Time",
		ShowType::EDITOR
	);
	if (cBuf == nullptr)
		return;

	for (int i = 0; i < waveCount_; i++)
	{
		cBuf->SetVariable("amp", waves_[i].amplitude);
		cBuf->SetVariable("length", waves_[i].length);
		cBuf->SetVariable("speed", waves_[i].speed);
		cBuf->SetVariable("q_ratio", waves_[i].q_ratio);
		cBuf->SetVariable("dir", waves_[i].dir);
	}

	std::span<const mtgb::SeaUVScrollShader::WaveConstantBuffer> waveSpan { waves_.data(), waves_.size() };

	cBuf->SetVariableArray("waves", waveSpan);
	cBuf->SetVariable("wave_count", waveCount_);
	cBuf->SetVariable("g_time", time_);
	cBuf->ApplyChanges(DirectX11Draw::pContext_.Get());
}
