#include "ResultScene.h"
#include "SpriteUtility.h"
#include "SceneManager.h"
#include "LightManager.h"
#include "CameraManager.h"
#include "PrimitiveManager.h"

void ResultScene::Initialize()
{
	inputMapping_->SetContext(InputContext::Result);

	// Textureを読んで転送する
	textureManager_->LoadTexture("uvChecker.png");
	textureManager_->LoadTexture("monsterBall.png");
	textureManager_->LoadTexture("title.png");

	int textureIndex = 0;
	const char* textureOptions[] = { "Checker", "monsterBall" };

	// シーン初期化始め
	camera_ = std::make_unique<Dict::Camera>();
	camera_->Initialize();
	/*camera_->SetRotate({ kPi / 3.0f, kPi, 0.0f });
	camera_->SetTranslate({ 0.0f, 9.0f, 5.0f });*/
	camera_->SetRotate({ 0.0f, Dict::kPi, 0.0f });
	camera_->SetTranslate({ 0.0f, 0.0f, 15.0f });


	/*object3dManager_->SetDefaultCamera(camera_.get());
	particleManager_->SetDefaultCamera(camera_.get());*/

	cameraManager_->Initialize();
	cameraManager_->GetMainCamera()->SetFarClip(300.0f);
	cameraManager_->AddCamera("Default", camera_.get());
	cameraManager_->SetActiveCamera("Default");

	defaultCameraController_ = std::make_unique<DefaultCameraController>();
	defaultCameraController_->Initialize();
	defaultCameraController_->GetWorldTransform()->SetTranslate(camera_->GetTranslate());
	defaultCameraController_->GetWorldTransform()->SetRotate(camera_->GetRotate());

	cameraManager_->AddCameraController("Default", defaultCameraController_.get());
	cameraManager_->SetActiveCameraController("Default");

	skyBox_ = std::make_unique<SkyBox>();
	skyBox_->Initialize();
	skyBox_->SetCamera(camera_.get());

	Dict::LightManager::GetInstance()->Initialize();
	Dict::LightManager::GetInstance()->SetDirectionalLightColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	Dict::LightManager::GetInstance()->SetDirectionalLightDirection(
		Dict::Normalize(Dict::Vector3{ 0.0f, -1.0f, -1.0f }));
	Dict::LightManager::GetInstance()->SetDirectionalLightIntensity(1.0f);

	sprites_.push_back(Dict::SpriteUtility::Create(
		"title.png", Dict::Vector2{ 100.0f, 100.0f }));



	Dict::ModelManager::GetInstance()->LoadModel("", "plane.obj");
	Dict::ModelManager::GetInstance()->LoadModel("", "axis.obj");
	Dict::PrimitiveManager::GetInstance()->Initialize();
	Dict::PrimitiveManager::GetInstance()->CreateBox("box_primitive");

	//for (size_t i = 0; i < 3; i++)
	//{
	//	std::unique_ptr<Object3d> newObject3d = std::make_unique<Object3d>();
	//	newObject3d->Initialize();
	//	newObject3d->SetModel("box_primitive");
	//	newObject3d->SetEnableLighting(false);
	//	object3ds_.push_back(std::move(newObject3d));
	//}


	particleManager_->SetModel("plane.obj");
	particleManager_->CreateParticleGroup("circle", "circle.png");


	Dict::AABB  aabb;
	aabb.max = { 1.0f, 1.0f, 1.0f };
	aabb.min = { -1.0f, -1.0f, -1.0f };
	particleManager_->CreateAccelerationField({ 5.0f, 0.0f, 0.0f }, aabb);


	for (size_t i = 0; i < 1; i++)
	{
		std::unique_ptr<Dict::ParticleEmitter> emitter = std::make_unique<Dict::ParticleEmitter>();
		Dict::EulerTransform transform = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
		emitter->Initialize("circle", transform, 3, 0.2f);
		emitters_.push_back(std::move(emitter));
	}

	Dict::FreeTypeManager::GetInstance()->Initialize();
	Dict::TextManager::GetInstance()->Initialize();

	keyboardConfirmPromptText_ = std::make_unique<Dict::Text>();
	keyboardConfirmPromptText_->Initialize(
		"fonts/x8y12pxTheStrongGamer.ttf", 48,
		inputMapping_->GetBindingLabel(
			InputContext::Result, InputAction::Confirm, InputDevice::Keyboard));
	keyboardConfirmPromptText_->SetPosition({ 20.0f, 540.0f });
	keyboardConfirmPromptText_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });

	controllerConfirmPromptText_ = std::make_unique<Dict::Text>();
	controllerConfirmPromptText_->Initialize(
		"fonts/x8y12pxTheStrongGamer.ttf", 48,
		inputMapping_->GetBindingLabel(
			InputContext::Result, InputAction::Confirm, InputDevice::Gamepad));
	controllerConfirmPromptText_->SetPosition({ 20.0f, 540.0f });
	controllerConfirmPromptText_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });

	// シーン初期化終わり

	Dict::SoundManager::GetInstance()->SoundLoadFile("", "Alarm01.wav");
	Dict::SoundManager::GetInstance()->SoundLoadFile("", "test.mp3");
}

void ResultScene::Finalize()
{
	if (controllerConfirmPromptText_)
	{
		controllerConfirmPromptText_->Finalize();
		controllerConfirmPromptText_.reset();
	}
	if (keyboardConfirmPromptText_)
	{
		keyboardConfirmPromptText_->Finalize();
		keyboardConfirmPromptText_.reset();
	}
	Dict::FontManager::GetInstance()->Finalize();
	Dict::TextManager::GetInstance()->Finalize();
	Dict::FreeTypeManager::GetInstance()->Finalize();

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

	if (skyBox_)
	{
		skyBox_->Finalize();
		skyBox_.reset();
	}

	camera_->Finalize();
	camera_.reset();

	Dict::LightManager::GetInstance()->Finalize();
	cameraManager_->Finalize();
	//PostEffectManager::GetInstance()->Clear();
}

