#include "GamePlaySceneUI.h"
#include "HPGageUI.h"
#include "LockOnUI.h"
#include "DirectXBase.h"
#include "CameraManager.h"
#include "time/DeltaTimeManager.h"

namespace
{
	// Control guide layout
	const char* const kControlGuideFontPath =
		"fonts/x8y12pxTheStrongGamer.ttf";
	const uint32_t kControlGuideFontSize = 30;
	const Dict::Vector2 kControlGuidePosition = { 10.0f, 500.0f };
	const Dict::Vector4 kControlGuideColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	// Player HP gauge layout
	const HPGageUIConfig kPlayerHPGageConfig{
		{ 32.0f, 32.0f }, { 36.0f, 36.0f },
		{ 308.0f, 40.0f }, { 300.0f, 32.0f },
		{ 0.8f, 0.8f, 0.8f, 1.0f },
		{ 0.0f, 1.0f, 1.0f, 1.0f },
		"white1x1.png", "white1x1.png",
		HPGageDirection::LeftToRight, Dict::UILayer::Screen };

	// Boss HP gauge layout
	const HPGageUIConfig kBossHPGageConfig{
		{ 1248.0f, 32.0f }, { 1244.0f, 36.0f },
		{ 308.0f, 40.0f }, { 300.0f, 32.0f },
		{ 0.8f, 0.8f, 0.8f, 1.0f },
		{ 1.0f, 0.0f, 0.0f, 1.0f },
		"white1x1.png", "white1x1.png",
		HPGageDirection::RightToLeft, Dict::UILayer::Screen };

	// Overhead enemy HP gauge layout
	const Dict::Vector3 kOverheadHPWorldOffset = { 1.0f, 1.0f, 0.0f };
	const Dict::Vector2 kOverheadHPGageSize = { 100.0f, 8.0f };
	const Dict::Vector4 kOverheadHPGageBackColor = { 0.2f, 0.2f, 0.2f, 1.0f };
	const Dict::Vector4 kOverheadHPGageFillColor = { 0.8f, 0.0f, 0.0f, 1.0f };

	// Projection fallback
	const Dict::Vector2 kOffscreenPosition = { -10000.0f, -10000.0f };
}

