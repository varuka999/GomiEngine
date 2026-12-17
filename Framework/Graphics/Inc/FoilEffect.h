#pragma once

#include "ConstantBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "DirectionalLight.h"
#include "Material.h"
#include "Sampler.h"

namespace GomiEngine::Graphics
{
    class Camera;
    class RenderObject;

    class FoilEffect
    {
    public:
        void Initialize(const std::filesystem::path& shaderPath);
        void Terminate();

        void Begin();
        void End();

        void Render(const RenderObject& renderObject);
        void DebugUI();

        void SetCamera(const Camera& camera);
        void SetDirectionalLight(const DirectionalLight& directionalLight);

        void SetArtworkFoil(int foilNumber);

    private:
        int GetActiveFoilStyle() const;

        struct TransformData
        {
            Math::Matrix4 wvp;
            Math::Matrix4 world;
            Math::Vector3 viewPosition;
            float padding = 0.0f;
        };

        struct SettingsData
        {
            float foilStrength = 0.8f;
            float rainbowScale = 1.0f;
            float rainbowShift = 0.0f;
            float highlightPower = 8.0f;

            float detailStrength = 0.026f;
            float detailScale = 80.0f;
            float rainbowSaturation = 1.0f;
            float whiteHighlightStrength = 0.3f;

            float artworkFoil = 1.0f;
            float textFoil = 1.0f;
            float frameFoil = 1.0f;
            int useFoilMask = 1;

            int foilStyle = 0;
            float patternScale = 16.0f;
            float patternStrength = 0.8f;
            float padding = 0.0f;
        };

        bool mUseFoil = true;
        bool mUseArtworkFoil = true;
        int mArtworkFoil = 1;

        using TransformBuffer = TypedConstantBuffer<TransformData>;
        TransformBuffer mTransformBuffer;

        using LightBuffer = TypedConstantBuffer<DirectionalLight>;
        LightBuffer mLightBuffer;

        using MaterialBuffer = TypedConstantBuffer<Material>;
        MaterialBuffer mMaterialBuffer;

        using SettingsBuffer = TypedConstantBuffer<SettingsData>;
        SettingsBuffer mSettingsBuffer;

        VertexShader mVertexShader;
        PixelShader mPixelShader;
        Sampler mSampler;

        const Camera* mCamera = nullptr;
        const DirectionalLight* mDirectionalLight = nullptr;
        SettingsData mSettingsData;
    };
}
