#pragma once
#include <memory>
#include <unordered_map>
#include "UIManager.h"
#include "SceneUIBase.h"
#include "GameUIController.h"
#include "GamePlayUIUtility.h"
#include "Text.h"
#include "application/command/input/InputMapping.h"

class GamePlaySceneUI : public Dict::SceneUIBase
{
public:
    void Initialize() override;
    void Finalize() override;
    void Update(float deltaTime) override;
    void DrawLayer(const Dict::UILayer& layer) override;
    void SyncSnapshot(const GameUIFrameSnapshot& snapshot);

    void SetIsVisible(bool visible) override
    {
        isVisible_ = visible;
        uiManager_->SetIsVisible(visible);
    }

private:
	static constexpr float kProjectionEpsilon = 0.000001f;

    void SyncScreenBossHPGage();
    void SyncOverHeadEnemyHPGages();
    void SyncLockOnUI();
    Dict::Vector2 ProjectWorldToScreen(const Dict::Vector3& worldPosition) const;

    const EnemyHPViewModel* FindScreenBossTarget() const;

private:

    float deltaTime_ = 0.0f;

    std::unique_ptr<Dict::UIManager<GameUIViewModel>> uiManager_;
    std::unique_ptr<GameUIController> gameUIController_;
	InputMapping* inputMapping_ = InputMapping::GetInstance();
    std::unique_ptr<Dict::Text> keyboardControlText_;
    std::unique_ptr<Dict::Text> controllerControlText_;
    bool isVisible_ = true;

    Dict::UIID screenBossHPGageUIID_ = Dict::kInvalidUIID;
    EnemyID screenBossEnemyID_ = 0;

    std::unordered_map<EnemyID, Dict::UIID> overHeadHPGageUIIDs_;
    Dict::UIID lockOnUIID_ = Dict::kInvalidUIID;
};