void GamePlaySceneUI::Initialize()
{
    uiManager_ = std::make_unique<Dict::UIManager<GameUIViewModel>>();
    uiManager_->Initialize();

    gameUIController_ = std::make_unique<GameUIController>();
    gameUIController_->Initialize();

	keyboardControlText_ = std::make_unique<Dict::Text>();
	const auto keyboardLabel = [this](InputAction action)
	{
		return inputMapping_->GetBindingLabel(
			InputContext::Gameplay, action, InputDevice::Keyboard);
	};
	keyboardControlText_->Initialize(
		kControlGuideFontPath,
		kControlGuideFontSize,
		keyboardLabel(InputAction::Move) + U" : MOVE\n" +
		keyboardLabel(InputAction::Shot) + U" : SHOT\n" +
		keyboardLabel(InputAction::Avoid) + U" : AVOID\n" +
		keyboardLabel(InputAction::LockOn) + U" : LOCKON\n" +
		keyboardLabel(InputAction::Melee) + U" : MELEE\n" +
		keyboardLabel(InputAction::Pause) + U" : PAUSE");
	keyboardControlText_->SetPosition(kControlGuidePosition);
	keyboardControlText_->SetColor(kControlGuideColor);

	controllerControlText_ = std::make_unique<Dict::Text>();
	const auto controllerLabel = [this](InputAction action)
	{
		return inputMapping_->GetBindingLabel(
			InputContext::Gameplay, action, InputDevice::Gamepad);
	};
	controllerControlText_->Initialize(
		kControlGuideFontPath,
		kControlGuideFontSize,
		controllerLabel(InputAction::Move) + U" : MOVE\n" +
		controllerLabel(InputAction::Shot) + U" : SHOT\n" +
		controllerLabel(InputAction::Avoid) + U" : AVOID\n" +
		controllerLabel(InputAction::LockOn) + U" : LOCKON\n" +
		controllerLabel(InputAction::Melee) + U" : MELEE\n" +
		controllerLabel(InputAction::Pause) + U" : PAUSE");
	controllerControlText_->SetPosition(kControlGuidePosition);
	controllerControlText_->SetColor(kControlGuideColor);

    auto playerHPGage = std::make_unique<HPGageUI>();
    playerHPGage->SetConfig(kPlayerHPGageConfig);

    playerHPGage->SetHPGetter(
        [](const GameUIViewModel& viewModel) -> const HPViewModel&
        {
            return viewModel.playerHitPoint;
        }
    );
    playerHPGage->Initialize();

    uiManager_->AddUI(std::move(playerHPGage));

   /* auto lockOn = std::make_unique<LockOnUI>();*/
    

    /*auto enemyHPGage = std::make_unique<HPGageUI>();
    HPGageUIConfig enemyConfig{};
    enemyConfig.backPos = { 1248.0f, 32.0f };
    enemyConfig.fillPos = { 1244.0f, 36.0f };
    enemyConfig.backSize = { 308.0f, 40.0f };
    enemyConfig.fillSize = { 300.0f, 32.0f };
    enemyConfig.backColor = { 0.8f, 0.8f, 0.8f, 1.0f };
    enemyConfig.fillColor = { 1.0f, 0.0f, 0.0f, 1.0f };
    enemyConfig.direction = HPGageDirection::RightToLeft;
    enemyConfig.layer = UILayer::Screen;

    enemyHPGage->SetConfig(enemyConfig);

    enemyHPGage->SetHPGetter(
        [](const GameUIViewModel& viewModel) -> const HPViewModel&{
            return viewModel.bossHitPoint;
        }
    );

    enemyHPGage->Initialize();

    uiManager_->AddUI(std::move(enemyHPGage));*/
}

void GamePlaySceneUI::SyncSnapshot(const GameUIFrameSnapshot& snapshot)
{
	gameUIController_->SyncSnapshot(snapshot);
}

void GamePlaySceneUI::Finalize()
{
	if (keyboardControlText_)
    {
		keyboardControlText_->Finalize();
		keyboardControlText_.reset();
	}

	if (controllerControlText_)
	{
		controllerControlText_->Finalize();
		controllerControlText_.reset();
    }

    if (gameUIController_)
    {
        gameUIController_->Finalize();
        gameUIController_.reset();
    }

    uiManager_.reset();
}

void GamePlaySceneUI::Update(float deltaTime)
{
    deltaTime_ = Dict::DeltaTimeManager::GetInstance()->GetDeltaTime(Dict::DeltaTimeGroup::UI);

    gameUIController_->Update(deltaTime_);

    SyncScreenBossHPGage();
    SyncOverHeadEnemyHPGages();
    SyncLockOnUI();

    uiManager_->Update(gameUIController_->GetViewModel(), deltaTime_);
	keyboardControlText_->Update();
	controllerControlText_->Update();
}

Dict::Vector2 GamePlaySceneUI::ProjectWorldToScreen(
	const Dict::Vector3& worldPosition) const
{
	const Dict::Matrix4x4 vpMatrix =
		Dict::CameraManager::GetInstance()->GetMainCamera()->GetViewProjectionMatrix();
	const Dict::Matrix4x4 viewport = Dict::DirectXBase::GetInstance()->GetViewportMatrix();
	const Dict::Matrix4x4 screenMatrix = vpMatrix * viewport;

	const float screenX = worldPosition.x * screenMatrix.m[0][0] +
		worldPosition.y * screenMatrix.m[1][0] +
		worldPosition.z * screenMatrix.m[2][0] + screenMatrix.m[3][0];
	const float screenY = worldPosition.x * screenMatrix.m[0][1] +
		worldPosition.y * screenMatrix.m[1][1] +
		worldPosition.z * screenMatrix.m[2][1] + screenMatrix.m[3][1];
	const float w = worldPosition.x * screenMatrix.m[0][3] +
		worldPosition.y * screenMatrix.m[1][3] +
		worldPosition.z * screenMatrix.m[2][3] + screenMatrix.m[3][3];
	if (w <= kProjectionEpsilon)
	{
		return kOffscreenPosition;
	}
	return { screenX / w, screenY / w };
}

