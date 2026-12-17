#include "Texture2D.h"
#include <d3d11.h>
#include <DirectXTex.h>

#include "Utility/MTAssert.h"
#include "Utility/ReleaseUtility.h"
#include "Graphics/DirectX11Draw.h"
#pragma comment(lib,"DirectXTex.lib")

using namespace DirectX;
mtgb::Texture2D::Texture2D()
	: pSamplerLinear_ { nullptr }
	, pShaderResourceView_ { nullptr }
	, size_ { Vector2Int::Zero() }
{
}

mtgb::Texture2D::~Texture2D()
{
	pSamplerLinear_.Reset();
	pShaderResourceView_.Reset();
}

void mtgb::Texture2D::Load(const std::wstring& _fileName)
{
	HRESULT hResult {};
	TexMetadata metadata; // 画像の付属情報

	ScratchImage image; // 画像本体

	HRESULT hr = LoadFromWICFile(_fileName.c_str(), WIC_FLAGS::WIC_FLAGS_IGNORE_SRGB, &metadata, image);

	massert(SUCCEEDED(hr));

	D3D11_SAMPLER_DESC samDesc {};
	//samDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samDesc.Filter = D3D11_FILTER_ANISOTROPIC;

	// MEMO:座標が0～1を超えたらどうするのか
	// CLAMPだと0～1に制限
	// WRAPは繰り返し
	// MIRRORは反転する 1超えたら0に、0超えたら1に
	samDesc.AddressU	   = D3D11_TEXTURE_ADDRESS_WRAP;
	samDesc.AddressV	   = D3D11_TEXTURE_ADDRESS_WRAP;
	samDesc.AddressW	   = D3D11_TEXTURE_ADDRESS_WRAP;
	samDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	hr = DirectX11Draw::pDevice_->CreateSamplerState(&samDesc, pSamplerLinear_.GetAddressOf());
	massert(SUCCEEDED(hr));

	D3D11_SHADER_RESOURCE_VIEW_DESC srv {};
	// RGBA8ビットずつ
	srv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	srv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;

	// ミップマップの枚数
	srv.Texture2D.MipLevels = 1;

	hr = CreateShaderResourceView(
		DirectX11Draw::pDevice_.Get(),
		image.GetImages(),
		image.GetImageCount(),
		metadata,
		pShaderResourceView_.GetAddressOf()
	);
	massert(SUCCEEDED(hr));

	size_ = { static_cast<int>(metadata.width), static_cast<int>(metadata.height) };
}
