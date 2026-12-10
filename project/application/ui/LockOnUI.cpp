#include "LockOnUI.h"

namespace
{
	// Lock-on marker layout
	const Dict::Vector2 kLockOnMarkerSize = { 200.0f, 200.0f };
	const Dict::Vector2 kLockOnMarkerAnchor = { 0.5f, 0.5f };
	const Dict::Vector4 kLockOnMarkerColor = { 1.0f, 1.0f, 0.0f, 1.0f };
}

void LockOnUI::Initialize()
{
	lockOnSprite_ = std::make_unique<Dict::Sprite>();
	lockOnSprite_->Initialize("lockOn.png");
    lockOnSprite_->SetSize(kLockOnMarkerSize);
    lockOnSprite_->SetColor(kLockOnMarkerColor);
    lockOnSprite_->SetAnchorPoint(kLockOnMarkerAnchor);
    lockOnSprite_->SetBlendMode(Dict::PSOManager::BlendMode::Add);
    lockOnSprite_->Update();
}

void LockOnUI::Update(const GameUIViewModel & viewModel, const float& deltaTime)
{
    if (!positionGetter_ || !visibilityGetter_)
    {
        return;
    }

    bool isTargetVisible = visibilityGetter_(viewModel);
    if (!isTargetVisible)
    {
        // ターゲットが見えない、または存在しない場合は表示しない
        // ※ UIBase に isVisible_ が定義されている前提（HPGageUIで使われているため）
        isVisible_ = false;
        return;
    }
    isVisible_ = true;

    // 座標の更新
    Dict::Vector2 position = positionGetter_(viewModel);
    lockOnSprite_->SetPosition(position);

    lockOnSprite_->Update();
}

void LockOnUI::Draw()
{
    if (!isVisible_)
    {
        return;
    }

    lockOnSprite_->Draw();
}

void LockOnUI::SetPositionGetter(PositionGetter getter)
{
    positionGetter_ = std::move(getter);
}

void LockOnUI::SetVisibilityGetter(VisibilityGetter getter)
{
    visibilityGetter_ = std::move(getter);
}
