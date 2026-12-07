Texture2D g_texture : register(t0); // テクスチャ
SamplerState g_sampler : register(s0); // テクスチャのサンプラ

#define MAX_WAVE_COUNT 4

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
};

struct Wave
{
    float amp;
    float length;
    float q_ratio;
    float speed;
    float2 dir;
    float2 padding_wave;
};
cbuffer Time : register(b1)
{
    float g_time;
    float3 g_padding;
    Wave waves[MAX_WAVE_COUNT];
    int wave_count;
    float3 g_padding_2;
}

float3 CalcGerstnerWave(float2 xz, float time, Wave wave)
{
    // https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models
    // amp
    float A = wave.amp * g_scale.z;
    // dir
    float2 D = wave.dir;
    // 波の高さ
    float l = wave.length;
    // freq
    // https://ja.wikipedia.org/wiki/%E6%B3%A2%E6%95%B0 角波数 2π/l
    float W = 2 * 3.14 / l;
    // 速度
    float speed = wave.speed;
    // 位相
    float phi = W* speed;
    // 険しさ
    // Equation 9 Qi = 1 / W * A
    float Q = 1 / (W * A) * wave.q_ratio * g_scale.z;
    float t = time;
    float theta = W * dot(D, xz) + phi * t;
    // 時間
    float3 ret;
    ret.x = Q * A * D.x * cos(theta);
    ret.z = Q * A * D.y * cos(theta);
    ret.y = A * sin(theta);
    return ret;
}
float3 CalcGerstnerWaveNormal(float2 xz, float time, Wave waveParam)
{
    // https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models
    // amp
    float A = waveParam.amp * g_scale.z;
    // dir
    float2 D = waveParam.dir;
    // 波の高さ
    float l = waveParam.length;
    // freq
    // https://ja.wikipedia.org/wiki/%E6%B3%A2%E6%95%B0 角波数 2π/l
    float W = 2 * 3.14 / l;
    // 速度
    float speed = waveParam.speed;
    // 位相
    float phi = W * speed;
    // 険しさ
    // Equation 9 Qi = 1 / W * A
    float Q = 1 / (W * A) * waveParam.q_ratio;
    float t = time;
    // 時間
    float3 ret = float3(1, 1, 1);
    float3 wave = CalcGerstnerWave(xz, time,waveParam);
    
    float theta = W * dot(D.xy, wave.xz) + phi * t;
    ret.x = -(D.x * W * A * cos(theta));
    ret.z = -(D.y * W * A * cos(theta));
    ret.y = 1 - (Q * W * A * sin(theta));
    return ret;
    
}
/*
* 頂点シェーダ
*/
VS_OUT VS(float4 position : POSITION, float4 normal : NORMAL, float2 uv : TEXCOORD)
{
    VS_OUT outData;

    float4 worldPos = mul(position, g_matrixW);    
    
    float3 wave = float3(0, 0, 0);
    float3 waveN = float3(0, 0, 0);
    for (int i = 0; i < wave_count;i++)
    {
        wave += CalcGerstnerWave(worldPos.xz, g_time,waves[i]);
        waveN += CalcGerstnerWaveNormal(wave.xz, g_time,waves[i]);
    }
    worldPos.xyz += wave;
    
    outData.position = mul(worldPos, g_matrixVP);
    outData.normal.xyz = float3(0,1,0);
    //outData.normal.xyz = waveN;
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
    float4 lightDir = normalize(g_lightDir);
    
    // 法線
    input.normal = normalize(input.normal);
    
    // 
    float4 shade = saturate(dot(input.normal, -lightDir));
    // shade.xyz = float3(1, 1, 1);
    shade.a = 1;
    
    
    float4 diffuse;
    if (g_hasTexture == true)
    {
        float scrollSpeedX = 0.05f;
        float scrollSpeedY = 0.0f;
       
        float offsetX = g_time * scrollSpeedX;
        float offsetY = g_time * scrollSpeedY;
    
        float2 scrolledUV = input.uv;
        scrolledUV.x += offsetX;
        scrolledUV.y += offsetY;
    
        diffuse = g_texture.Sample(g_sampler, scrolledUV);
    }
    else
    {
        diffuse = g_diffuseColor;
    }
    
    // 環境光
    float4 ambient = float4(1, 1, 1, 1);
    
    // 鏡面反射成分
    float4 specuer = float4(0, 0, 0, 0);
    if (g_speculerColor.a != 0)
    {
        float4 r = reflect(lightDir, input.normal);
        specuer = pow(saturate(dot(r, input.eye)), g_shuniness) * g_speculerColor;
    }
    
    // 最終的な色
    
    float4 color = diffuse * shade + diffuse * ambient;
    
    return color;
}