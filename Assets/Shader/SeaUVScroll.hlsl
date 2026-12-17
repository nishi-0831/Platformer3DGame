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
    float3 worldPos : POSITION;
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

void CalcGerstnerWave(float2 xz, float time, Wave wave, inout float3 offset, inout float3 binormal, inout float3 tangent)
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
    float Q = wave.q_ratio / (W * A);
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
    binormal.x += QWA * D.x * D.x * sinT;
    binormal.y += WA * D.x * cosT;
    binormal.z += QWA * D.x * D.y * sinT;

    tangent.x += QWA * D.x * D.y * sinT;
    tangent.y += WA * D.y * cosT; //
    tangent.z += QWA * D.y * D.y * sinT;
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
    float2 uv1 = uv * 8.8 + float2(0.05, 0.07) * time;
    float2 uv2 = uv * 4.3 + float2(-0.1, 0.08) * time;

    float3 n1 = tex.Sample(g_noise_sampler, uv1).xyz * 2.0 - 1.0;
    float3 n2 = tex.Sample(g_noise_sampler, uv2).xyz * 2.0 - 1.0;

    float3 detailNormal = normalize(float3(
        (n1.xy + n2.xy) * normalStrength,
        sqrt(saturate(1.0 - dot(n1.xy, n2.xy)))
    ));
    
    float3 N = normalize(worldNormal);
    float3 T = normalize(worldTangent);
    if (length(T - dot(T,N) * N) < 1e-4f)
    {
        float3 upRef = (abs(N.y) < 0.99f) ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
        T = normalize(cross(upRef, N));
    }
    else
    {
        // グラム・シュミットの直交化
        T = normalize(T - dot(T, N) * N);
    }
    float3 B = normalize(cross(N, T));
    float3x3 TBN = float3x3(
        T,
        B,
        N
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
    float3 binormal = float3(1, 0, 0);
    float3 tangent = float3(0, 0, 1);
    
    // 波の合成
    for (int i = 0; i < wave_count; i++)
    { 
        CalcGerstnerWave(worldPos.xz, g_time, waves[i], offset, binormal, tangent);
    }
    
    worldPos.xyz += float3(offset.x, offset.y, offset.z);
    
    // 法線計算
    float3 waveNormal = normalize(cross(tangent, binormal));
    if (waveNormal.y < 0.0f)
    {
       waveNormal = -waveNormal;
    }

    outData.binormal.xyz = binormal;
    outData.tangent.xyz = tangent;
    outData.position = mul(worldPos, g_matrixVP);
    outData.normal.xyz = waveNormal;
    outData.normal.w = 1.0;
    outData.worldPos = worldPos.xyz;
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
    // 光源方向
    float3 lightDir = normalize(g_lightDir);
    
    // 法線
    input.normal = normalize(input.normal);
    input.tangent = normalize(input.tangent);
    input.binormal = normalize(input.binormal);
    float3 noiseNormal = BlendWaterNormal(input.uv, g_time, input.normal.xyz, input.tangent.xyz, input.binormal.xyz, 0.25, g_noise_texture);
    
    float3 normalW = noiseNormal;
    
    float4 texColor = float4(0.0f, 0.71f, 0.8f, 1.0f);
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
    if ( g_speculerColor.a > 0.0f)
    {
        float3 H = normalize(L + V);
        float specularPower = pow(
            saturate(dot(N, H)),
            max(g_shuniness, 16.0f));

        specular = g_speculerColor.rgb * specularPower;
    }

    float3 color = ambient + diffuse + specular;
    float alpha = texColor.a * g_diffuseColor.a;

    return float4(color, alpha);
}