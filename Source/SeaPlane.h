#pragma once
#include <mtgb.h>
#include <Graphics/Shader/SeaUVScrollShader.h>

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
	std::vector<mtgb::SeaUVScrollShader::WaveConstantBuffer> waves_;
	int waveCount_;
};