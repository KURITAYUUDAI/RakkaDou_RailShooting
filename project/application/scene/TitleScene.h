#pragma once
#include "BaseScene.h"
#include "Framework.h"

#include "Text.h"
#include "CameraManager.h"
#include "DefaultCameraController.h"

#include "LightManager.h"
#include "DebugDrawManager.h"
#include "PrimitiveManager.h"
#include "SkyBox.h"
#include "Terrain.h"
#include "player/Player.h"
#include "PostEffectController.h"
#include "application/command/input/InputMapping.h"
#include "titleSequence/TitleEntranceSequence.h"

class TitleScene : public Dict::BaseScene
{
public:

	~TitleScene() override = default;

public:

	void Initialize() override;

	void Finalize() override;

	void Update(const float& deltaTime) override;

	void FinishFadeIn() override;

	void Draw(Dict::CanvasId canvasId) override;

private:
	enum class ExitSequenceState
	{
		WaitingForInput,
		FadingTitle,
		MovingPlayer,
		WaitingForDissolve,
		Dissolving,
	};

	void UpdateExitSequence(float deltaTime);
	void UpdateCaveFogEndPlane();
	void UpdateWindLines(float deltaTime);
	void StartExitBlur();
	void UpdateExitBlur(float progress);
	void StopExitBlur();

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

	// モデルマネージャー
	Dict::ModelManager* modelManager_ = Dict::ModelManager::GetInstance();

	// 3Dオブジェクトマネージャー
	Dict::Object3dManager* object3dManager_ = Dict::Object3dManager::GetInstance();

	// サウンドマネージャー
	Dict::SoundManager* soundManager_ = Dict::SoundManager::GetInstance();

	// ライトマネージャー
	Dict::LightManager* lightManager_ = Dict::LightManager::GetInstance();

	// カメラマネージャー
	Dict::CameraManager* cameraManager_ = Dict::CameraManager::GetInstance();

	// デバッグ描画マネージャー
	Dict::DebugDrawManager* debugManager_ = Dict::DebugDrawManager::GetInstance();

	// プリミティブマネージャー
	Dict::PrimitiveManager* primitiveManager_ = Dict::PrimitiveManager::GetInstance();

private:

	bool isDrawSprite_ = true;

	bool isDrawObject3d_ = false;

	// カメラ
	std::unique_ptr<Dict::Camera> camera_ = nullptr;

	/*std::unique_ptr<DebugCamera> debugCamera_;*/
	bool isDebugCamera_ = false;

	std::unique_ptr<DefaultCameraController> defaultCameraController_ = nullptr;
	std::unique_ptr<SkyBox> skyBox_ = nullptr;
	std::unique_ptr<Terrain> terrain_ = nullptr;
	std::unique_ptr<Dict::Object3d> caveFogEndPlane_ = nullptr;
	float caveFogEndPlaneScale_ = 50.0f;
	float caveFogEndPlaneOffset_ = 0.0f;
	float windLineEmitAccumulator_ = 0.0f;
	static constexpr float kTitleCaveSpeed_ = 300.0f;
	static constexpr const char* kWindLineGroup_ = "title_wind_line";
	static constexpr float kWindLineMinRadius_ = 6.0f;
	static constexpr float kWindLineMaxRadius_ = 32.0f;
	static constexpr float kWindLineMinDepth_ = 30.0f;
	static constexpr float kWindLineMaxDepth_ = 150.0f;
	static constexpr float kWindLineMinLength_ = 3.0f;
	static constexpr float kWindLineMaxLength_ = 22.0f;
	static constexpr float kWindLineEmitRate_ = 48.0f;
	static constexpr float kWindLineAlpha_ = 0.28f;

	Dict::Vector2 mousePosition_ = { 0.0f, 0.0f };

	std::unique_ptr<Dict::Sprite> openingFadeSprite_;

	std::unique_ptr<Dict::Text> keyboardPromptText_;
	std::unique_ptr<Dict::Text> controllerPromptText_;

	std::unique_ptr<Dict::ParticleEmitter> ringEmitter_;

	std::unique_ptr<Dict::ParticleEmitter> cylinderEmitter_;

	std::unique_ptr<Player> player_;

	std::unique_ptr<TitleEntranceSequence> entranceSequence_;

	ExitSequenceState exitSequenceState_ = ExitSequenceState::WaitingForInput;
	Dict::Vector3 exitStartPlayerPosition_{};
	float exitSequenceTimer_ = 0.0f;
	float titleFadeOutDuration_ = 0.25f;
	float exitMoveDuration_ = 1.0f;
	float exitMoveDistance_ = 260.0f;
	float dissolveDelay_ = 0.5f;
	float exitBlurMaxWidth_ = 0.015f;
	Dict::PostEffectHandle exitBlurHandle_ = Dict::kInvalidPostEffectHandle;

};

