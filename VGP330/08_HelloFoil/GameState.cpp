#include "GameState.h"

using namespace GomiEngine;
using namespace GomiEngine::Graphics;
using namespace GomiEngine::Input;

// helper
namespace
{
	void AddCardFace(Mesh& mesh,
		const Math::Vector3& bottomLeft,
		const Math::Vector3& topLeft,
		const Math::Vector3& topRight,
		const Math::Vector3& bottomRight,
		const Math::Vector3& normal,
		const Math::Vector3& tangent)
	{
		const uint32_t index = static_cast<uint32_t>(mesh.vertices.size());

		mesh.vertices.push_back({ bottomLeft, normal, tangent, { 0.0f, 1.0f } });
		mesh.vertices.push_back({ topLeft, normal, tangent, { 0.0f, 0.0f } });
		mesh.vertices.push_back({ topRight, normal, tangent, { 1.0f, 0.0f } });
		mesh.vertices.push_back({ bottomRight, normal, tangent, { 1.0f, 1.0f } });

		mesh.indices.push_back(index);
		mesh.indices.push_back(index + 1);
		mesh.indices.push_back(index + 2);

		mesh.indices.push_back(index);
		mesh.indices.push_back(index + 2);
		mesh.indices.push_back(index + 3);
	}
}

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

	// get dimensions from the existing card mesh
	const float w = mesh.vertices.back().position.x;
	const float h = mesh.vertices.back().position.y;
	const float depth = w * 0.01f;

	// create card back
	Mesh backMesh;
	AddCardFace(backMesh,
		{ w, -h, depth },
		{ w, h, depth },
		{ -w, h, depth },
		{ -w, -h, depth },
		{ 0.0f, 0.0f, 1.0f },
		{ -1.0f, 0.0f, 0.0f });

	mCardBack.meshBuffer.Initialize(backMesh);
	mCardBack.diffuseMapId = TextureManager::Get()->LoadTexture("Images/white.jpg");
	mCardBack.material.ambient = { 0.12f, 0.08f, 0.04f, 1.0f };
	mCardBack.material.diffuse = mCardBack.material.ambient;
	mCardBack.material.specular = { 0.0f, 0.0f, 0.0f, 1.0f };

	// create card edges
	Mesh edgeMesh;

	// left
	AddCardFace(edgeMesh,
		{ -w, -h, depth },
		{ -w, h, depth },
		{ -w, h, 0.0f },
		{ -w, -h, 0.0f },
		{ -1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -1.0f });

	// right
	AddCardFace(edgeMesh,
		{ w, -h, 0.0f },
		{ w, h, 0.0f },
		{ w, h, depth },
		{ w, -h, depth },
		{ 1.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f });

	// top
	AddCardFace(edgeMesh,
		{ -w, h, 0.0f },
		{ -w, h, depth },
		{ w, h, depth },
		{ w, h, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f });

	// bottom
	AddCardFace(edgeMesh,
		{ -w, -h, depth },
		{ -w, -h, 0.0f },
		{ w, -h, 0.0f },
		{ w, -h, depth },
		{ 0.0f, -1.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f });

	mCardEdges.meshBuffer.Initialize(edgeMesh);
	mCardEdges.diffuseMapId = TextureManager::Get()->LoadTexture("Images/white.jpg");
	mCardEdges.material.ambient = { 0.35f, 0.30f, 0.23f, 1.0f };
	mCardEdges.material.diffuse = mCardEdges.material.ambient;
	mCardEdges.material.specular = { 0.0f, 0.0f, 0.0f, 1.0f };
	mCard.diffuseMapId = TextureManager::Get()->LoadTexture("cards/nicol_bolas.png");

	// set up the effect
	std::filesystem::path shaderPath = L"../../Assets/Shaders/Foil.fx"; // self reminder: replaced standard.fx
	mFoilEffect.Initialize(shaderPath);
	mFoilEffect.SetCamera(mCamera);
	mFoilEffect.SetDirectionalLight(mDirectionalLight);

	// set up the back and edge effect
	shaderPath = L"../../Assets/Shaders/Standard.fx";
	mStandardEffect.Initialize(shaderPath);
	mStandardEffect.SetCamera(mCamera);
	mStandardEffect.SetDirectionalLight(mDirectionalLight);
}
void GameState::Terminate()
{
	mCardEdges.Terminate();
	mCardBack.Terminate();
	mCard.Terminate();

	mStandardEffect.Terminate();
	mFoilEffect.Terminate();
}
void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	mCard.transform.rotation = Math::Quaternion::CreateFromYawPitchRoll(
		mCardRotation.y * Math::Constants::DegToRad,
		mCardRotation.x * Math::Constants::DegToRad,
		mCardRotation.z * Math::Constants::DegToRad);

	mCardBack.transform = mCard.transform;
	mCardEdges.transform = mCard.transform;
}
void GameState::Render()
{
	mStandardEffect.Begin();
		mStandardEffect.Render(mCardBack);
		mStandardEffect.Render(mCardEdges);
	mStandardEffect.End();

	mFoilEffect.Begin();
		mFoilEffect.Render(mCard);
	mFoilEffect.End();
}
void GameState::DebugUI()
{
	ImGui::Begin("Hello Foil", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (ImGui::CollapsingHeader("Card", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::DragFloat3("Position", &mCard.transform.position.x, 0.1f);
		ImGui::SliderFloat3("Rotation", &mCardRotation.x, -180.0f, 180.0f);

		if (ImGui::Button("Reset Card"))
		{
			mCard.transform.position = Math::Vector3::Zero;
			mCardRotation = Math::Vector3::Zero;
		}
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
