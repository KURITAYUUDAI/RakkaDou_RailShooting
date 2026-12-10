#include "HPGageUI.h"

#include <array>
#include <cassert>

namespace
{
	enum class FillAxis
	{
		Horizontal,
		Vertical,
	};

	struct HPGageDirectionSetting
	{
		Dict::Vector2 anchor;
		FillAxis fillAxis;
	};

	constexpr std::array<HPGageDirectionSetting,
		static_cast<std::size_t>(HPGageDirection::Count)> kDirectionSettings = {{
		{ { 0.0f, 0.0f }, FillAxis::Horizontal },
		{ { 1.0f, 0.0f }, FillAxis::Horizontal },
		{ { 0.0f, 0.0f }, FillAxis::Vertical },
		{ { 0.0f, 1.0f }, FillAxis::Vertical },
	}};

	const HPGageDirectionSetting& GetDirectionSetting(HPGageDirection direction)
	{
		const std::size_t index = static_cast<std::size_t>(direction);
		if (index >= kDirectionSettings.size())
		{
			assert(false && "Invalid HPGageDirection");
			return kDirectionSettings[
				static_cast<std::size_t>(HPGageDirection::LeftToRight)];
		}
		return kDirectionSettings[index];
	}
}
#include "ImGuiManager.h"

void HPGageUI::Initialize()
{
	/*backSprite_ = std::make_unique<Sprite>();
	backSprite_->Initialize("white1x1.png");
	backSprite_->SetPosition({32, 32});
	backSprite_->SetSize({300, 32});
	backSprite_->SetColor({0.8f, 0.8f, 0.8f, 1.0f});;
	fillSprite_ = std::make_unique<Sprite>();
	fillSprite_->Initialize("white1x1.png");
	fillSprite_->SetPosition({ 32, 32 });
	fillSprite_->SetSize({ 300.0f, 32.0f });
	fillSprite_->SetColor({ 0.0f, 1.0f, 1.0f, 1.0f });*/

	backSprite_ = std::make_unique<Dict::Sprite>();
	backSprite_->Initialize(config_.backTexturePath);

	fillSprite_ = std::make_unique<Dict::Sprite>();
	fillSprite_->Initialize(config_.fillTexturePath);

	ApplySprites();

	hpRate_ = 1.0f;
}

void HPGageUI::Update(const GameUIViewModel & viewModel, const float& deltaTime)
{
	if (!hpGetter_)
	{
		return;
	}

#ifdef _DEBUG
	//ImGui::Begin("HPGageUI Setting");

	//int playerHP = viewModel.playerHitPoint.currentHitPoint;
	//ImGui::InputInt("playerHp", &playerHP, 0, 0, ImGuiInputTextFlags_ReadOnly);
	//ImGui::InputFloat("hpRate", &hpRate_);

	//ImGui::End();
#endif

	const HPViewModel& hp = hpGetter_(viewModel);

	if (hp.maxHitPoint <= 0)
	{
		hpRate_ = 0.0f;
	} else
	{
		hpRate_ =
			static_cast<float>(hp.currentHitPoint) /
			static_cast<float>(hp.maxHitPoint);
	}
	if (positionGetter_)
	{
		Dict::Vector2 position = positionGetter_(viewModel);
		config_.backPos = position;
		config_.fillPos = position;
		backSprite_->SetPosition(position);
		fillSprite_->SetPosition(position);
	#ifdef _DEBUG

		ImGui::Begin("enemyHPGage");
		ImGui::InputFloat2("hpGagePosition", &position.x);
		ImGui::End();
	#endif
	}


	hpRate_ = std::clamp(hpRate_, 0.0f, 1.0f);

	UpdateFillSprite();

	

	backSprite_->Update();
	fillSprite_->Update();
}

void HPGageUI::Draw()
{
	if (!isVisible_)
	{
		return;
	}

	backSprite_->Draw();
	fillSprite_->Draw();
}

void HPGageUI::SetConfig(const HPGageUIConfig& config)
{
	config_ = config;

	if (backSprite_ && fillSprite_)
	{
		ApplySprites();
	}
}

void HPGageUI::SetHPGetter(HPGetter getter)
{
	hpGetter_ = std::move(getter);
}

void HPGageUI::SetPositionGetter(PositionGetter getter)
{
	positionGetter_ = std::move(getter);
}

void HPGageUI::ApplySprites()
{
	/*backSprite_->SetTexture(config_.backTexturePath);*/
	backSprite_->SetPosition(config_.backPos);
	backSprite_->SetSize(config_.backSize);
	backSprite_->SetColor(config_.backColor);

	/*fillSprite_->SetTexture(config_.fillTexturePath);*/
	fillSprite_->SetColor(config_.fillColor);

	ApplyDirectionAnchor();
	UpdateFillSprite();

	backSprite_->Update();
	fillSprite_->Update();
}

void HPGageUI::ApplyDirectionAnchor()
{
	const HPGageDirectionSetting& setting =
		GetDirectionSetting(config_.direction);

	backSprite_->SetAnchorPoint(setting.anchor);
	fillSprite_->SetAnchorPoint(setting.anchor);
	fillSprite_->SetPosition(config_.fillPos);
}

void HPGageUI::UpdateFillSprite()
{
	Dict::Vector2 size = config_.fillSize;
	const HPGageDirectionSetting& setting =
		GetDirectionSetting(config_.direction);

	if (setting.fillAxis == FillAxis::Horizontal)
	{
		size.x *= hpRate_;
	}
	else
	{
		size.y *= hpRate_;
	}

	fillSprite_->SetSize(size);
}
