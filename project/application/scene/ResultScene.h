#pragma once
#include "BaseScene.h"
#include "Framework.h"
#include "CameraManager.h"
#include "DefaultCameraController.h"
#include "SkyBox.h"
#include "Text.h"
#include "application/command/input/InputMapping.h"

class ResultScene : public Dict::BaseScene
{
public: 
	
	~ResultScene() override = default;

public:

	void Initialize() override;

	void Finalize() override;

	void Update(const float& deltaTime) override;

	void FinishFadeIn() override;

	void Draw(Dict::CanvasId canvasId) override;

private:

	std::vector<std::unique_ptr<Dict::Sprite>> sprites_;

	std::vector<std::unique_ptr<Dict::Object3d>> object3ds_;

	std::list<std::unique_ptr<Dict::ParticleEmitter>> emitters_;

private:

	// テクスチャマネージャー
	Dict::TextureManager* textureManager_ = Dict::TextureManager::GetInstance();

	// パーティクルマネージャー
	Dict::ParticleManager* particleManager_ = Dict::ParticleManager::GetInstance();

	// インプットマネージャー
	Dict::InputManager* inputManager_ = Dict::InputManager::GetInstance();
	InputMapping* inputMapping_ = InputMapping::GetInstance();

	// スプライトマネージャー
	Dict::SpriteManager* spriteManager_ = Dict::SpriteManager::GetInstance();

	// 3Dオブジェクトマネージャー
	Dict::Object3dManager* object3dManager_ = Dict::Object3dManager::GetInstance();

	// カメラマネージャー
	Dict::CameraManager* cameraManager_ = Dict::CameraManager::GetInstance();

private:

	bool isDrawSprite_ = true;

	bool isDrawObject3d_ = true;

	// カメラ
	std::unique_ptr<Dict::Camera> camera_ = nullptr;
	// 背景
	std::unique_ptr<SkyBox> skyBox_ = nullptr;
	bool isDebugCamera_ = false;
	std::unique_ptr<DefaultCameraController> defaultCameraController_ = nullptr;

	Dict::Vector2 mousePosition_ = { 0.0f, 0.0f };

	std::unique_ptr<Dict::Text> keyboardConfirmPromptText_;
	std::unique_ptr<Dict::Text> controllerConfirmPromptText_;
};

