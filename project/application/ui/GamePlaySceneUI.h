#pragma once
#include <memory>
#include <unordered_map>
#include "UIManager.h"
#include "SceneUIBase.h"
#include "GameUIController.h"
#include "GamePlayUIUtility.h"
#include "Text.h"
#include "application/command/input/InputMapping.h"

class GamePlaySceneUI : public SceneUIBase
{
public:
    void Initialize() override;
    void Finalize() override;
    void Update(float deltaTime) override;
    void DrawLayer(const UILayer& layer) override;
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
    Vector2 ProjectWorldToScreen(const Vector3& worldPosition) const;

    const EnemyHPViewModel* FindScreenBossTarget() const;

private:

    float deltaTime_ = 0.0f;

    std::unique_ptr<UIManager<GameUIViewModel>> uiManager_;
    std::unique_ptr<GameUIController> gameUIController_;
	InputMapping* inputMapping_ = InputMapping::GetInstance();
    std::unique_ptr<Text> keyboardControlText_;
    std::unique_ptr<Text> controllerControlText_;
    bool isVisible_ = true;

    UIID screenBossHPGageUIID_ = kInvalidUIID;
    EnemyID screenBossEnemyID_ = 0;

    std::unordered_map<EnemyID, UIID> overHeadHPGageUIIDs_;
    UIID lockOnUIID_ = kInvalidUIID;
};