void GamePlaySceneUI::DrawLayer(const Dict::UILayer& layer)
{
    uiManager_->DrawLayer(layer);

	if (isVisible_ && layer == Dict::UILayer::Screen)
	{
		if (inputMapping_->GetActiveDevice() == InputDevice::Gamepad)
		{
			controllerControlText_->Draw();
		} else
		{
			keyboardControlText_->Draw();
		}
	}
}

void GamePlaySceneUI::SyncScreenBossHPGage()
{
    const EnemyHPViewModel* target = FindScreenBossTarget();

    if (!target)
    {
        if (screenBossHPGageUIID_ != Dict::kInvalidUIID)
        {
            uiManager_->RemoveUI(screenBossHPGageUIID_);
            screenBossHPGageUIID_ = Dict::kInvalidUIID;
            screenBossEnemyID_ = 0;
        }

        return;
    }

    if (screenBossHPGageUIID_ != Dict::kInvalidUIID &&
        screenBossEnemyID_ == target->enemyID)
    {
        return;
    }

    if (screenBossHPGageUIID_ != Dict::kInvalidUIID)
    {
        uiManager_->RemoveUI(screenBossHPGageUIID_);
        screenBossHPGageUIID_ = Dict::kInvalidUIID;
    }

    screenBossEnemyID_ = target->enemyID;

    auto hpGage = std::make_unique<HPGageUI>();

    hpGage->SetConfig(kBossHPGageConfig);

    EnemyID enemyID = target->enemyID;

    hpGage->SetHPGetter(
        [enemyID](const GameUIViewModel& viewModel) -> const HPViewModel&{
            for (const auto& enemyHP : viewModel.enemyHitPoints)
            {
                if (enemyHP.enemyID == enemyID)
                {
                    return enemyHP.hitPoint;
                }
            }

            static HPViewModel dummy{};
            return dummy;
        }
    );

    hpGage->Initialize();

    screenBossHPGageUIID_ = uiManager_->AddUI(std::move(hpGage));
}

