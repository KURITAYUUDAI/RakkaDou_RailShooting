#pragma once
#include "BaseScene.h"
#include "Framework.h"

#include "LightManager.h"
#include "CameraManager.h"
#include "DebugDrawManager.h"
#include "collision/CollisionManager.h"


#include "DefaultCameraController.h"
#include "RailCameraController.h"
#include "SkyBox.h"
#include "Terrain.h"
#include "application/object/cave/CaveGameplayEnvironment.h"
#include "application/object/cave/CaveRailPath.h"
#include "application/object/cave/StageProgressLine.h"
#include "Player.h"
#include "Enemy/EnemyManager.h"
#include "Enemy/EnemyStageDirector.h"

#include "EventBus.h"
#include "GamePlaySceneUI.h"
#include "PauseMenu.h"

#include "PostEffectController.h"
#include "application/command/input/InputMapping.h"
#include "gameSequence/GamePlaySequence.h"

#include <array>

class GamePlayScene : public Dict::BaseScene
{
public:

	~GamePlayScene() override = default;

public:

	void Initialize() override;

	void Finalize() override;

	void Update(const float& deltaTime) override;

	void FinishFadeIn() override;

	void Draw(Dict::CanvasId canvasId) override;

private:
	enum class ScenePhase
	{
		Entry,
		Play,
		Clear,
		GameOver,
	};

	void InitializeEntrySequence();
	void StartSequence(std::unique_ptr<GamePlaySequence> sequence, ScenePhase phase);
	void UpdateActiveSequence(float deltaTime);
	void FinishActiveSequence(SequenceCompletionAction action);
	SequencePolicy GetCurrentPolicy() const;

	void UpdateStageTitle(float deltaTime);
	void DrawStageTitle();
	void StartStageClearSequence();

	void UpdateGameplayDebugUI();
	void UpdateGameplaySystems(const float& deltaTime);
	GameUIFrameSnapshot BuildGameUIFrameSnapshot() const;
	void StartGameOverSequence();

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

	// 衝突マネージャー
	Dict::CollisionManager* collisionManager_ = Dict::CollisionManager::GetInstance();

	// 敵マネージャー
	EnemyManager* enemyManager_ = EnemyManager::GetInstance();


private:

	bool isDrawSprite_ = false;

	bool isDrawObject3d_ = true;

	// カメラ
	std::unique_ptr<Dict::Camera> camera_ = nullptr;

	/*std::unique_ptr<DebugCamera> debugCamera_;*/
	bool isDebugCamera_ = false;

	std::unique_ptr<DefaultCameraController> defaultCameraController_ = nullptr;

	std::unique_ptr<RailCameraController> railCameraController_ = nullptr;
	std::unique_ptr<CaveRailPath> caveRailPath_ = nullptr;

	ScenePhase scenePhase_ = ScenePhase::Entry;
	std::unique_ptr<GamePlaySequence> activeSequence_ = nullptr;
	std::unique_ptr<StageProgressLine> stageProgressLine_ = nullptr;
	std::unique_ptr<Dict::Text> stageTitleText_ = nullptr;
	Dict::Vector3 gameplayPlayerRailPosition_ = { 0.0f, -1.7f, -7.5f };
	float stageTitleTimer_ = 0.0f;
	bool isStageTitleTimerActive_ = false;
	static constexpr float kStageTitleDelay_ = 1.0f;
	static constexpr float kStageTitleDuration_ = 3.0f;
	Dict::Vector2 mousePosition_ = { 0.0f, 0.0f };

	std::unique_ptr<CaveGameplayEnvironment> caveEnvironment_ = nullptr;

	std::unique_ptr<Player> player_ = nullptr;

	std::unique_ptr<EnemyStageDirector> enemyStageDirector_ = nullptr;

	std::unique_ptr<Dict::ParticleEmitter> slashEmitter_ = nullptr;

	std::unique_ptr<Dict::ParticleEmitter> ringEmitter_ = nullptr;

	std::unique_ptr<Dict::ParticleEmitter> cylinderEmitter_ = nullptr;

	std::unique_ptr<Dict::EventBus> eventBus_;
	Dict::EventSubscriber eventSubscriber_;

	std::unique_ptr<GamePlaySceneUI> sceneUI_;

	std::unique_ptr<PauseMenu> pauseMenu_;
	bool isPaused_ = false;
	Dict::PostEffectHandle bloomHandle_;
	Dict::PostEffectHandle glayscaleHandle_;
};

