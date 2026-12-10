#define NOMINMAX
#include "TitleScene.h"
#include "SpriteUtility.h"
#include "SceneManager.h"
#include "LightManager.h"
#include "CameraManager.h"
#include "DistanceFogManager.h"
#include "RadialBlur.h"
#include "Random.h"

#include "freetype/FreeTypeManager.h"
#include "FontManager.h"
#include "TextManager.h"

#include <algorithm>
#include <cmath>

void TitleScene::Initialize()
{
	inputMapping_->SetContext(InputContext::Title);
	TitleEntranceConfig entranceConfig{};

	camera_ = std::make_unique<Dict::Camera>();
	camera_->Initialize();

	// Textureを読んで転送する
	textureManager_->LoadTexture("uvChecker.png");
	textureManager_->LoadTexture("monsterBall.png");
	textureManager_->LoadTexture("title.png");

	int textureIndex = 0;
	const char* textureOptions[] = { "Checker", "monsterBall" };

	// シーン初期化始め
	/*camera_->SetRotate({ pi / 3.0f, pi, 0.0f });
	camera_->SetTranslate({ 0.0f, 9.0f, 5.0f });*/
	camera_->SetRotate(entranceConfig.cameraSideRotation);
	camera_->SetTranslate(entranceConfig.cameraStartPosition);


	/*object3dManager_->SetDefaultCamera(camera_.get());
	particleManager_->SetDefaultCamera(camera_.get());*/

	//debugCamera_ = std::make_unique<DebugCamera>();
	//debugCamera_->Initialize();
	//debugCamera_->SetRotate(camera_->GetRotate());
	//debugCamera_->SetTranslate(camera_->GetTranslate());

	cameraManager_->Initialize();
	// Object3dのWVP生成に使われるのはCameraManagerのmainCamera_。
	// 洞窟の最奥セグメントまで正しい深度値を確保する。
	cameraManager_->GetMainCamera()->SetFarClip(300.0f);
	cameraManager_->AddCamera("Default", camera_.get());
	/*cameraManager_->AddCamera("Debug", debugCamera_.get());*/
	cameraManager_->SetActiveCamera("Default");

	defaultCameraController_ = std::make_unique<DefaultCameraController>();
	defaultCameraController_->Initialize();
	defaultCameraController_->GetWorldTransform()->SetTranslate(
		entranceConfig.cameraStartPosition);
	defaultCameraController_->GetWorldTransform()->SetRotate(
		entranceConfig.cameraSideRotation);

	cameraManager_->AddCameraController("Default", defaultCameraController_.get());
	cameraManager_->SetActiveCameraController("Default");

	lightManager_->Initialize();
	lightManager_->SetDirectionalLightColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	lightManager_->SetDirectionalLightDirection({ 0.0f, -1.0f, 0.0f });
	lightManager_->SetDirectionalLightIntensity(1.0f);

	auto* distanceFog = Dict::DistanceFogManager::GetInstance();
	distanceFog->SetStartDistance(20.0f);
	distanceFog->SetEndDistance(260.0f);
	distanceFog->SetColor({ 0.005f, 0.008f, 0.015f, 1.0f });
	distanceFog->SetEnabled(true);

	skyBox_ = std::make_unique<SkyBox>();
	skyBox_->Initialize();
	skyBox_->SetCamera(camera_.get());

	terrain_ = std::make_unique<Terrain>();
	terrain_->Initialize(Terrain::Mode::TitleCave);
	terrain_->SetCaveSpeed(kTitleCaveSpeed_);

	sprites_.push_back(Dict::SpriteUtility::Create(
		"title.png", Dict::Vector2{ 640.0f, 200.0f }));
	sprites_[0]->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });



	modelManager_->LoadModel("", "plane.obj");
	modelManager_->LoadModel("", "axis.obj");
	modelManager_->LoadModel("", "sphere.obj");

	// Skyboxをフォグ対象外にしたまま、視線の先をフォグ色の面で塞ぐ。
	// 姿勢と大きさは毎フレーム、カメラと視錐台に合わせて更新する。
	caveFogEndPlane_ = std::make_unique<Dict::Object3d>();
	caveFogEndPlane_->Initialize();
	caveFogEndPlane_->SetModel("plane.obj");
	caveFogEndPlane_->SetEnableLighting(false);
	caveFogEndPlane_->SetScale(
		{ caveFogEndPlaneScale_, caveFogEndPlaneScale_, 1.0f });
	caveFogEndPlane_->SetColor(distanceFog->GetColor());

	for (size_t i = 0; i < 1; i++)
	{
		std::unique_ptr<Dict::Object3d> newObject3d = std::make_unique<Dict::Object3d>();
		newObject3d->Initialize();
		newObject3d->SetModel("plane.obj");
		object3ds_.push_back(std::move(newObject3d));
	}

	object3ds_[0]
		->SetModel("sphere.obj");


	particleManager_->SetModel("plane.obj");
	//particleManager_->CreateParticleGroup("circle", "circle.png");


	/*AABB  aabb;
	aabb.max = { 1.0f, 1.0f, 1.0f };
	aabb.min = { -1.0f, -1.0f, -1.0f };
	particleManager_->CreateAccelerationField({ 5.0f, 0.0f, 0.0f }, aabb);*/


	/*for (size_t i = 0; i < 1; i++)
	{
		std::unique_ptr<ParticleEmitter> emitter = std::make_unique<ParticleEmitter>();
		EulerTransform transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
		emitter->Initialize("circle", transform, 3, 0.2f);
		emitters_.push_back(std::move(emitter));
	}*/

	openingFadeSprite_ = std::make_unique<Dict::Sprite>();
	openingFadeSprite_->Initialize("white1x1.png");
	openingFadeSprite_->SetSize({
		static_cast<float>(Dict::WindowsAPI::kClientWidth),
		static_cast<float>(Dict::WindowsAPI::kClientHeight) });
	openingFadeSprite_->SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });

	Dict::PrimitiveManager::GetInstance()->Initialize();
	Dict::PrimitiveManager::GetInstance()->CreateBox("title_wind_line_box");
	particleManager_->CreateParticleGroup(kWindLineGroup_, "white1x1.png");
	particleManager_->SetModel(kWindLineGroup_, "title_wind_line_box");
	particleManager_->SetIsMoveAccelerationField(kWindLineGroup_, false);
	particleManager_->SetIsBillboard(kWindLineGroup_, false);
	particleManager_->SetBlendMode(
		kWindLineGroup_, Dict::PSOManager::BlendMode::Normal);
	windLineEmitAccumulator_ = 0.0f;

	Dict::PrimitiveManager::RingConfig ringConfig;
	ringConfig.segments = 48;
	ringConfig.doubleSided = true;
	ringConfig.innerRadius = 1.5f;
	ringConfig.outerRadius = 2.0f;
	ringConfig.innerColor = { 0.0f, 0.4f, 2.0f, 0.8f };
	ringConfig.outerColor = { 0.0f, 2.0f, 5.0f, 1.0f };
	ringConfig.uvScaleU = 2.0f;
	ringConfig.uvScaleV = 0.1f;
	ringConfig.startAngle = 0.0f;
	ringConfig.endAngle = 2.0f * Dict::pi;
	Dict::PrimitiveManager::GetInstance()->CreateRing("title_shockwave", ringConfig);

	particleManager_->CreateParticleGroup("title_shockwave", "gradationLine.png");
	particleManager_->SetModel("title_shockwave", "title_shockwave");
	particleManager_->SetIsMoveAccelerationField("title_shockwave", false);
	particleManager_->SetIsBillboard("title_shockwave", true);
	particleManager_->SetScaleOverLife(
		"title_shockwave", { 0.75f, 0.75f, 0.75f }, { 8.0f, 8.0f, 8.0f });
	particleManager_->SetParticleLifeTime("title_shockwave", 0.5f);

	ringEmitter_ = std::make_unique<Dict::ParticleEmitter>();
	ringEmitter_->Initialize("title_shockwave",
		{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} }, 1, 0.2f);

	Dict::PrimitiveManager::CylinderConfig cylinderConfig;
	cylinderConfig.segments = 32;
	cylinderConfig.stacks = 32;
	cylinderConfig.height = 3.0f;
	cylinderConfig.topRadiusX = 1.0f;
	cylinderConfig.topRadiusZ = 1.0f;
	cylinderConfig.bottomRadiusX = 1.0f;
	cylinderConfig.bottomRadiusZ = 1.0f;
	cylinderConfig.radiusPoints =
	{
		{ 0.0f, 1.0f, 1.0f, false },  // ここから折れ線
		{ 0.3f, 2.0f, 2.0f, true  },  // ここからなめらか
		{ 0.7f, 2.0f, 2.0f, false },  // ここから折れ線
		{ 1.0f, 1.0f, 1.0f },
	};
	cylinderConfig.topColor = { 0.0f, 0.0f, 1.0f, 1.0f };
	cylinderConfig.bottomColor = { 0.0f, 0.5f, 0.0f, 1.0f };
	cylinderConfig.uvScaleU = 2.0f;
	cylinderConfig.uvScaleV = 1.0f;
	cylinderConfig.startAngle = 0.0f;
	cylinderConfig.endAngle = 2.0f * Dict::pi;
	cylinderConfig.alphaFade.startFadeRange = 0.15f;
	cylinderConfig.alphaFade.endFadeRange = 0.15f;
	Dict::PrimitiveManager::GetInstance()->CreateCylinder("cylinder_primitive", cylinderConfig);

	particleManager_->CreateParticleGroup("cylinder", "uvChecker.png");
	particleManager_->SetModel("cylinder", "cylinder_primitive");
	particleManager_->SetIsMoveAccelerationField("cylinder", false);
	particleManager_->SetIsBillboard("cylinder", false);

	cylinderEmitter_ = std::make_unique<Dict::ParticleEmitter>();
	cylinderEmitter_->Initialize("cylinder",
		{ {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} }, 1, 0.2f);



	Dict::PSOManager::GetInstance()->RegisterEnvironmentPSO();

	player_ = std::make_unique<Player>();
	player_->Initialize(Player::Mode::TitleFalling);
	player_->SetEnvironmentTextureIndex(skyBox_->GetEnvironmentTextureIndex());
	entranceConfig.playerFinalPosition = player_->GetTranslate();
	entranceConfig.playerStartPosition = entranceConfig.playerFinalPosition;
	entranceConfig.playerStartPosition.y += 16.0f;
	entranceSequence_ = std::make_unique<TitleEntranceSequence>(
		TitleEntranceDependencies{
			*player_,
			*camera_,
			*defaultCameraController_,
			*sprites_[0],
			*openingFadeSprite_,
		},
		entranceConfig);
	entranceSequence_->Start();
	exitSequenceState_ = ExitSequenceState::WaitingForInput;
	exitSequenceTimer_ = 0.0f;
	exitStartPlayerPosition_ = player_->GetTranslate();

	// シーン初期化終わり

	Dict::SoundManager::GetInstance()->SoundLoadFile("", "Alarm01.wav");
	Dict::SoundManager::GetInstance()->SoundLoadFile("", "test.mp3");

	Dict::FreeTypeManager::GetInstance()->Initialize();
	Dict::TextManager::GetInstance()->Initialize();

	keyboardPromptText_ = std::make_unique<Dict::Text>();
	keyboardPromptText_->Initialize(
		"fonts/x8y12pxTheStrongGamer.ttf", 48,
		inputMapping_->GetBindingLabel(
			InputContext::Title, InputAction::Confirm, InputDevice::Keyboard));
	keyboardPromptText_->SetPosition({ 562.0f, 580.0f });
	keyboardPromptText_->SetColor({ 0.9f, 0.9f, 0.9f, 1.0f });

	controllerPromptText_ = std::make_unique<Dict::Text>();
	controllerPromptText_->Initialize(
		"fonts/x8y12pxTheStrongGamer.ttf", 48,
		inputMapping_->GetBindingLabel(
			InputContext::Title, InputAction::Confirm, InputDevice::Gamepad));
	controllerPromptText_->SetPosition({ 625.0f, 580.0f });
	controllerPromptText_->SetColor({ 0.9f, 0.9f, 0.9f, 1.0f });


	debugManager_->Initialize();
}

