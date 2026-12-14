#include "stdafx.h"
#include "SeaPlane.h"
#include <Graphics/ShaderManager.h>
#include <Graphics/Light.h>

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

	waves_.resize(8);
	waveCount_ = 8;
	waves_[0].amplitude = 81.47f;
	waves_[0].length = 759.0f;
	waves_[0].speed = 200.0f;
	waves_[0].q_ratio = 0.0f;
	waves_[0].dir		= {1.0f,-1.0f};

	waves_[1].amplitude = 80.2f;
	waves_[1].length	= 723.0f;
	waves_[1].speed		= 200.0f;
	waves_[1].q_ratio	= 0.0f;
	waves_[1].dir		= { -1.0f, -0.35f };

	waves_[2].amplitude = 11.4f;
	waves_[2].length	= 306.0f;
	waves_[2].speed		= 94.82f;
	waves_[2].q_ratio	= 0.0f;
	waves_[2].dir		= { -5.4f, -0.91f };

	waves_[3].amplitude = 1.62;
	waves_[3].length	= 149.1f;
	waves_[3].speed		= 200.0f;
	waves_[3].q_ratio	= 0.0f;
	waves_[3].dir		= { 1.0f, -1.0f };

	waves_[4].amplitude = 27.4;
	waves_[4].length	= 466.0f;
	waves_[4].speed		= 200.0f;
	waves_[4].q_ratio	= 0.0f;
	waves_[4].dir		= { 1.0f, 0.16f };

	waves_[5].amplitude = 3.7;
	waves_[5].length	= 188.1f;
	waves_[5].speed		= 100.0f;
	waves_[5].q_ratio	= 0.0f;
	waves_[5].dir		= { -1.0f, -0.66f };

	waves_[6].amplitude = 0.2;
	waves_[6].length	= 169.1f;
	waves_[6].speed		= 200.0f;
	waves_[6].q_ratio	= 0.0f;
	waves_[6].dir		= { -1.0f, -0.77f };

	waves_[7].amplitude = -0.4;
	waves_[7].length	= 122.1f;
	waves_[7].speed		= 200.0f;
	waves_[7].q_ratio	= 0.0f;
	waves_[7].dir		= { -1.0f, -0.28f };
}

SeaPlane::~SeaPlane() {}

void SeaPlane::Update()
{
	time_ += Time::DeltaTimeF();

	IShader& shader = Game::System<ShaderManager>().GetShader(ShaderType::SEA);
	SeaUVScrollShader& seaShader = dynamic_cast<SeaUVScrollShader&>(shader);
	MTImGui::DirectShow(
		[this,seaShader]()
		{
			ImGui::Image((void*)seaShader.noiseSRV_.Get(), ImVec2(128.0f, 128.0f));
		},
		"Noise Image",ShowType::EDITOR
	);
}

void SeaPlane::SetConstantBuffer()
{
	auto cBuf = Game::System<ShaderManager>().GetShader(ShaderType::SEA).GetConstantBuffer("Time");

	MTImGui::DirectShow(
		[this]()
		{
			auto dir = Light::GetDir();
			ImGui::DragFloat4("dir", dir.f,0.1f);
			Light::SetDir(dir);
			for (int i = 0; i < waves_.size(); i++)
			{
				ImGui::Text("%d wave", i);
				ImGui::PushID(i);
				ImGui::DragFloat("amp", &waves_[i].amplitude, 0.1f);
				ImGui::DragFloat("len", &waves_[i].length, 1.0f);
				ImGui::DragFloat("speed", &waves_[i].speed, 0.01f);
				ImGui::DragFloat("ratio", &waves_[i].q_ratio, 0.01f);
				ImGui::DragFloat("dir X", &waves_[i].dir.x, 0.01f,-1,1);
				ImGui::DragFloat("dir Y", &waves_[i].dir.y, 0.01f,-1,1);
				ImGui::PopID();
			}
			ImGui::DragInt("wave count", &waveCount_, 1, 1, 8);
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
