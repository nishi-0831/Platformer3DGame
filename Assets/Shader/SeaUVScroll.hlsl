Texture2D g_texture : register(t0); // テクスチャ
Texture2D g_noise_texture : register(t1);
SamplerState g_sampler : register(s0); // テクスチャのサンプラ
SamplerState g_noise_sampler : register(s1); // テクスチャのサンプラ

#define MAX_WAVE_COUNT 8
#define PI 3.14159265359
cbuffer global : register(b0)
{
    matrix g_matrixWVP; // ワールド・ビュー・プロジェクションの合成行列
    matrix g_matrixNormalTrans; // 法線の変換行列 (回転行列)
    matrix g_matrixW; // ワールド変換行列
    matrix g_matrixVP; // ビュー・プロジェクション行列
    float4 g_lightDir; // 環境光線
    float4 g_diffuseColor; // マテリアルの色
    float4 g_ambientColor; // 影の色
    float4 g_speculerColor; // スペキュラーからの色
    float4 g_cameraPosition; // 視点 (カメラの座標)
    float4 g_scale;
    float g_shuniness; // ハイライトの強さ
    bool g_hasTexture; // テクスチャを持っているか
    float2 padding;
};

struct VS_OUT
{
    float4 position : SV_POSITION; // 位置
    float4 normal : NORMAL0; // 法線
    float2 uv : TEXCOORD; // uv座標
    float4 eye : NORMAL1;
    float4 binormal : NORMAL2;
    float4 tangent : NORMAL3;
};

struct Wave
{
    float amp;
    float length;
    float q_ratio;
    float speed;
    float2 dir;
    float2 padding;
};
cbuffer Time : register(b1)
{
    float g_time;
    float3 g_padding;
    Wave waves[MAX_WAVE_COUNT];
    int wave_count;
    float3 g_padding_2;
}


void CalcGerstnerWave(float2 xz, float time, Wave wave, inout float3 offset, inout float3 tangentX, inout float3 tangentZ)
{
    // https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models
    // dir
    float2 D = normalize(wave.dir);
    // 波の高さ
    float l = wave.length;
    // freq
    // https://ja.wikipedia.org/wiki/%E6%B3%A2%E6%95%B0 角波数 2π/l
    float W = 2 * PI / l;
    // 速度
    float speed = wave.speed;
    // 位相
    float phi = W * speed;
    // amp
    float A = wave.amp;
    
    // 険しさ
    float Q = wave.q_ratio / W * A;
    float t = time;
    float theta = W * dot(D, xz) + phi * t;
    float sinT = sin(theta);
    float cosT = cos(theta);
    // 時間
    float3 ret;
    offset.x += wave.q_ratio * A * D.x * cosT;
    offset.z += wave.q_ratio * A * D.y * cosT;
    offset.y += A * sinT;
    
    float QWA = Q * W * A;
    float WA = W * A;
    tangentX.x += -QWA * D.x * D.x * sinT;
    tangentX.y += WA * D.x * cosT;
    tangentX.z += -QWA * D.x * D.y * sinT;

    tangentZ.x += -QWA * D.x * D.y * sinT;
    tangentZ.y += WA * D.y * cosT; //
    tangentZ.z += -QWA * D.y * D.y * sinT;
}

float3 BlendWaterNormal(
    float2 uv,
    float time,
    float3 worldNormal,
    float3 worldTangent,
    float3 worldBinormal,
    float normalStrength,
    Texture2D tex
)
{
    float2 uv1 = uv * 1.0 + float2(0.03, 0.02) * time;
    float2 uv2 = uv * 2.3 + float2(-0.02, 0.04) * time;

    // RNM(eoriented Normal Mapping)
    float3 n1 = tex.Sample(g_noise_sampler, uv1).xyz * 2.0 - 1.0;
    float3 n2 = tex.Sample(g_noise_sampler, uv2).xyz * 2.0 - 1.0;
    float3 detailNormal = normalize(float3(
        (n1.xy + n2.xy) * normalStrength,
        n1.z * n2.z
    ));

    float3x3 TBN = float3x3(
        normalize(worldTangent),
        normalize(worldBinormal),
        normalize(worldNormal)
    );

    return normalize(mul(detailNormal, TBN));
}

