#define NOMINMAX
#include "TitleEntranceSequence.h"

#include "Camera.h"
#include "DefaultCameraController.h"
#include "Player.h"
#include "Sprite.h"

#include <algorithm>

namespace
{
	// Camera path
	const Dict::Vector3 kDefaultCameraStartPosition = { 0.0f, 15.0f, -12.0f };
	const Dict::Vector3 kDefaultCameraSidePosition = { 0.0f, 0.0f, -12.0f };
	const Dict::Vector3 kDefaultCameraFinalPosition = { 0.0f, 20.0f, 0.0f };
	const Dict::Vector3 kDefaultCameraSideRotation = { 0.0f, 0.0f, 0.0f };
	const Dict::Vector3 kDefaultCameraFinalRotation = { Dict::kPi / 2.0f, 0.0f, 0.0f };

	// Entrance timing
	const float kDefaultFallDuration = 4.0f;
	const float kDefaultCameraDelay = 1.5f;
	const float kDefaultCameraMoveDuration = 0.5f;
	const float kDefaultTitleFadeDuration = 1.5f;
	const float kDefaultOpeningFadeDuration = 0.75f;
}

TitleEntranceConfig::TitleEntranceConfig()
	: cameraStartPosition(kDefaultCameraStartPosition),
	  cameraSidePosition(kDefaultCameraSidePosition),
	  cameraFinalPosition(kDefaultCameraFinalPosition),
	  cameraSideRotation(kDefaultCameraSideRotation),
	  cameraFinalRotation(kDefaultCameraFinalRotation),
	  fallDuration(kDefaultFallDuration),
	  cameraDelay(kDefaultCameraDelay),
	  cameraMoveDuration(kDefaultCameraMoveDuration),
	  titleFadeDuration(kDefaultTitleFadeDuration),
	  openingFadeDuration(kDefaultOpeningFadeDuration)
{
}

TitleEntranceSequence::TitleEntranceSequence(
	const TitleEntranceDependencies& dependencies,
	const TitleEntranceConfig& config)
	: dependencies_(dependencies),
	  config_(config)
{
}

void TitleEntranceSequence::Start()
{
	state_ = State::PlayerFalling;
	stateTimer_ = 0.0f;
	dependencies_.player.SetTranslate(config_.playerStartPosition);
	dependencies_.player.SetTitleOpacity(0.0f);
	SetCameraTransform(config_.cameraStartPosition, config_.cameraSideRotation);
	dependencies_.titleSprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
	dependencies_.openingFadeSprite.SetColor({ 0.0f, 0.0f, 0.0f, 1.0f });
}

TitleSequenceStatus TitleEntranceSequence::Update(float deltaTime)
{
	switch (state_)
	{
	case State::PlayerFalling:
	{
		stateTimer_ += deltaTime;
		const float duration = std::max(config_.fallDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		dependencies_.player.SetTranslate(Dict::Lerp(
			config_.playerStartPosition,
			config_.playerFinalPosition,
			progress * progress));
		dependencies_.player.SetTitleOpacity(Dict::SmoothStep01(progress));
		SetCameraTransform(
			Dict::Lerp(
				config_.cameraStartPosition,
				config_.cameraSidePosition,
				progress),
			config_.cameraSideRotation);

		const float fadeDuration =
			std::max(config_.openingFadeDuration, kMinimumDuration);
		const float fadeProgress =
			std::clamp(stateTimer_ / fadeDuration, 0.0f, 1.0f);
		dependencies_.openingFadeSprite.SetColor(
			{ 0.0f, 0.0f, 0.0f, 1.0f - fadeProgress });

		if (progress >= 1.0f)
		{
			dependencies_.player.SetTranslate(config_.playerFinalPosition);
			dependencies_.player.SetTitleOpacity(1.0f);
			SetCameraTransform(
				config_.cameraSidePosition,
				config_.cameraSideRotation);
			dependencies_.openingFadeSprite.SetColor(
				{ 0.0f, 0.0f, 0.0f, 0.0f });
			stateTimer_ = 0.0f;
			state_ = State::WaitingForCamera;
		}
		break;
	}

	case State::WaitingForCamera:
		stateTimer_ += deltaTime;
		if (stateTimer_ >= std::max(config_.cameraDelay, 0.0f))
		{
			stateTimer_ = 0.0f;
			state_ = State::MovingCamera;
		}
		break;

	case State::MovingCamera:
	{
		stateTimer_ += deltaTime;
		const float duration =
			std::max(config_.cameraMoveDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		const float cameraProgress = Dict::SmoothStep01(progress);
		SetCameraTransform(
			Dict::Lerp(
				config_.cameraSidePosition,
				config_.cameraFinalPosition,
				cameraProgress),
			Dict::Lerp(
				config_.cameraSideRotation,
				config_.cameraFinalRotation,
				cameraProgress));
		if (progress >= 1.0f)
		{
			SetCameraTransform(
				config_.cameraFinalPosition,
				config_.cameraFinalRotation);
			stateTimer_ = 0.0f;
			state_ = State::FadingTitle;
		}
		break;
	}

	case State::FadingTitle:
	{
		stateTimer_ += deltaTime;
		const float duration =
			std::max(config_.titleFadeDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		dependencies_.titleSprite.SetColor(
			{ 1.0f, 1.0f, 1.0f, Dict::SmoothStep01(progress) });
		if (progress >= 1.0f)
		{
			Complete();
		}
		break;
	}

	case State::Complete:
		break;
	}

	return state_ == State::Complete
		? TitleSequenceStatus::Finished
		: TitleSequenceStatus::Running;
}

bool TitleEntranceSequence::HandleConfirm()
{
	if (state_ == State::Complete)
	{
		return false;
	}

	Complete();
	return true;
}

TitleSequenceCompletionAction
TitleEntranceSequence::GetCompletionAction() const
{
	return TitleSequenceCompletionAction::BeginExit;
}

bool TitleEntranceSequence::IsComplete() const
{
	return state_ == State::Complete;
}

void TitleEntranceSequence::DrawOverlay(bool drawTitle)
{
	if (drawTitle &&
		(state_ == State::FadingTitle || state_ == State::Complete))
	{
		dependencies_.titleSprite.Draw();
	}
	if (dependencies_.openingFadeSprite.GetColor().w > 0.0f)
	{
		dependencies_.openingFadeSprite.Draw();
	}
}

void TitleEntranceSequence::SetCameraTransform(
	const Dict::Vector3& translate,
	const Dict::Vector3& rotate)
{
	dependencies_.cameraController.GetWorldTransform()->SetTranslate(translate);
	dependencies_.cameraController.GetWorldTransform()->SetRotate(rotate);
	dependencies_.camera.SetTranslate(translate);
	dependencies_.camera.SetRotate(rotate);
}

void TitleEntranceSequence::Complete()
{
	dependencies_.player.SetTranslate(config_.playerFinalPosition);
	dependencies_.player.SetTitleOpacity(1.0f);
	SetCameraTransform(config_.cameraFinalPosition, config_.cameraFinalRotation);
	dependencies_.openingFadeSprite.SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
	dependencies_.titleSprite.SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	stateTimer_ = 0.0f;
	state_ = State::Complete;
}
