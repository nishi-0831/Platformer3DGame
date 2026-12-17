#include "SeaUVScrollShader.h"
#include "Camera/CameraSystem.h"
#include "Core/Time/GameTime.h"
#include "Graphics/Light.h"
#include <FastNoiseLite/FastNoiseLite.h>

static void CreateNoiseSRV(ID3D11Device* _pDevice,ID3D11ShaderResourceView** _ppSRV)
{
	// ノイズ作成に使うオブジェクト
	FastNoiseLite noise;
	// ノイズの種類を設定
	noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
	noise.SetFractalType(FastNoiseLite::FractalType_FBm);
	noise.SetFrequency(0.025f);
	noise.SetFractalLacunarity(2.0f);
	noise.SetFractalOctaves(5);
	noise.SetFractalGain(0.53);
	UINT width = 256;
	UINT height = 256;
	std::vector<float> noiseData(width * height);
	int index = 0;

	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			noiseData[index++] = noise.GetNoise((float)x, (float)y);
		}
	}

	D3D11_TEXTURE2D_DESC texDesc = {};
	texDesc.Width				 = width;
	texDesc.Height				 = height;
	texDesc.MipLevels			 = 1;
	texDesc.ArraySize			 = 1;
	texDesc.Format				 = DXGI_FORMAT_R32_FLOAT;
	texDesc.SampleDesc.Count	 = 1;
	texDesc.SampleDesc.Quality	 = 0;
	texDesc.Usage				 = D3D11_USAGE_IMMUTABLE; // 初期化後は書き換えない
	texDesc.BindFlags			 = D3D11_BIND_SHADER_RESOURCE;
	texDesc.CPUAccessFlags		 = 0;
	texDesc.MiscFlags			 = 0;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem				= noiseData.data();
	initData.SysMemPitch			= width * sizeof(float); // 1行あたりのバイト数

	ComPtr<ID3D11Texture2D> pTex;
	HRESULT hr = _pDevice->CreateTexture2D(&texDesc, &initData, pTex.GetAddressOf());
	massert(SUCCEEDED(hr));

	 D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
	srvDesc.Format							= texDesc.Format;
	srvDesc.ViewDimension					= D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MostDetailedMip		= 0;
	srvDesc.Texture2D.MipLevels				= 1;

	_pDevice->CreateShaderResourceView(pTex.Get(), &srvDesc, _ppSRV);
}

void mtgb::SeaUVScrollShader::Initialize(ID3D11Device* _pDevice)
{
	InitializeCommonGpuResources(_pDevice, L"Shader/SeaUVScroll.hlsl");

	CD3D11_RASTERIZER_DESC cRasterizerDesc = CD3D11_RASTERIZER_DESC(D3D11_RASTERIZER_DESC {
		.FillMode			   = D3D11_FILL_SOLID, // 塗りつぶし: solid
		.CullMode			   = D3D11_CULL_BACK,  // カリング: 陰面消去
		.FrontCounterClockwise = FALSE,			   // 三角形の正面向き = 時計回り
		.DepthBias			   = {},
		.DepthBiasClamp		   = {},
		.SlopeScaledDepthBias  = {},
		.DepthClipEnable	   = true, // クリッピングを有効にする
		.ScissorEnable		   = {},
		.MultisampleEnable	   = {},
		.AntialiasedLineEnable = {},
	});
	_pDevice->CreateRasterizerState(&cRasterizerDesc, pRasterizerState_.ReleaseAndGetAddressOf());

	 D3D11_SAMPLER_DESC sampDesc = {};
	sampDesc.Filter				= D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampDesc.AddressU			= D3D11_TEXTURE_ADDRESS_WRAP; // 繰り返し
	sampDesc.AddressV			= D3D11_TEXTURE_ADDRESS_WRAP; // 繰り返し
	sampDesc.AddressW			= D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.ComparisonFunc		= D3D11_COMPARISON_NEVER;
	sampDesc.MinLOD				= 0;
	sampDesc.MaxLOD				= D3D11_FLOAT32_MAX;
	_pDevice->CreateSamplerState(&sampDesc,noiseSampler_.ReleaseAndGetAddressOf());

	CreateNoiseSRV(_pDevice, noiseSRV_.GetAddressOf());
	normalTexture_ = new Texture2D();
	normalTexture_->Load(L"Image/NormalMap.png");
}

