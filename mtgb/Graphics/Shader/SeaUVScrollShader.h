#pragma once
#include "IShader.h"

namespace mtgb
{
	/// <summary>
	/// UVをスクロールさせるシェーダー
	/// </summary>
	class SeaUVScrollShader : public IShader
	{
	  public:
		struct WaveConstantBuffer
		{
			float amplitude { 0.1f };
			float length {0.1f};
			float q_ratio { 0.1f };
			float speed {0.1f};
			Vector2 dir {1.0f,0.0f};
			float padding[2];
		};
		struct TimeBuffer
		{
			float g_time;
			float g_padding[3];
			WaveConstantBuffer waves[4];
			int wave_count;
			Vector3 g_padding_2;
		};
		struct ConstantBuffer
		{
			Matrix4x4 g_matrixWorldViewProj; // ワールド・ビュー・プロジェクション行列
			Matrix4x4 g_matrixNormalTrans;	 // 回転行列と拡大行列の逆行列
			Matrix4x4 g_matrixWorld;		 // ワールド行列
			Matrix4x4 g_matrixViewProj;		 // ビュー・プロジェクション行列
			Vector4 g_lightDirection;		 // ライトの向き
			Vector4 g_diffuse;				 // 光があたったときへの拡散反射光(マテリアル色)
			Vector4 g_ambient;				 // 全体的な環境光 (光が当たらない場所にも明るく)
			Vector4 g_speculer;				 // 鏡面反射 (Lambertの場合は0)
			Vector4 g_cameraPosition;		 // カメラの位置（ハイライトの計算に必要）
			Vector4 g_scale;
			FLOAT g_shininess;				 // スペキュラの強さ
			BOOL g_isTexture;				 // テクスチャの有無
			Vector2 g_padding;
		};

		void Initialize(ID3D11Device* _pDevice) override;
		// IShader を介して継承されました
		void Draw(ID3D11DeviceContext* _pCtx, const Transform& _transform, MeshAsset* _pAsset, int _frame) override;

	  private:
	};
} // namespace mtgb