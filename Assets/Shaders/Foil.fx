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

    float detailStrength;
    float detailScale;
    float rainbowSaturation;
    float whiteHighlightStrength;
    
    float artworkFoil;
    float textFoil;
    float frameFoil;
    int useFoilMask;
    
    int foilStyle;
    float patternScale;
    float patternStrength;
    float padding;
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

float3 GetFoilNormal(float2 texCoord, float3 n, float3 t, float3 b)
{
    float2 detailUV = texCoord * detailScale;
    float waveX = sin(detailUV.x * 6.283185f + sin(detailUV.y * 0.816814f) * 0.5f);
    float waveY = sin(detailUV.y * 4.586725f + sin(detailUV.x * 1.068142f) * 0.5f);
    return normalize(n + t * waveX * detailStrength + b * waveY * detailStrength);
}

float GetRectangleMask(float2 texCoord, float2 minimum, float2 maximum)
{
    float feather = 0.01f;
    float2 lower = smoothstep(minimum, minimum + feather, texCoord);
    float2 upper = 1.0f - smoothstep(maximum - feather, maximum, texCoord);
    return lower.x * lower.y * upper.x * upper.y;
}

float GetFoilMask(float2 texCoord)
{
    if (useFoilMask == 0)
    {
        return 1.0f;
    }

    float artworkMask = GetRectangleMask(texCoord, float2(0.08f, 0.10f), float2(0.91f, 0.57f));
    float textMask = GetRectangleMask(texCoord, float2(0.08f, 0.57f), float2(0.92f, 0.92f));
    float mask = frameFoil;
    mask = lerp(mask, artworkFoil, artworkMask);
    mask = lerp(mask, textFoil, textMask);
    return mask;
}

float GetSegmentDistance(float2 samplePoint, float2 start, float2 end)
{
    float2 direction = end - start;
    float position = saturate(dot(samplePoint - start, direction) / dot(direction, direction));
    return length(samplePoint - (start + direction * position));
}

float GetChocoboMask(float2 texCoord)
{
    float2 patternUV = float2(texCoord.x * (28.0f / 39.0f), texCoord.y);
    patternUV *= patternScale;

    // stagger
    float row = floor(patternUV.y);
    patternUV.x += row * 0.5f;

    float2 samplePoint = frac(patternUV) - 0.5f;

    // mix footprint angle
    float side = fmod(row, 2.0f) * 2.0f - 1.0f;
    float angle = side * 0.3f;
    float c = cos(angle);
    float s = sin(angle);

    samplePoint = float2(samplePoint.x * c - samplePoint.y * s, samplePoint.x * s + samplePoint.y * c);

    // custom footfoot
    float2 root = float2(0.0f, 0.10f);
    float leftToe = GetSegmentDistance(samplePoint, root, float2(-0.15f, -0.12f));
    float middleToe = GetSegmentDistance(samplePoint, root, float2(0.0f, -0.23f));
    float rightToe = GetSegmentDistance(samplePoint, root, float2(0.15f, -0.12f));
    float toes = min(leftToe, min(middleToe, rightToe)) - 0.025f;
    float pad = length(samplePoint - root) - 0.045f;
    float distance = min(toes, pad);
    
    float edgeWidth = max(fwidth(distance), 0.001f);
    return 1.0f - smoothstep(-edgeWidth, edgeWidth, distance);
}

float GetPatternRandom(float2 value)
{
    return frac(sin(dot(value, float2(127.1f, 311.7f))) * 43758.5453f);
}

float3 GetFractureData(float2 texCoord)
{
    float2 patternUV = float2(texCoord.x * (28.0f / 39.0f), texCoord.y);
    patternUV *= patternScale;

    float2 cell = floor(patternUV);
    float2 localUV = frac(patternUV);

    // divide each cell into two triangles
    float sampleTriangle = step(localUV.y, localUV.x);
    float2 triangleId = cell * 2.0f + float2(sampleTriangle, 0.0f);

    // stable values for reflection direction and rainbow offset
    return float3(
        GetPatternRandom(triangleId),
        GetPatternRandom(triangleId + float2(19.37f, 7.13f)),
        GetPatternRandom(triangleId + float2(47.11f, 31.79f)));
}