void mtgb::SeaUVScrollShader::Draw(
	ID3D11DeviceContext* _pCtx,
	const Transform& _transform,
	MeshAsset* _pAsset,
	int _frame
)
{
	using namespace DirectX;
	DirectX11Draw::SetIsWriteToDepthBuffer(true);
	// 描画情報をシェーダに渡す
	UINT stride { sizeof(Vertex) };
	UINT offset { 0 };
	_pCtx->IASetVertexBuffers(0, 1, _pAsset->pVertexBuffer.GetAddressOf(), &stride, &offset);

	// 使用するコンスタントバッファをシェーダに伝える
	auto itr = cBufferMap_.find("global");
	if (itr == cBufferMap_.end())
	{
		assert(false);
		return;
	}
	auto& cBuffer = itr->second;
	cBuffer.BindVS(_pCtx);
	cBuffer.BindPS(_pCtx);

	itr = cBufferMap_.find("Time");
	if (itr == cBufferMap_.end())
	{
		assert(false);
		return;
	}

	auto& timeCBuffer = itr->second;
	timeCBuffer.BindVS(_pCtx);
	timeCBuffer.BindPS(_pCtx);
	timeCBuffer.ApplyChanges(_pCtx);
	// カメラシステムへのアクセス用
	const CameraSystem& CAMERA { Game::System<CameraSystem>() };
	
	// パーリンノイズ設定
	auto srv = normalTexture_->GetShaderResourceView();
	auto sampler = normalTexture_->GetSamplerState();
	_pCtx->PSSetSamplers(1, 1, &sampler);
	_pCtx->PSSetShaderResources(1, 1, &srv);
	_pCtx->VSSetSamplers(1, 1, &sampler);
	_pCtx->VSSetShaderResources(1, 1, &srv);	
	 
	// シェーダのコンスタントバッファーに各種データを渡す
	for (DWORD i = 0; i < _pAsset->materialCount; i++)
	{
		_pCtx->IASetIndexBuffer(_pAsset->ppIndexBuffer[i].Get(), DXGI_FORMAT_R32_UINT, 0);

		// パラメータの受け渡し
		D3D11_MAPPED_SUBRESOURCE pdata_;
		ConstantBuffer cb {};
		Matrix4x4 mWorld {};
		_transform.GenerateWorldMatrix(&mWorld);

		Matrix4x4 mView {}; // ビュー行列
		CAMERA.GetViewMatrix(&mView);

		Matrix4x4 mProj {}; // プロジェクション行列
		CAMERA.GetProjMatrix(&mProj);

		cb.g_matrixWorldViewProj = XMMatrixTranspose(mWorld * mView * mProj);
		cb.g_matrixWorld		 = XMMatrixTranspose(mWorld);
		cb.g_matrixViewProj		 = XMMatrixTranspose(mView * mProj);

		XMMATRIX matRotate_, rotateX_, rotateY_, rotateZ_;
		rotateX_   = XMMatrixRotationX(XMConvertToRadians(_transform.rotate.f[0]));
		rotateY_   = XMMatrixRotationY(XMConvertToRadians(_transform.rotate.f[1]));
		rotateZ_   = XMMatrixRotationZ(XMConvertToRadians(_transform.rotate.f[2]));
		matRotate_ = rotateZ_ * rotateY_ * rotateX_;

		XMMATRIX matScale_ = XMMatrixScaling(_transform.scale.x, _transform.scale.y, _transform.scale.z);

		cb.g_matrixNormalTrans = XMMatrixTranspose(matRotate_ * XMMatrixInverse(nullptr, matScale_));
		cb.g_ambient		   = _pAsset->materials[i].ambient;
		cb.g_diffuse		   = _pAsset->materials[i].diffuse;
		cb.g_speculer		   = _pAsset->materials[i].specular;
		cb.g_shininess		   = _pAsset->materials[i].shininess;
		CAMERA.GetPosition(&cb.g_cameraPosition);
		cb.g_scale = Vector4(_transform.scale.x, _transform.scale.y, _transform.scale.z, 0.0f);

		cb.g_lightDirection = Light::GetDir(); // ライトの向き
		cb.g_isTexture		= (_pAsset->materials[i].pTexture != nullptr);

		cBuffer.SetConstantBuffer(cb);
		cBuffer.ApplyChanges(_pCtx);

		if (cb.g_isTexture)
		{
			ID3D11SamplerState* pSampler = _pAsset->materials[i].pTexture->GetSamplerState();
			_pCtx->PSSetSamplers(0, 1, &pSampler);

			ID3D11ShaderResourceView* pShaderResourceView = _pAsset->materials[i].pTexture->GetShaderResourceView();
			_pCtx->PSSetShaderResources(0, 1, &pShaderResourceView);
		}
		else
		{
			_pCtx->PSSetSamplers(0, 1, DirectX11Draw::pDefaultSamplerState_.GetAddressOf());

			ID3D11ShaderResourceView* pNullSRV = nullptr;
			_pCtx->PSSetShaderResources(0, 1, &pNullSRV);
		}

		// ポリゴンメッシュを描画する
		_pCtx->DrawIndexed(_pAsset->materials[i].polygonCount * 3, 0, 0);
	}
}
