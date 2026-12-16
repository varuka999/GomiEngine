#include "Precompiled.h"
#include "FoilEffect.h"

#include "Camera.h"
#include "VertexTypes.h"
#include "RenderObject.h"

using namespace GomiEngine;
using namespace GomiEngine::Graphics;

void FoilEffect::Initialize(const std::filesystem::path& shaderPath)
{
	mTransformBuffer.Initialize();
	mLightBuffer.Initialize();
	mMaterialBuffer.Initialize();
	mSettingsBuffer.Initialize();

	mVertexShader.Initialize<Vertex>(shaderPath);
	mPixelShader.Initialize(shaderPath);
	mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
}
void FoilEffect::Terminate()
{
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mSettingsBuffer.Terminate();
	mMaterialBuffer.Terminate();
	mLightBuffer.Terminate();
	mTransformBuffer.Terminate();
}
void FoilEffect::Begin()
{
	mVertexShader.Bind();
	mPixelShader.Bind();
	mSampler.BindPS(0);

	mTransformBuffer.BindVS(0);
	mLightBuffer.BindVS(1);
	mLightBuffer.BindPS(1);
	mMaterialBuffer.BindPS(2);
	mSettingsBuffer.BindPS(3);

	SettingsData settings = mSettingsData;
	const int activeStyle = GetActiveFoilStyle();

	settings.foilStyle = activeStyle >= 0 ? activeStyle : 0;

	if (!mUseFoil || activeStyle < 0)
	{
		settings.foilStrength = 0.0f;
	}

	mSettingsBuffer.Update(settings);;
}
void FoilEffect::End()
{
}
void FoilEffect::Render(const RenderObject& renderObject)
{
	const Math::Matrix4 matWorld = renderObject.transform.GetMatrix();
	const Math::Matrix4 matView = mCamera->GetViewMatrix();
	const Math::Matrix4 matProj = mCamera->GetProjectionMatrix();
	const Math::Matrix4 matFinal = matWorld * matView * matProj;

	TransformData data;
	data.wvp = Math::Transpose(matFinal);
	data.world = Math::Transpose(matWorld);
	data.viewPosition = mCamera->GetPosition();

	mTransformBuffer.Update(data);
	mLightBuffer.Update(*mDirectionalLight);
	mMaterialBuffer.Update(renderObject.material);

	TextureManager* tm = TextureManager::Get();
	tm->BindPS(renderObject.diffuseMapId, 0);

	renderObject.meshBuffer.Render();
}
void FoilEffect::DebugUI()
{
	if (ImGui::CollapsingHeader("FoilEffect", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("UseFoil", &mUseFoil);
		const char* const foilStyles[] = { "Traditional","Chocobo Tracks","Fracture","Surge" };
		ImGui::Checkbox("Use Artwork Foil", &mUseArtworkFoil);

		if (mUseArtworkFoil)
		{
			const int activeStyle = GetActiveFoilStyle();
			ImGui::Text("Artwork Foil: %s", activeStyle < 0 ? "None" : foilStyles[activeStyle]);
		}
		else
		{
			ImGui::Combo("FoilStyle", &mSettingsData.foilStyle, foilStyles, IM_ARRAYSIZE(foilStyles));
		}

		ImGui::DragFloat("FoilStrength", &mSettingsData.foilStrength, 0.01f, 0.0f, 3.0f);
		ImGui::DragFloat("RainbowScale", &mSettingsData.rainbowScale, 0.01f, 0.1f, 5.0f);
		ImGui::DragFloat("RainbowShift", &mSettingsData.rainbowShift, 0.01f, -2.0f, 2.0f);
		ImGui::DragFloat("RainbowSaturation", &mSettingsData.rainbowSaturation, 0.01f, 0.0f, 1.0f);

		ImGui::DragFloat("HighlightPower", &mSettingsData.highlightPower, 0.1f, 1.0f, 128.0f);
		ImGui::DragFloat("WhiteHighlightStrength", &mSettingsData.whiteHighlightStrength, 0.01f, 0.0f, 2.0f);
		ImGui::DragFloat("DetailStrength", &mSettingsData.detailStrength, 0.001f, 0.0f, 0.2f);
		ImGui::DragFloat("DetailScale", &mSettingsData.detailScale, 1.0f, 1.0f, 150.0f);

		if (GetActiveFoilStyle() > 0)
		{
			ImGui::DragFloat("PatternScale", &mSettingsData.patternScale, 0.1f, 1.0f, 48.0f);
			ImGui::DragFloat("PatternStrength", &mSettingsData.patternStrength, 0.01f, 0.0f, 1.0f);
		}

		bool useFoilMask = mSettingsData.useFoilMask > 0;
		if (ImGui::Checkbox("UseFoilMask", &useFoilMask))
		{
			mSettingsData.useFoilMask = useFoilMask ? 1 : 0;
		}

		if (useFoilMask)
		{
			ImGui::DragFloat("ArtworkFoil", &mSettingsData.artworkFoil, 0.01f, 0.0f, 1.0f);
			ImGui::DragFloat("TextFoil", &mSettingsData.textFoil, 0.01f, 0.0f, 1.0f);
			ImGui::DragFloat("FrameFoil", &mSettingsData.frameFoil, 0.01f, 0.0f, 1.0f);
		}
	}
}
void FoilEffect::SetCamera(const Camera& camera)
{
	mCamera = &camera;
}
void FoilEffect::SetDirectionalLight(const DirectionalLight& directionalLight)
{
	mDirectionalLight = &directionalLight;
}
void FoilEffect::SetArtworkFoil(int foilNumber)
{
	mArtworkFoil = foilNumber;
}
int FoilEffect::GetActiveFoilStyle() const
{
	if (mUseArtworkFoil)
	{
		return mArtworkFoil - 1;
	}

	return mSettingsData.foilStyle;
}