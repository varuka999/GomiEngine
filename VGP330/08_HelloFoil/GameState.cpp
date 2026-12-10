#include "GameState.h"

using namespace GomiEngine;
using namespace GomiEngine::Graphics;
using namespace GomiEngine::Input;

void GameState::Initialize()
{
	// set up camera
	mCamera.SetPosition({ 0.0f, 0.0f, -50.0f });
	mCamera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	// set up lighting
	mDirectionalLight.direction = Math::Normalize({ 1.0f, -1.0f, 1.0f });
	mDirectionalLight.ambient = { 0.4f, 0.4f, 0.4f, 1.0f };
	mDirectionalLight.diffuse = { 0.7f, 0.7f, 0.7f, 1.0f };
	mDirectionalLight.specular = { 0.9f, 0.9f, 0.9f, 1.0f };

	// set up card
	Mesh mesh = MeshBuilder::CreatePlane(39, 28, 1.0f, false);
	mCard.meshBuffer.Initialize(mesh);
	//mCard.transform.scale = { 2.6f * (672.0f / 936.0f), 2.6f, 1.0f };
	mCard.diffuseMapId = TextureManager::Get()->LoadTexture("cards/nicol_bolas.png");

	// set up the effect
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Foil.fx"; // self reminder: replaced standard.fx
	mFoilEffect.Initialize(shaderPath);
	mFoilEffect.SetCamera(mCamera);
	mFoilEffect.SetDirectionalLight(mDirectionalLight);
}
void GameState::Terminate()
{
	mCard.Terminate();
	mFoilEffect.Terminate();
}
void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	mCard.transform.rotation = Math::Quaternion::CreateFromYawPitchRoll(
		mCardRotation.y * Math::Constants::DegToRad,
		mCardRotation.x * Math::Constants::DegToRad,
		mCardRotation.z * Math::Constants::DegToRad);
}
void GameState::Render()
{
	mFoilEffect.Begin();
		mFoilEffect.Render(mCard);
	mFoilEffect.End();
}
void GameState::DebugUI()
{
	ImGui::Begin("Hello Foil", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (ImGui::CollapsingHeader("Card", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::DragFloat3("Rotation", &mCardRotation.x, 0.5f, -70.0f, 70.0f);
	}
	if (ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (ImGui::DragFloat3("Direction", &mDirectionalLight.direction.x, 0.01f))
		{
			mDirectionalLight.direction = Math::Normalize(mDirectionalLight.direction);
		}
		ImGui::ColorEdit4("Ambient##Light", &mDirectionalLight.ambient.r);
		ImGui::ColorEdit4("Diffuse##Light", &mDirectionalLight.diffuse.r);
		ImGui::ColorEdit4("Specular##Light", &mDirectionalLight.specular.r);
	}
	mFoilEffect.DebugUI();
	ImGui::End();
}
void GameState::UpdateCamera(float deltaTime)
{
	InputSystem* input = InputSystem::Get();
	const float moveSpeed = input->IsKeyDown(KeyCode::LSHIFT) ? 30.0f : 15.0f;
	const float turnSpeed = 1.5f;

	if (input->IsKeyDown(KeyCode::W))
	{
		mCamera.Walk(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::S))
	{
		mCamera.Walk(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::D))
	{
		mCamera.Strafe(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::A))
	{
		mCamera.Strafe(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::E))
	{
		mCamera.Rise(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::Q))
	{
		mCamera.Rise(-moveSpeed * deltaTime);
	}
	if (input->IsMouseDown(MouseButton::RBUTTON))
	{
		mCamera.Yaw(input->GetMouseMoveX() * turnSpeed * deltaTime);
		mCamera.Pitch(input->GetMouseMoveY() * turnSpeed * deltaTime);
	}
}
