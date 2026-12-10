#include "PauseMenu.h"

#include "WindowsAPI.h"

namespace
{
	// Menu structure
	constexpr uint32_t kContinueIndex = 0;
	constexpr uint32_t kTitleIndex = 1;
	constexpr uint32_t kMenuItemCount = 2;
	constexpr const char* kPauseFontPath = "fonts/x8y12pxTheStrongGamer.ttf";

	// Backdrop and panel layout
	const Dict::Vector4 kBackdropColor = { 0.0f, 0.0f, 0.0f, 0.68f };
	const Dict::Vector2 kPanelSize = { 520.0f, 320.0f };
	const Dict::Vector4 kPanelColor = { 0.015f, 0.015f, 0.015f, 0.94f };

	// Selection layout
	const Dict::Vector2 kSelectionPosition = { 640.0f, 344.0f };
	const float kTitleSelectionY = 419.0f;
	const Dict::Vector2 kSelectionSize = { 430.0f, 58.0f };
	const Dict::Vector4 kSelectionColor = { 0.75f, 0.75f, 0.75f, 0.28f };
	const Dict::Vector4 kSelectedTextColor = { 0.9f, 0.0f, 0.0f, 1.0f };
	const Dict::Vector4 kUnselectedTextColor = { 0.85f, 0.85f, 0.85f, 1.0f };

	// Text layout
	const uint32_t kHeadingFontSize = 44;
	const uint32_t kMenuFontSize = 32;
	const uint32_t kHelpFontSize = 18;
	const Dict::Vector2 kHeadingPosition = { 560.0f, 230.0f };
	const Dict::Vector2 kContinuePosition = { 550.0f, 326.0f };
	const Dict::Vector2 kTitlePosition = { 584.0f, 401.0f };
	const Dict::Vector2 kHelpPosition = { 470.0f, 475.0f };
	const Dict::Vector4 kHeadingColor = { 0.9f, 0.0f, 0.0f, 1.0f };
	const Dict::Vector4 kHelpColor = { 0.65f, 0.72f, 0.8f, 1.0f };
}

void PauseMenu::Initialize()
{
	backdrop_ = std::make_unique<Dict::Sprite>();
	backdrop_->Initialize("white1x1.png");
	backdrop_->SetSize({
		static_cast<float>(Dict::WindowsAPI::kClientWidth),
		static_cast<float>(Dict::WindowsAPI::kClientHeight) });
	backdrop_->SetColor(kBackdropColor);

	panel_ = std::make_unique<Dict::Sprite>();
	panel_->Initialize("white1x1.png");
	panel_->SetAnchorPoint({ 0.5f, 0.5f });
	panel_->SetPosition({
		static_cast<float>(Dict::WindowsAPI::kClientWidth) * 0.5f,
		static_cast<float>(Dict::WindowsAPI::kClientHeight) * 0.5f });
	panel_->SetSize(kPanelSize);
	panel_->SetColor(kPanelColor);

	selection_ = std::make_unique<Dict::Sprite>();
	selection_->Initialize("white1x1.png");
	selection_->SetAnchorPoint({ 0.5f, 0.5f });
	selection_->SetPosition(kSelectionPosition);
	selection_->SetSize(kSelectionSize);
	selection_->SetColor(kSelectionColor);

	heading_ = std::make_unique<Dict::Text>();
	heading_->Initialize(kPauseFontPath, kHeadingFontSize, U"PAUSE");
	heading_->SetPosition(kHeadingPosition);
	heading_->SetColor(kHeadingColor);

	continueText_ = std::make_unique<Dict::Text>();
	continueText_->Initialize(kPauseFontPath, kMenuFontSize, U"CONTINUE");
	continueText_->SetPosition(kContinuePosition);

	titleText_ = std::make_unique<Dict::Text>();
	titleText_->Initialize(kPauseFontPath, kMenuFontSize, U"TITLE");
	titleText_->SetPosition(kTitlePosition);

	keyboardHelpText_ = std::make_unique<Dict::Text>();
	keyboardHelpText_->Initialize(
		kPauseFontPath, kHelpFontSize,
		inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::MenuUp, InputDevice::Keyboard) +
		U" / " + inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::MenuDown, InputDevice::Keyboard) +
		U" : SELECT\n" + inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::Confirm, InputDevice::Keyboard) +
		U" : ENTER");
	keyboardHelpText_->SetPosition(kHelpPosition);
	keyboardHelpText_->SetColor(kHelpColor);

	controllerHelpText_ = std::make_unique<Dict::Text>();
	controllerHelpText_->Initialize(
		kPauseFontPath, kHelpFontSize,
		inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::MenuUp, InputDevice::Gamepad) +
		U" / " + inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::MenuDown, InputDevice::Gamepad) +
		U" : SELECT\n" + inputMapping_->GetBindingLabel(
			InputContext::Pause, InputAction::Confirm, InputDevice::Gamepad) +
		U" : ENTER");
	controllerHelpText_->SetPosition(kHelpPosition);
	controllerHelpText_->SetColor(kHelpColor);

	selectedIndex_ = kContinueIndex;
	isVisible_ = false;
	RefreshSelection();
}