void TitleScene::Finalize()
{
	StopExitBlur();
	entranceSequence_.reset();

	if (controllerPromptText_)
	{
		controllerPromptText_->Finalize();
		controllerPromptText_.reset();
	}
	if (keyboardPromptText_)
	{
		keyboardPromptText_->Finalize();
		keyboardPromptText_.reset();
	}

	// 次のシーンへタイトル専用フォグを持ち越さない。
	Dict::DistanceFogManager::GetInstance()->SetEnabled(false);

	if (player_)
	{
		player_->Finalize();
		player_.reset();
	}
	if (terrain_)
	{
		terrain_->Finalize();
		terrain_.reset();
	}
	if (skyBox_)
	{
		skyBox_->Finalize();
		skyBox_.reset();
	}
	caveFogEndPlane_.reset();

	for (auto it = emitters_.begin(); it != emitters_.end(); ++it)
	{
		std::unique_ptr<Dict::ParticleEmitter> emitter = std::move(*it);
		emitter.reset();

	}
	emitters_.clear();
	particleManager_->Reset();

	for (auto it = object3ds_.begin(); it != object3ds_.end(); ++it)
	{
		std::unique_ptr<Dict::Object3d> object3d = std::move(*it);
		object3d.reset();
	}
	object3ds_.clear();

	for (auto it = sprites_.begin(); it != sprites_.end(); ++it)
	{
		std::unique_ptr<Dict::Sprite> sprite = std::move(*it);
		sprite.reset();
	}
	sprites_.clear();

	camera_->Finalize();
	camera_.reset();

	lightManager_->Finalize();
	cameraManager_->Finalize();
	debugManager_->Finalize();

	Dict::FreeTypeManager::GetInstance()->Finalize();
	Dict::FontManager::GetInstance()->Finalize();
	Dict::TextManager::GetInstance()->Finalize();
	//PostEffectManager::GetInstance()->Clear();
}