void ResultScene::Update(const float& deltaTime)
{
	if (inputManager_->TriggerKey(DIK_F1) &&
		!SceneManager::GetInstance()->GetSceneTransition().IsRunning())
	{
		SceneManager::GetInstance()->SetSceneRequest("TITLE");
		return;
	}

	if (inputMapping_->IsTriggered(InputAction::Confirm))
	{
		// シーン切り替え
		SceneManager::GetInstance()->SetSceneRequest("TITLE");
		return;
	}

	if (inputManager_->TriggerKey(DIK_F12))
	{
		// シーン切り替え
		SceneManager::GetInstance()->SetSceneRequest("TEST");
		return;
	}

	Dict::WorldTransform::AdvanceFrame();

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


	ImGui::Begin("DebugBox");
	
	for (size_t i = 0; i < object3ds_.size(); ++i)
	{
		Dict::Vector3 scale = object3ds_[i]->GetScale();
		ImGui::InputFloat3(("scale" + std::to_string(i)).c_str(), &scale.x, "%.3f", ImGuiInputTextFlags_ReadOnly);
		Dict::Vector3 rotate = object3ds_[i]->GetRotate();
		ImGui::InputFloat3(("rotate" + std::to_string(i)).c_str(), &rotate.x, "%.3f", ImGuiInputTextFlags_ReadOnly);
		Dict::Vector3 translate = object3ds_[i]->GetTranslate();
		ImGui::InputFloat3(("translate" + std::to_string(i)).c_str(), &translate.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

	}

	ImGui::End();

	ImGui::Begin("LightSetting");

	/*int32_t enableLighting = object3ds_[0]->GetEnableLighting();*/
	Dict::Vector4 directionLightColor = Dict::LightManager::GetInstance()->GetDirectionalLightColor();
	Dict::Vector3 directionLightDirection = Dict::LightManager::GetInstance()->GetDirectionalLightDirection();
	float directionLightIntensity = Dict::LightManager::GetInstance()->GetDirectionalLightIntensity();
	/*if (ImGui::Checkbox("EnableLighting", (bool*)&enableLighting))
	{
		object3ds_[0]->SetEnableLighting(enableLighting);
	}*/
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

	Dict::Vector3 cameraPos = cameraManager_->GetCameraWorldPosition();
	ImGui::InputFloat3("CameraData", &cameraPos.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

	ImGui::End();

#endif



	/*

	directionalLightData->direction = Vector3{ directionLightDirection.x, directionLightDirection.y, directionLightDirection.z };

	*/


	/*worldMatrixSphere = MakeAffineMatrix(transformSphere.scale, transformSphere.rotate, transformSphere.translate);
	wvpMatrixSphere = Multiply(worldMatrixSphere, Multiply(viewMatrix, projectionMatrix));
	transformationMatrixDataSphere->world = worldMatrixSphere;
	transformationMatrixDataSphere->wvp = wvpMatrixSphere;*/

	mousePosition_.x = static_cast<float>(inputManager_->MousePoint().x);
	mousePosition_.y = static_cast<float>(inputManager_->MousePoint().y);

	cameraManager_->SetActiveCamera("Default");
	cameraManager_->Update(deltaTime);
	skyBox_->Update();


	for (auto it = sprites_.begin(); it != sprites_.end(); ++it)
	{
		Dict::Sprite* sprite = it->get();
		sprite->Update();
	}

	//for (auto it = object3ds_.begin(); it != object3ds_.end(); ++it)
	//{
	//	Object3d* object3d = it->get();
	//	object3d->Update();
	//}

	for (auto it = emitters_.begin(); it != emitters_.end(); ++it)
	{
		Dict::ParticleEmitter* emitter = it->get();
		emitter->Update(deltaTime);
	}

	keyboardConfirmPromptText_->Update();
	controllerConfirmPromptText_->Update();

	particleManager_->Update(deltaTime);

	//// ImGuiの内部コマンドを生成する
	//ImGui::Render();
}

void ResultScene::FinishFadeIn()
{}

void ResultScene::Draw(Dict::CanvasId canvasId)
{
	if (canvasId != Dict::BuiltinCanvas::kWorld)
	{
		return;
	}

	skyBox_->Draw();

	if (isDrawObject3d_)
	{
		/*for (size_t i = 0; i < object3ds_.size(); i++)
		{
			object3ds_[i]->Draw();
		}*/
	}


	/*particleManager_->Draw();*/

	/*for (size_t i = 0; i < particle3ds.size(); i++)
	{
		particle3ds[i]->Draw();
	}*/


	if (isDrawSprite_)
	{
		for (size_t i = 0; i < sprites_.size(); i++)
		{
			sprites_[i]->Draw();
		}
	}

	if (inputMapping_->GetActiveDevice() == InputDevice::Gamepad)
	{
		controllerConfirmPromptText_->Draw();
	} else
	{
		keyboardConfirmPromptText_->Draw();
	}

	if (inputManager_->TriggerKey(DIK_0))
	{
		Dict::SoundManager::GetInstance()->SoundPlayWave("Alarm01.wav");
	}
	if (inputManager_->TriggerKey(DIK_1))
	{
		Dict::SoundManager::GetInstance()->SoundPlayWave("test.mp3");

	}
}