void GamePlaySceneUI::SyncOverHeadEnemyHPGages()
{
    const GameUIViewModel& viewModel = gameUIController_->GetViewModel();

    for (const auto& enemyHP : viewModel.enemyHitPoints)
    {
        EnemyID enemyID = enemyHP.enemyID;

		if (!viewModel.isLockOn || viewModel.targetEnemyID != enemyID)
		{
			continue;
		}

        if (!enemyHP.isVisible)
        {
            continue;
        }

        if (!HasEnemyHPGageDisplay(
            enemyHP.displayType,
            EnemyHPGageDisplayType::OverHead))
        {
            continue;
        }

        if (overHeadHPGageUIIDs_.contains(enemyID))
        {
            continue;
        }

        auto hpGage = std::make_unique<HPGageUI>();

        HPGageUIConfig config{};
        const Dict::Vector2 screenPosition =
			ProjectWorldToScreen(enemyHP.worldPosition + kOverheadHPWorldOffset);
        config.backPos = screenPosition;
        config.fillPos = screenPosition;
        config.backSize = kOverheadHPGageSize;
        config.fillSize = kOverheadHPGageSize;
        config.backColor = kOverheadHPGageBackColor;
        config.fillColor = kOverheadHPGageFillColor;
        config.direction = HPGageDirection::RightToLeft;
        config.layer = Dict::UILayer::Screen;

        hpGage->SetConfig(config);

        hpGage->SetHPGetter(
            [enemyID](const GameUIViewModel& viewModel) -> const HPViewModel&{
                for (const auto& enemyHP : viewModel.enemyHitPoints)
                {
                    if (enemyHP.enemyID == enemyID)
                    {
                        return enemyHP.hitPoint;
                    }
                }

                static HPViewModel dummy{};
                return dummy;
            }
        );

        hpGage->SetPositionGetter(
            [this, enemyID](const GameUIViewModel& viewModel) -> Dict::Vector2{
                for (const auto& enemyHP : viewModel.enemyHitPoints)
                {
                    if (enemyHP.enemyID == enemyID)
                    {
                        return ProjectWorldToScreen(
							enemyHP.worldPosition + kOverheadHPWorldOffset);
                    }
                }

                return {};
            }
        );

        hpGage->Initialize();

        Dict::UIID uiID = uiManager_->AddUI(std::move(hpGage));
        overHeadHPGageUIIDs_[enemyID] = uiID;
    }

    for (auto it = overHeadHPGageUIIDs_.begin();
         it != overHeadHPGageUIIDs_.end(); )
    {
        EnemyID enemyID = it->first;

        bool shouldExist = false;

        for (const auto& enemyHP : viewModel.enemyHitPoints)
        {
            if (enemyHP.enemyID != enemyID)
            {
                continue;
            }

            shouldExist =
				viewModel.isLockOn &&
				viewModel.targetEnemyID == enemyID &&
                enemyHP.isVisible &&
                HasEnemyHPGageDisplay(
                    enemyHP.displayType,
                    EnemyHPGageDisplayType::OverHead);

            break;
        }

        if (!shouldExist)
        {
            uiManager_->RemoveUI(it->second);
            it = overHeadHPGageUIIDs_.erase(it);
        } else
        {
            ++it;
        }
    }
}

void GamePlaySceneUI::SyncLockOnUI()
{
    const GameUIViewModel& viewModel = gameUIController_->GetViewModel();

    // 1. ロックオンしていない場合
    if (!viewModel.isLockOn)
    {
        // すでにUIが存在するなら削除する
        if (lockOnUIID_ != Dict::kInvalidUIID)
        {
            uiManager_->RemoveUI(lockOnUIID_);
            lockOnUIID_ = Dict::kInvalidUIID; // 無効値に戻す
        }
        return;
    }

    // 2. ロックオン中、かつすでにUIが生成されている場合は何もしない
    if (lockOnUIID_ != Dict::kInvalidUIID)
    {
        return;
    }

    // 3. ロックオン中、かつUIがまだ未生成の場合のみ作成して Add する

    auto lockOnUI = std::make_unique<LockOnUI>();

    // 座標取得用ラムダの登録
    lockOnUI->SetPositionGetter(
        [this](const GameUIViewModel& viewModel) -> Dict::Vector2
        {
			return ProjectWorldToScreen(viewModel.targetEnemyWorldPosition);
        }
    );

    // 表示フラグ取得用ラムダの登録
    lockOnUI->SetVisibilityGetter(
        [](const GameUIViewModel& viewModel) -> bool
        {
           return viewModel.isLockOn;
        }
    );

    lockOnUI->Initialize();

    lockOnUIID_ = uiManager_->AddUI(std::move(lockOnUI));
}

const EnemyHPViewModel* GamePlaySceneUI::FindScreenBossTarget() const
{
    const GameUIViewModel& viewModel = gameUIController_->GetViewModel();

    const EnemyHPViewModel* result = nullptr;

    for (const auto& enemyHP : viewModel.enemyHitPoints)
    {
        if (!enemyHP.isVisible)
        {
            continue;
        }

        if (!HasEnemyHPGageDisplay(
            enemyHP.displayType,
            EnemyHPGageDisplayType::ScreenBoss))
        {
            continue;
        }

        if (!result ||
            enemyHP.screenBossPriority > result->screenBossPriority)
        {
            result = &enemyHP;
        }
    }

    return result;
}