void TitleScene::Update(const float& deltaTime)
{
	if (inputManager_->TriggerKey(DIK_F1) &&
		!SceneManager::GetInstance()->GetSceneTransition().IsRunning())
	{
		SceneManager::GetInstance()->SetSceneRequest("GAMEPLAY");
		return;
	}

	if (inputManager_->TriggerKey(DIK_F12))
	{
		// シーン切り替え
		SceneManager::GetInstance()->SetSceneRequest("TEST");
		return;
	}

	Dict::WorldTransform::AdvanceFrame();
	bool skippedEntranceThisFrame = false;
	if (!entranceSequence_->IsComplete() &&
		exitSequenceState_ == ExitSequenceState::WaitingForInput &&
		inputMapping_->IsTriggered(InputAction::Confirm))
	{
		skippedEntranceThisFrame = entranceSequence_->HandleConfirm();
	}
	else
	{
		entranceSequence_->Update(deltaTime);
	}

	// スキップに使ったSPACEを、同じフレームのゲーム開始入力には流用しない。
	if (!skippedEntranceThisFrame)
	{
		UpdateExitSequence(deltaTime);
	}

#ifdef USE_IMGUI

	// デモウィンドウ表示
	ImGui::ShowDemoWindow();

	ImGui::Begin("Setting");
	ImGui::SetWindowSize("Sprite Setting", { 500.0f, 100.0f });
	Dict::Vector2 spritePos = sprites_[0]->GetPosition();
	if (ImGui::DragFloat2("pos", &spritePos.x, 1.0f, 0.0f, 0.0f, "%05.1f"))
	{
		sprites_[0]->SetPosition(spritePos);
	}
	ImGui::Checkbox("DrawSprite", &isDrawSprite_);
	ImGui::Checkbox("DrawObject3d", &isDrawObject3d_);
	ImGui::Checkbox("DebugCamera", &isDebugCamera_);
	ImGui::End();

	ImGui::Begin("DistanceFogSetting");
	auto* distanceFog = Dict::DistanceFogManager::GetInstance();
	bool fogEnabled = distanceFog->IsEnabled();
	float fogStart = distanceFog->GetStartDistance();
	float fogEnd = distanceFog->GetEndDistance();
	Dict::Vector4 fogColor = distanceFog->GetColor();

	if (ImGui::Checkbox("EnableDistanceFog", &fogEnabled))
	{
		distanceFog->SetEnabled(fogEnabled);
	}
	if (ImGui::DragFloat("FogStartDistance", &fogStart, 0.5f, 0.0f))
	{
		distanceFog->SetStartDistance(fogStart);
	}
	if (ImGui::DragFloat("FogEndDistance", &fogEnd, 0.5f, 0.0f))
	{
		distanceFog->SetEndDistance(fogEnd);
	}
	if (ImGui::ColorEdit4("FogColor", &fogColor.x))
	{
		distanceFog->SetColor(fogColor);
	}
	ImGui::DragFloat(
		"FogEndPlaneScale", &caveFogEndPlaneScale_, 0.5f, 1.0f, 200.0f);
	ImGui::DragFloat(
		"FogEndPlaneOffset", &caveFogEndPlaneOffset_, 0.1f, -100.0f, 100.0f);
	ImGui::End();

	ImGui::Begin("Title Exit Sequence");
	ImGui::Text(
		"Entrance Complete: %s",
		entranceSequence_->IsComplete() ? "true" : "false");
	TitleEntranceConfig& entranceConfig = entranceSequence_->GetConfig();
	ImGui::DragFloat(
		"Opening Fade Duration",
		&entranceConfig.openingFadeDuration, 0.05f, 0.0f, 5.0f);
	ImGui::DragFloat(
		"Player Fall Duration",
		&entranceConfig.fallDuration, 0.05f, 0.01f, 10.0f);
	ImGui::DragFloat(
		"Camera Wait Duration",
		&entranceConfig.cameraDelay, 0.05f, 0.0f, 10.0f);
	ImGui::DragFloat(
		"Camera Move Duration",
		&entranceConfig.cameraMoveDuration, 0.05f, 0.01f, 10.0f);
	ImGui::DragFloat(
		"Title Fade Duration",
		&entranceConfig.titleFadeDuration, 0.05f, 0.01f, 10.0f);
	ImGui::Separator();
	ImGui::DragFloat("Title Fade Out Duration", &titleFadeOutDuration_, 0.01f, 0.01f, 2.0f);
	ImGui::DragFloat("Player Move Duration", &exitMoveDuration_, 0.05f, 0.01f, 10.0f);
	ImGui::DragFloat("Player Move Distance", &exitMoveDistance_, 1.0f, 1.0f, 1000.0f);
	ImGui::DragFloat("Dissolve Delay", &dissolveDelay_, 0.05f, 0.0f, 10.0f);
	ImGui::End();

	ImGui::Begin("LightSetting");

	int32_t enableLighting = object3ds_[0]->GetEnableLighting();
	Dict::Vector4 directionLightColor = Dict::LightManager::GetInstance()->GetDirectionalLightColor();
	Dict::Vector3 directionLightDirection = Dict::LightManager::GetInstance()->GetDirectionalLightDirection();
	float directionLightIntensity = Dict::LightManager::GetInstance()->GetDirectionalLightIntensity();
	if (ImGui::Checkbox("EnableLighting", (bool*)&enableLighting))
	{
		object3ds_[0]->SetEnableLighting(enableLighting);
	}
	if (ImGui::ColorEdit4("LightColor", &directionLightColor.x))
	{
		Dict::LightManager::GetInstance()->SetDirectionalLightColor(directionLightColor);
	}
	if (ImGui::DragFloat3("LightDirection", &directionLightDirection.x, 0.01f))
	{
		Dict::LightManager::GetInstance()->SetDirectionalLightDirection(Dict::Normalize(directionLightDirection));
	}
	if (ImGui::DragFloat("LightIntensity", &directionLightIntensity, 0.01f))
	{
		Dict::LightManager::GetInstance()->SetDirectionalLightIntensity(directionLightIntensity);
	}

	Dict::Vector3 cameraPos = Dict::CameraManager::GetInstance()->GetCameraWorldPosition();
	ImGui::InputFloat3("CameraData", &cameraPos.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

	ImGui::End();

#endif



	/*

	directionalLightData->direction = Vector3{ directionLightDirection.x, directionLightDirection.y, directionLightDirection.z };

	*/


	/*worldMatrixSphere = MakeAffineMatrix(transformSphere.scale, transformSphere.rotate, transformSphere.translate);
	wvpMatrixSphere = Multiply(worldMatrixSphere, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixDataSphere->World = worldMatrixSphere;
	transformationMatrixDataSphere->WVP = wvpMatrixSphere;*/

	mousePosition_.x = static_cast<float>(inputManager_->MousePoint().x);
	mousePosition_.y = static_cast<float>(inputManager_->MousePoint().y);

	if (isDebugCamera_)
	{
		/*cameraManager_->SetActiveCamera("Debug");*/
	} 
	else
	{
		cameraManager_->SetActiveCamera("Default");
	}

	cameraManager_->Update(deltaTime);
	skyBox_->Update();
	terrain_->Update(deltaTime);
	UpdateCaveFogEndPlane();



	for (auto it = sprites_.begin(); it != sprites_.end(); ++it)
	{
		Dict::Sprite* sprite = it->get();
		sprite->Update();
	}

	for (auto it = object3ds_.begin(); it != object3ds_.end(); ++it)
	{
		Dict::Object3d* object3d = it->get();
		object3d->Update();
	}

	/*for (auto it = emitters_.begin(); it != emitters_.end(); ++it)
	{
		ParticleEmitter* emitter = it->get();
		emitter->Update(deltaTime);
	}*/

	if (inputManager_->TriggerKey(DIK_1))
	{
		ringEmitter_->Emit();
	}

	if (inputManager_->TriggerKey(DIK_2))
	{
		cylinderEmitter_->Emit();
	}

	player_->Update(deltaTime);
	UpdateWindLines(deltaTime);

	openingFadeSprite_->Update();

	particleManager_->Update(deltaTime);

	//// ImGuiの内部コマンドを生成する
	//ImGui::Render();

	keyboardPromptText_->Update();
	controllerPromptText_->Update();
}

void TitleScene::UpdateCaveFogEndPlane()
{
	if (!caveFogEndPlane_)
	{
		return;
	}

	auto* distanceFog = Dict::DistanceFogManager::GetInstance();
	Dict::Camera* camera = cameraManager_->GetMainCamera();
	const Dict::Vector3 cameraPosition = camera->GetTranslate();
	const float fogEndDistance = distanceFog->GetEndDistance();
	const float planeDistance =
		std::max(fogEndDistance - caveFogEndPlaneOffset_, 0.001f);
	constexpr float kCoverageMargin = 1.05f;
	const float halfHeight =
		std::tan(camera->GetFovY() * 0.5f) * planeDistance * kCoverageMargin;
	const float halfWidth = halfHeight * camera->GetAspectRatio();
	const Dict::Quaternion faceCameraRotation = Dict::Multiply(
		camera->GetRotateQuat(),
		Dict::MakeRotateAxisAngleQuaternion({ 0.0f, 1.0f, 0.0f }, Dict::pi));

	caveFogEndPlane_->SetScale(
		{ std::max(caveFogEndPlaneScale_, halfWidth),
		  std::max(caveFogEndPlaneScale_, halfHeight), 1.0f });
	caveFogEndPlane_->GetWorldTransform()->SetRotateQuat(faceCameraRotation);
	caveFogEndPlane_->SetTranslate(
		cameraPosition + camera->GetForward() * planeDistance);
	caveFogEndPlane_->SetColor(distanceFog->GetColor());
	caveFogEndPlane_->Update();
}

void TitleScene::UpdateWindLines(float deltaTime)
{
	windLineEmitAccumulator_ += kWindLineEmitRate_ * deltaTime;

	auto* random = Dict::SeedManager::GetInstance();
	while (windLineEmitAccumulator_ >= 1.0f)
	{
		windLineEmitAccumulator_ -= 1.0f;

		const float angle = random->GenerateFloat(0.0f, 2.0f * Dict::pi);
		const float radius = random->GenerateFloat(
			kWindLineMinRadius_, kWindLineMaxRadius_);
		const float depth = random->GenerateFloat(
			kWindLineMinDepth_, kWindLineMaxDepth_);
		const float width = random->GenerateFloat(0.035f, 0.10f);
		const float length = random->GenerateFloat(
			kWindLineMinLength_, kWindLineMaxLength_);
		const Dict::Vector3 playerPosition = player_->GetWorldPosition();

		Dict::EulerTransform transform{};
		transform.scale = { width, length, width };
		transform.rotate = { 0.0f, 0.0f, 0.0f };
		transform.translate =
		{
			playerPosition.x + std::cos(angle) * radius,
			playerPosition.y - depth,
			playerPosition.z + std::sin(angle) * radius,
		};

		const float upwardSpeed = 20.0f + kTitleCaveSpeed_ * 0.25f;
		const float lifeTime = random->GenerateFloat(0.35f, 0.70f);
		particleManager_->EmitParticle(
			kWindLineGroup_, transform,
			{ 0.0f, upwardSpeed, 0.0f },
			{ 0.72f, 0.88f, 1.0f, kWindLineAlpha_ }, lifeTime);
	}
}

void TitleScene::UpdateExitSequence(float deltaTime)
{
	switch (exitSequenceState_)
	{
	case ExitSequenceState::WaitingForInput:
		if (entranceSequence_->IsComplete() &&
			inputMapping_->IsTriggered(InputAction::Confirm) &&
			!SceneManager::GetInstance()->GetSceneTransition().IsRunning())
		{
			exitStartPlayerPosition_ = player_->GetTranslate();
			exitSequenceTimer_ = 0.0f;
			exitSequenceState_ = ExitSequenceState::FadingTitle;
		}
		break;

	case ExitSequenceState::FadingTitle:
	{
		exitSequenceTimer_ += deltaTime;
		const float fadeDuration =
			titleFadeOutDuration_ > 0.001f ? titleFadeOutDuration_ : 0.001f;
		const float progress = std::clamp(exitSequenceTimer_ / fadeDuration, 0.0f, 1.0f);
		const float titleAlpha = 1.0f - Dict::SmoothStep01(progress);
		sprites_[0]->SetColor({ 1.0f, 1.0f, 1.0f, titleAlpha });

		if (progress >= 1.0f)
		{
			sprites_[0]->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
			ringEmitter_->SetTranslate(player_->GetWorldPosition());
			ringEmitter_->Emit();
			StartExitBlur();
			exitSequenceTimer_ = 0.0f;
			exitSequenceState_ = ExitSequenceState::MovingPlayer;
		}
		break;
	}

	case ExitSequenceState::MovingPlayer:
	{
		exitSequenceTimer_ += deltaTime;
		const float moveDuration = exitMoveDuration_ > 0.001f ? exitMoveDuration_ : 0.001f;
		const float progress = std::clamp(exitSequenceTimer_ / moveDuration, 0.0f, 1.0f);
		// 落下が加速して見えるように、移動量へEase-Inを適用する。
		const float easedProgress = progress * progress;
		UpdateExitBlur(easedProgress);

		Dict::Vector3 playerPosition = exitStartPlayerPosition_;
		playerPosition.y -= exitMoveDistance_ * easedProgress;
		player_->SetTranslate(playerPosition);

		if (progress >= 1.0f)
		{
			exitSequenceTimer_ = 0.0f;
			exitSequenceState_ = ExitSequenceState::WaitingForDissolve;
		}
		break;
	}

	case ExitSequenceState::WaitingForDissolve:
	{
		exitSequenceTimer_ += deltaTime;
		const float dissolveDelay = dissolveDelay_ > 0.0f ? dissolveDelay_ : 0.0f;
		if (exitSequenceTimer_ >= dissolveDelay &&
			!SceneManager::GetInstance()->GetSceneTransition().IsRunning())
		{
			SceneManager::GetInstance()->SetSceneRequest("GAMEPLAY");
			exitSequenceState_ = ExitSequenceState::Dissolving;
		}
		break;
	}

	case ExitSequenceState::Dissolving:
		break;
	}
}

void TitleScene::StartExitBlur()
{
	auto* controller = SceneManager::GetInstance()->GetPostEffectController();
	if (controller->IsActive(exitBlurHandle_))
	{
		return;
	}

	exitBlurHandle_ = controller->Emit<RadialBlur>(
		"RadialBlur", std::nullopt, nullptr);
	controller->Edit<RadialBlur>(
		exitBlurHandle_,
		[](RadialBlur& blur)
		{
			blur.SetCenter({ 0.5f, 0.5f });
			blur.SetBlurWidth(0.0f);
		});
}

void TitleScene::UpdateExitBlur(float progress)
{
	auto* controller = SceneManager::GetInstance()->GetPostEffectController();
	if (!controller->IsActive(exitBlurHandle_))
	{
		return;
	}

	const float blurWidth = exitBlurMaxWidth_ * std::clamp(progress, 0.0f, 1.0f);
	controller->Edit<RadialBlur>(
		exitBlurHandle_,
		[blurWidth](RadialBlur& blur)
		{
			blur.SetBlurWidth(blurWidth);
		});
}

void TitleScene::StopExitBlur()
{
	if (exitBlurHandle_ == Dict::kInvalidPostEffectHandle)
	{
		return;
	}

	SceneManager::GetInstance()->GetPostEffectController()->Cancel(exitBlurHandle_);
	exitBlurHandle_ = Dict::kInvalidPostEffectHandle;
}

void TitleScene::FinishFadeIn()
{
	
}

void TitleScene::Draw(Dict::CanvasId canvasId)
{
	if (canvasId != Dict::BuiltinCanvas::World)
	{
		return;
	}

	skyBox_->Draw();
	caveFogEndPlane_->Draw();
	terrain_->Draw();

	if (isDrawObject3d_)
	{
		object3dManager_->DrawingCommon();

		for (size_t i = 0; i < object3ds_.size(); i++)
		{
			object3ds_[i]->Draw();
		}

	}

	player_->Draw();
	particleManager_->Draw();

	/*for (size_t i = 0; i < particle3ds.size(); i++)
	{
		particle3ds[i]->Draw();
	}*/


	entranceSequence_->DrawOverlay(isDrawSprite_);

	if (entranceSequence_->IsComplete() &&
		exitSequenceState_ == ExitSequenceState::WaitingForInput)
	{
		if (inputMapping_->GetActiveDevice() == InputDevice::Gamepad)
		{
			controllerPromptText_->Draw();
		} else
		{
			keyboardPromptText_->Draw();
		}
	}

	if (inputManager_->TriggerKey(DIK_0))
	{
		Dict::SoundManager::GetInstance()->SoundPlayWave("Alarm01.wav");
	}
	if (inputManager_->TriggerKey(DIK_1))
	{
		Dict::SoundManager::GetInstance()->SoundPlayWave("test.mp3");

	}

	cameraManager_->DrawDebugUI();

#ifdef _DEBUG
	debugManager_->DrawAll(cameraManager_->GetMainCamera()->GetViewProjectionMatrix());
#endif

}