void PauseMenu::Finalize()
{
	if (controllerHelpText_)
	{
		controllerHelpText_->Finalize();
		controllerHelpText_.reset();
	}
	if (keyboardHelpText_)
	{
		keyboardHelpText_->Finalize();
		keyboardHelpText_.reset();
	}
	if (titleText_)
	{
		titleText_->Finalize();
		titleText_.reset();
	}
	if (continueText_)
	{
		continueText_->Finalize();
		continueText_.reset();
	}
	if (heading_)
	{
		heading_->Finalize();
		heading_.reset();
	}
	if (selection_)
	{
		selection_->Finalize();
		selection_.reset();
	}
	if (panel_)
	{
		panel_->Finalize();
		panel_.reset();
	}
	if (backdrop_)
	{
		backdrop_->Finalize();
		backdrop_.reset();
	}

	isVisible_ = false;
}

PauseMenu::Action PauseMenu::Update()
{
	if (!isVisible_)
	{
		return Action::None;
	}

	if (inputMapping_->IsTriggered(InputAction::MenuUp))
	{
		selectedIndex_ = (selectedIndex_ + kMenuItemCount - 1) % kMenuItemCount;
		RefreshSelection();
	}
	else if (inputMapping_->IsTriggered(InputAction::MenuDown))
	{
		selectedIndex_ = (selectedIndex_ + 1) % kMenuItemCount;
		RefreshSelection();
	}

	backdrop_->Update();
	panel_->Update();
	selection_->Update();
	heading_->Update();
	continueText_->Update();
	titleText_->Update();
	keyboardHelpText_->Update();
	controllerHelpText_->Update();

	if (inputMapping_->IsTriggered(InputAction::Confirm))
	{
		return selectedIndex_ == kContinueIndex
			? Action::ContinueGame
			: Action::ReturnToTitle;
	}

	return Action::None;
}

void PauseMenu::Draw()
{
	if (!isVisible_)
	{
		return;
	}

	backdrop_->Draw();
	panel_->Draw();
	selection_->Draw();
	heading_->Draw();
	continueText_->Draw();
	titleText_->Draw();
	if (inputMapping_->GetActiveDevice() == InputDevice::Gamepad)
	{
		controllerHelpText_->Draw();
	} else
	{
		keyboardHelpText_->Draw();
	}
}

void PauseMenu::SetVisible(bool visible)
{
	if (visible && !isVisible_)
	{
		selectedIndex_ = kContinueIndex;
		RefreshSelection();
	}

	isVisible_ = visible;
}

void PauseMenu::RefreshSelection()
{
	const bool continueSelected = selectedIndex_ == kContinueIndex;
	selection_->SetPosition({
		kSelectionPosition.x,
		continueSelected ? kSelectionPosition.y : kTitleSelectionY });
	continueText_->SetColor(continueSelected
		? kSelectedTextColor
		: kUnselectedTextColor);
	titleText_->SetColor(!continueSelected
		? kSelectedTextColor
		: kUnselectedTextColor);
}

