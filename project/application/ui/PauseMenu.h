#pragma once

#include <memory>

#include "Sprite.h"
#include "Text.h"
#include "application/command/input/InputMapping.h"

class PauseMenu
{
public:
	enum class Action
	{
		None,
		ContinueGame,
		ReturnToTitle,
	};

	void Initialize();
	void Finalize();
	Action Update();
	void Draw();

	void SetVisible(bool visible);
	bool IsVisible() const { return isVisible_; }

private:
	void RefreshSelection();

private:
	std::unique_ptr<Dict::Sprite> backdrop_;
	std::unique_ptr<Dict::Sprite> panel_;
	std::unique_ptr<Dict::Sprite> selection_;
	std::unique_ptr<Dict::Text> heading_;
	std::unique_ptr<Dict::Text> continueText_;
	std::unique_ptr<Dict::Text> titleText_;
	std::unique_ptr<Dict::Text> keyboardHelpText_;
	std::unique_ptr<Dict::Text> controllerHelpText_;
	InputMapping* inputMapping_ = InputMapping::GetInstance();

	bool isVisible_ = false;
	uint32_t selectedIndex_ = 0;
};