float3 GetSurgeData(float2 texCoord)
{
    float2 patternUV = float2(texCoord.x * (28.0f / 39.0f), texCoord.y);
    patternUV *= patternScale;

    // bend the bands in two directions
    float warp = patternUV.x * 1.6f + patternUV.y * 0.8f;
    float phase = patternUV.x + patternUV.y * 0.35f + sin(patternUV.y * 2.4f) * 0.3f + sin(warp) * 0.12f;
    phase *= 6.283185f;

    // surface slopes follow the curved bands
    float slopeX = 1.0f + cos(warp) * 0.192f;
    float slopeY = 0.35f + cos(patternUV.y * 2.4f) * 0.72f + cos(warp) * 0.096f;
    float reflectionSlope = cos(phase);
    float band = 0.5f + sin(phase) * 0.5f;
    return float3(reflectionSlope * slopeX, reflectionSlope * slopeY, band);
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
    float3 printedColor =(materialEmissive.rgb + ambient + diffuse) * diffuseColor.rgb;

    // style values
    float3 fractureData = float3(0.5f, 0.5f, 0.5f);
    float3 surgeData = float3(0.0f, 0.0f, 0.5f);

    if (foilStyle == 2)
    {
        fractureData = GetFractureData(input.texCoord);
    }
    else if (foilStyle == 3)
    {
        surgeData = GetSurgeData(input.texCoord);
    }

    // rainbow position
    float angleOffset = dot(t, halfVector) + dot(b, halfVector) * 0.5f;
    float surfaceOffset =(input.texCoord.x - 0.5f) * 0.65f+ (input.texCoord.y - 0.5f) * 0.2f;
    float rainbowPosition =(angleOffset + surfaceOffset) * rainbowScale + rainbowShift;

    if (foilStyle == 2)
    {
        rainbowPosition +=(fractureData.z - 0.5f) * patternStrength * 0.6f;
    }
    else if (foilStyle == 3)
    {
        rainbowPosition +=(surgeData.z - 0.5f) * patternStrength * 0.4f;
    }

    float3 rainbowColor = GetRainbowColor(rainbowPosition);

    // rainbow saturation
    float brightness = dot(rainbowColor, float3(0.2126f, 0.7152f, 0.0722f));
    rainbowColor = lerp(brightness.xxx, rainbowColor, rainbowSaturation);

    // procedural surface detail
    float3 foilNormal = GetFoilNormal(input.texCoord, n, t, b);

    if (foilStyle == 2)
    {
        float2 tilt = (fractureData.xy - 0.5f) * patternStrength * 0.5f;

        foilNormal = normalize(foilNormal + t * tilt.x + b * tilt.y);
    }
    else if (foilStyle == 3)
    {
        float2 tilt = surgeData.xy * patternStrength * 0.15f;

        foilNormal = normalize(foilNormal + t * tilt.x + b * tilt.y);
    }

    float reflection = saturate(dot(foilNormal, halfVector));
    float foilMask = GetFoilMask(input.texCoord);

    // style pattern strength
    if (foilStyle == 1)
    {
        float tracks = GetChocoboMask(input.texCoord);
        float pattern = lerp(0.15f, 1.0f, tracks);

        foilMask *= lerp(1.0f, pattern, patternStrength);
    }
    else if (foilStyle == 3)
    {
        float pattern = lerp(0.35f, 1.0f, surgeData.z);

        foilMask *= lerp(1.0f, pattern, patternStrength);
    }

    // broad coloured reflection
    float highlight = pow(reflection, highlightPower);
    float foilAmount = highlight * d * foilStrength * foilMask;
    float3 foilColor =rainbowColor * lightSpecular.rgb * materialSpecular.rgb * foilAmount;

    // sharper white reflection
    float whiteHighlight = pow(reflection, highlightPower * 4.0f);
    float whiteAmount =whiteHighlight * d * whiteHighlightStrength * foilStrength * foilMask;
    float3 whiteColor =lightSpecular.rgb * materialSpecular.rgb * whiteAmount;
    float3 finalColor = printedColor + foilColor + whiteColor;
    return float4(finalColor, 1.0f);
}