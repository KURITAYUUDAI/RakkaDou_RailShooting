#pragma once
#include <memory>
#include <functional>
#include "UIBase.h"
#include "GamePlayUIUtility.h"
#include "Sprite.h"

class LockOnUI : public Dict::UIBase<GameUIViewModel>
{
public:

	using PositionGetter = std::function<Dict::Vector2(const GameUIViewModel&)>;
	using VisibilityGetter = std::function<bool(const GameUIViewModel&)>;

	void Initialize() override;
	void Update(const GameUIViewModel& viewModel, const float& deltaTime) override;
	void Draw() override;

public: // 外部入出力

	void SetPositionGetter(PositionGetter getter);
	void SetVisibilityGetter(VisibilityGetter getter);

	Dict::UILayer GetLayer() const override { return layer_; }


private:
	
	PositionGetter positionGetter_;
	VisibilityGetter visibilityGetter_;

	float hpRate_ = 1.0f;
	Dict::UILayer layer_ = Dict::UILayer::Screen;

	std::unique_ptr<Dict::Sprite> lockOnSprite_;
};

