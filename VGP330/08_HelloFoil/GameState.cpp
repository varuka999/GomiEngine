#include "GameState.h"
#include <cmath> // needed for rotation stuff for now
#include <algorithm> // for the texture file searching

using namespace GomiEngine;
using namespace GomiEngine::Graphics;
using namespace GomiEngine::Input;

// helpers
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

	void CreateRoundedCard(Mesh& frontMesh, Mesh& backMesh, Mesh& edgeMesh,
		float w, float h, float depth, float radius)
	{
		const int cornerSegments = 8;
		const float halfPi = Math::Constants::Pi * 0.5f;
		const float uvInset = 0.002f;

		const Math::Vector3 centers[] = {
			{ w - radius, h - radius, 0.0f },
			{ w - radius, -h + radius, 0.0f },
			{ -w + radius, -h + radius, 0.0f },
			{ -w + radius, h - radius, 0.0f }
		};

		std::vector<Math::Vector3> outline;

		frontMesh.vertices.push_back({
			{ 0.0f, 0.0f, 0.0f },
			{ 0.0f, 0.0f, -1.0f },
			{ 1.0f, 0.0f, 0.0f },
			{ 0.5f, 0.5f }
			});

		backMesh.vertices.push_back({
			{ 0.0f, 0.0f, depth },
			{ 0.0f, 0.0f, 1.0f },
			{ -1.0f, 0.0f, 0.0f },
			{ 0.5f, 0.5f }
			});

		// create the rounded outline
		for (int corner = 0; corner < 4; ++corner)
		{
			for (int i = 0; i <= cornerSegments; ++i)
			{
				const float angle = halfPi - corner * halfPi - i * (halfPi / cornerSegments);

				Math::Vector3 position = {
					centers[corner].x + std::cos(angle) * radius,
					centers[corner].y + std::sin(angle) * radius,
					0.0f
				};

				outline.push_back(position);

				float u = 0.5f + position.x / (w * 2.0f);
				float v = 0.5f - position.y / (h * 2.0f);

				u = uvInset + u * (1.0f - uvInset * 2.0f);
				v = uvInset + v * (1.0f - uvInset * 2.0f);

				frontMesh.vertices.push_back({
					position,
					{ 0.0f, 0.0f, -1.0f },
					{ 1.0f, 0.0f, 0.0f },
					{ u, v }
					});

				position.z = depth;

				backMesh.vertices.push_back({
					position,
					{ 0.0f, 0.0f, 1.0f },
					{ -1.0f, 0.0f, 0.0f },
					{ 1.0f - u, v }
					});
			}
		}

		// connect the front, back and edges
		const uint32_t count = static_cast<uint32_t>(outline.size());

		for (uint32_t i = 0; i < count; ++i)
		{
			const uint32_t next = (i + 1) % count;

			frontMesh.indices.push_back(0);
			frontMesh.indices.push_back(i + 1);
			frontMesh.indices.push_back(next + 1);

			backMesh.indices.push_back(0);
			backMesh.indices.push_back(next + 1);
			backMesh.indices.push_back(i + 1);

			const Math::Vector3& front0 = outline[i];
			const Math::Vector3& front1 = outline[next];

			const Math::Vector3 back0 = { front0.x, front0.y, depth };
			const Math::Vector3 back1 = { front1.x, front1.y, depth };

			const Math::Vector3 direction = front1 - front0;
			const Math::Vector3 normal = Math::Normalize({ -direction.y, direction.x, 0.0f });
			const Math::Vector3 tangent = Math::Normalize(direction);

			AddCardFace(edgeMesh, front0, back0, back1, front1, normal, tangent);
		}
	}

	bool HasFoilPrefix(const std::string& fileName)
	{
		return fileName.size() >= 2
			&& fileName[0] >= '0'
			&& fileName[0] <= '4'
			&& fileName[1] == '_';
	}

	std::string GetArtworkName(const std::string& fileName)
	{
		const size_t nameStart = HasFoilPrefix(fileName) ? 2 : 0;
		return std::filesystem::path(fileName.substr(nameStart)).stem().string();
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

	// card
	const float cardWidth = 28.0f;
	const float cardHeight = 39.0f;
	const float halfWidth = cardWidth * 0.5f;
	const float halfHeight = cardHeight * 0.5f;
	const float depth = halfWidth * 0.01f;
	const float cornerRadius = halfWidth * 0.12f;
	Mesh frontMesh;
	Mesh backMesh;
	Mesh edgeMesh;

	CreateRoundedCard(frontMesh, backMesh, edgeMesh, halfWidth, halfHeight, depth, cornerRadius);

	mCard.meshBuffer.Initialize(frontMesh);
	LoadCardTextures();

	mCardBack.meshBuffer.Initialize(backMesh);
	mCardBack.diffuseMapId = TextureManager::Get()->LoadTexture("cards/magic_card_back.png");
	mCardBack.material.specular = { 0.0f, 0.0f, 0.0f, 1.0f };

	mCardEdges.meshBuffer.Initialize(edgeMesh);
	mCardEdges.material.ambient = { 0.35f, 0.30f, 0.23f, 1.0f };
	mCardEdges.material.diffuse = mCardEdges.material.ambient;
	mCardEdges.material.specular = { 0.0f, 0.0f, 0.0f, 1.0f };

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

	if (mAutoTilt)
	{
		mTiltTime += deltaTime * mTiltSpeed;
	}

	Math::Vector3 rotation = mCardRotation;
    rotation.x += std::sin(mTiltTime * 0.7f) * 8.0f;
	rotation.y += std::sin(mTiltTime) * 15.0f;

	mCard.transform.rotation = Math::Quaternion::CreateFromYawPitchRoll(
		rotation.y * Math::Constants::DegToRad,
		rotation.x * Math::Constants::DegToRad,
		rotation.z * Math::Constants::DegToRad);

	mCardBack.transform = mCard.transform;
	mCardEdges.transform = mCard.transform;
}
void GameState::Render()
{
	mStandardEffect.Begin();
	mStandardEffect.Render(mCardBack);
	mStandardEffect.Render(mCardEdges);
	mStandardEffect.End();

	if (!mCardTextures.empty())
	{
		mFoilEffect.Begin();
		mFoilEffect.Render(mCard);
		mFoilEffect.End();
	}
}
void GameState::DebugUI()
{
	ImGui::Begin("Hello Foil", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (ImGui::CollapsingHeader("Card", ImGuiTreeNodeFlags_DefaultOpen))
	{
		if (!mCardTextures.empty())
		{
			const std::string selectedArtwork = GetArtworkName(mCardTextures[mSelectedCard]);

			if (ImGui::BeginCombo("Artwork", selectedArtwork.c_str()))
			{
				for (int i = 0; i < static_cast<int>(mCardTextures.size()); ++i)
				{
					const std::string artworkName = GetArtworkName(mCardTextures[i]);
					const bool selected = mSelectedCard == i;

					ImGui::PushID(i);

					if (ImGui::Selectable(artworkName.c_str(), selected))
					{
						SetCardTexture(i);
					}

					if (selected)
					{
						ImGui::SetItemDefaultFocus();
					}

					ImGui::PopID();
				}

				ImGui::EndCombo();
			}

			const int count = static_cast<int>(mCardTextures.size());

			if (ImGui::Button("Previous"))
			{
				SetCardTexture((mSelectedCard + count - 1) % count);
			}

			ImGui::SameLine();

			if (ImGui::Button("Next"))
			{
				SetCardTexture((mSelectedCard + 1) % count);
			}
		}
		//else
		//{
		//	ImGui::TextUnformatted("No card artwork found");
		//}

		ImGui::DragFloat3("Position", &mCard.transform.position.x, 0.1f);
		ImGui::SliderFloat3("Rotation", &mCardRotation.x, -180.0f, 180.0f);
		ImGui::Checkbox("AutoTilt", &mAutoTilt);
		ImGui::DragFloat("TiltSpeed", &mTiltSpeed, 0.01f, 0.1f, 3.0f);

		if (ImGui::Button("Reset Card"))
		{
			mCard.transform.position = Math::Vector3::Zero;
			mCardRotation = Math::Vector3::Zero;
			mAutoTilt = false;
			mTiltTime = 0.0f;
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
void GameState::LoadCardTextures()
{
	mCardTextures.clear();

	for (const auto& entry : std::filesystem::directory_iterator("../../Assets/Textures/cards"))
	{
		if (!entry.is_regular_file() || entry.path().extension() != ".png")
		{
			continue;
		}

		const std::string fileName = entry.path().filename().string();
		if (fileName != "magic_card_back.png")
		{
			mCardTextures.push_back(fileName);
		}
	}

	std::sort(mCardTextures.begin(), mCardTextures.end(),
		[](const std::string& first, const std::string& second)
		{
			return GetArtworkName(first) < GetArtworkName(second);
		});

	if (!mCardTextures.empty())
	{
		SetCardTexture(0);
	}
}
void GameState::SetCardTexture(int index)
{
	TextureManager* tm = TextureManager::Get();
	const std::string& fileName = mCardTextures[index];

	std::filesystem::path texturePath = std::filesystem::path("cards") / fileName;

	TextureId textureId = tm->LoadTexture(texturePath);
	tm->ReleaseTexture(mCard.diffuseMapId);

	mCard.diffuseMapId = textureId;
	mSelectedCard = index;

	const int foilNumber = HasFoilPrefix(fileName) ? fileName[0] - '0' : 1;
	mFoilEffect.SetArtworkFoil(foilNumber);
}
