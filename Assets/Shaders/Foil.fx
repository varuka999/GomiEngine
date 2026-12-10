// card material with a broad rainbow foil sheen

cbuffer TransformBuffer : register(b0)
{
    matrix wvp;
    matrix world;
    float3 viewPosition;
}

cbuffer LightBuffer : register(b1)
{
    float4 lightAmbient;
    float4 lightDiffuse;
    float4 lightSpecular;
    float3 lightDirection;
}

cbuffer MaterialBuffer : register(b2)
{
    float4 materialEmissive;
    float4 materialAmbient;
    float4 materialDiffuse;
    float4 materialSpecular;
    float materialShininess;
}

cbuffer SettingsBuffer : register(b3)
{
    float foilStrength;
    float rainbowScale;
    float rainbowShift;
    float highlightPower;
}

SamplerState textureSampler : register(s0);

Texture2D diffuseMap : register(t0);

struct VS_INPUT
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float2 texCoord : TEXCOORD;
};

struct VS_OUTPUT
{
    float4 position : SV_Position;
    float3 worldNormal : NORMAL;
    float3 worldTangent : TANGENT;
    float2 texCoord : TEXCOORD0;
    float3 dirToLight : TEXCOORD1;
    float3 dirToView : TEXCOORD2;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = mul(float4(input.position, 1.0f), wvp);
    output.worldNormal = mul(input.normal, (float3x3) world);
    output.worldTangent = mul(input.tangent, (float3x3) world);
    output.texCoord = input.texCoord;
    output.dirToLight = -lightDirection;

    float4 worldPos = mul(float4(input.position, 1.0f), world);
    output.dirToView = viewPosition - worldPos.xyz;

    return output;
}

float3 GetRainbowColor(float value)
{
    float3 offsets = float3(0.0f, 0.333333f, 0.666667f);
    return 0.5f + 0.5f * cos((value + offsets) * 6.283185f);
}

float4 PS(VS_OUTPUT input) : SV_Target
{
    float3 n = normalize(input.worldNormal);
    float3 t = normalize(input.worldTangent);
    float3 b = normalize(cross(n, t));

    float3 light = normalize(input.dirToLight);
    float3 view = normalize(input.dirToView);
    float3 halfVector = normalize(light + view);

    // printed card
    float4 diffuseColor = diffuseMap.Sample(textureSampler, input.texCoord);

    float d = saturate(dot(light, n));
    float3 ambient = lightAmbient.rgb * materialAmbient.rgb;
    float3 diffuse = d * lightDiffuse.rgb * materialDiffuse.rgb;

    float3 printedColor = (materialEmissive.rgb + ambient + diffuse) * diffuseColor.rgb;

    // rainbow position responds to light and viewing direction
    float angleOffset = dot(t, halfVector) + dot(b, halfVector) * 0.5f;

    // spread the rainbow across the flat card
    float surfaceOffset = (input.texCoord.x - 0.5f) * 0.65f + (input.texCoord.y - 0.5f) * 0.2f;

    float rainbowPosition = (angleOffset + surfaceOffset) * rainbowScale + rainbowShift;

    float3 rainbowColor = GetRainbowColor(rainbowPosition);

    // broad coloured reflection
    float highlight = pow(saturate(dot(n, halfVector)), highlightPower);
    float foilAmount = highlight * d * foilStrength;

    float3 foilColor = rainbowColor * lightSpecular.rgb * materialSpecular.rgb * foilAmount;

    float3 finalColor = printedColor + foilColor;
    return float4(finalColor, 1.0f);
}