float3 BlendWaterNormalVS(
    float2 uv,
    float time,
    float3 worldNormal,
    float3 worldTangent,
    float3 worldBinormal,
    float normalStrength,
    Texture2D tex
)
{
    float2 uv1 = uv * 1.0 + float2(0.03, 0.02) * time;
    float2 uv2 = uv * 2.3 + float2(-0.02, 0.04) * time;

    // RNM(eoriented Normal Mapping)
    float3 n1 = tex.SampleLevel(g_noise_sampler, uv1,0).xyz * 2.0 - 1.0;
    float3 n2 = tex.SampleLevel(g_noise_sampler, uv2,0).xyz * 2.0 - 1.0;

    float3 detailNormal = normalize(float3(
        (n1.xy + n2.xy) * normalStrength,
        n1.z * n2.z
    ));

    float3x3 TBN = float3x3(
        normalize(worldTangent),
        normalize(worldBinormal),
        normalize(worldNormal)
    );

    return normalize(mul(detailNormal, TBN));
}
/*
* 頂点シェーダ
*/
VS_OUT VS(float4 position : POSITION, float4 normal : NORMAL, float2 uv : TEXCOORD)
{
    VS_OUT outData;

    float4 worldPos = mul(position, g_matrixW);
    float3 offset = float3(0, 0, 0);
    float3 tangentX = float3(1, 0, 0);
    float3 tangentZ = float3(0, 0, 1);
    
    // 波の合成
    for (int i = 0; i < wave_count; i++)
    { 
        CalcGerstnerWave(worldPos.xz, g_time, waves[i], offset, tangentX, tangentZ);
    }
    worldPos.xyz += float3(offset.x, offset.y, offset.z);
    
    // 法線計算
    float3 waveNormal = normalize(cross(tangentZ, tangentX));
    if (waveNormal.y < 0.0f)
    {
        waveNormal = -waveNormal;
    }
    
    // ノイズのテクスチャから成分を取ってきて、頂点の座標を変形
    float scrollSpeedX = 0.1f;
    float scrollSpeedY = 0.0f;
    float offsetX = g_time * 0.1;
    float offsetY = g_time * 0;
    float3 n1 = BlendWaterNormalVS
    (uv + float2(offsetX, offsetY), g_time, normalize(waveNormal), normalize(tangentX), normalize(tangentZ), 1, g_noise_texture);
    
    float height = 100;
    waveNormal += n1;
    worldPos.xyz += n1 * 100;
    outData.binormal.xyz = tangentZ;
    outData.tangent.xyz = tangentX;
    outData.position = mul(worldPos, g_matrixVP);
    outData.normal.xyz = waveNormal;
    // 法線の変形
    // 視線ベクトル
    outData.eye = normalize(g_cameraPosition - worldPos);
        
    // XZ軸のスケールを使用
    // UV座標
    outData.uv = uv;
    
    
    return outData;
}

float4 PS(VS_OUT input) : SV_Target
{
    float scrollSpeedX = 0.05f;
    float scrollSpeedY = 0.0f;
       
    float offsetX = g_time * scrollSpeedX;
    float offsetY = g_time * scrollSpeedY;
    
    float2 scrolledUV = input.uv;
    scrolledUV.x += offsetX;
    scrolledUV.y += offsetY;
    
    float2 uvN = input.uv + float2(1, 0.0);
    // 光源方向
    float3 lightDir = normalize(g_lightDir);
    
    // 法線
    input.normal = normalize(input.normal);
    float3 t = normalize(input.tangent.xyz);
    float3 b = normalize(input.binormal.xyz);
    float3 n = normalize(input.normal.xyz);
    float3x3 tbn = float3x3(t, b, n);
    float3 noiseNormal = BlendWaterNormal(input.uv, g_time, input.normal.xyz, input.tangent.xyz, input.binormal.xyz, 1.0, g_noise_texture);
    float3 normalW = noiseNormal;
        
    float4 texColor = float4(0.0f, 0.4f, 1.0f, 1.0f);
    if (g_hasTexture)
    {
        // 青色にするため、意図的にサンプリングしていない
        //texColor = g_texture.Sample(g_sampler, scrolledUV);
    }
    float3 albedo = texColor.rgb * g_diffuseColor.rgb;
    float3 N = normalize(normalW.xyz);
    float3 V = normalize(input.eye.xyz);

    float3 L = normalize(-g_lightDir.xyz);
    float NdotL = saturate(dot(N, L));
       // 環境光・拡散反射
    float3 ambient = texColor.rgb * float3(0.5,0.5,0.5);
    float3 diffuse = albedo * NdotL;

    // Blinn-Phong 鏡面反射
    float3 specular = float3(0.0f, 0.0f, 0.0f);
    if (NdotL > 0.0f && g_speculerColor.a > 0.0f)
    {
        float3 H = normalize(L + V);
        float specularPower = pow(
            saturate(dot(N, H)),
            max(g_shuniness, 1.0f));

        specular = g_speculerColor.rgb * specularPower;
    }

    float3 color = ambient + diffuse + specular;
    float alpha = texColor.a * g_diffuseColor.a;
    return float4(color, alpha);
}