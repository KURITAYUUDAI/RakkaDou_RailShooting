#define NOMINMAX
#include "StageEntrySequence.h"

#include "Camera.h"
#include "CameraManager.h"
#include "DefaultCameraController.h"
#include "Object3d.h"
#include "Player.h"
#include "RadialBlur.h"
#include "RailCameraController.h"
#include "Sprite.h"
#include "WindowsAPI.h"

#include <algorithm>
#include <cmath>

namespace
{
	// Entry placement
	const Dict::Vector3 kDefaultDoorPosition = { 0.0f, 3.2f, 8.0f };
	const Dict::Vector3 kDefaultPlayerStartPosition = { 0.0f, -1.7f, -7.0f };
	const Dict::Vector3 kDefaultPlayerDoorPosition = { 0.0f, 0.0f, 1.5f };
	const Dict::Vector3 kDefaultPlayerDiveEndPosition = { 0.0f, 0.0f, 10.5f };
	const Dict::Vector3 kDefaultGameplayPlayerRailPosition =
		{ 0.0f, -1.7f, -7.5f };
	const float kGameplayBattleSpaceCenterZ = 22.5f;

	// Skydiving movement
	const float kDefaultSkydivingStartHeight = 500.0f;
	const float kDefaultSkydivingInitialSpeed = 20.0f;
	const float kDefaultNormalRailSpeed = 300.0f;

	// Entry timing
	const float kDefaultBlackHoldDuration = 0.25f;
	const float kDefaultApproachDuration = 0.90f;
	const float kDefaultDoorOpenDuration = 0.65f;
	const float kDefaultDiveDuration = 0.55f;
	const float kDefaultWhiteOutDuration = 0.20f;
	const float kDefaultWhiteFadeDuration = 0.45f;
	const float kDefaultLookDownForwardHoldDuration = 0.25f;
	const float kDefaultLookDownTurnDuration = 0.75f;

	// Post effect tuning
	const float kDefaultBlurMaxWidth = 0.02f;
	const float kApproachOpacityDurationRatio = 0.35f;

	Dict::Vector3 CalculateGameplayCameraForwardOffset(
		const Dict::Vector3& playerLocalPosition)
	{
		return {
			-playerLocalPosition.x,
			-playerLocalPosition.y,
			-(kGameplayBattleSpaceCenterZ + playerLocalPosition.z),
		};
	}
}

StageEntryConfig::StageEntryConfig()
	: doorPosition(kDefaultDoorPosition),
	  playerStartPosition(kDefaultPlayerStartPosition),
	  playerDoorPosition(kDefaultPlayerDoorPosition),
	  playerDiveEndPosition(kDefaultPlayerDiveEndPosition),
	  gameplayPlayerRailPosition(kDefaultGameplayPlayerRailPosition),
	  skydivingStartHeight(kDefaultSkydivingStartHeight),
	  skydivingInitialSpeed(kDefaultSkydivingInitialSpeed),
	  normalRailSpeed(kDefaultNormalRailSpeed),
	  blackHoldDuration(kDefaultBlackHoldDuration),
	  approachDuration(kDefaultApproachDuration),
	  doorOpenDuration(kDefaultDoorOpenDuration),
	  diveDuration(kDefaultDiveDuration),
	  whiteOutDuration(kDefaultWhiteOutDuration),
	  whiteFadeDuration(kDefaultWhiteFadeDuration),
	  lookDownForwardHoldDuration(kDefaultLookDownForwardHoldDuration),
	  lookDownTurnDuration(kDefaultLookDownTurnDuration),
	  blurMaxWidth(kDefaultBlurMaxWidth)
{
}

StageEntrySequence::StageEntrySequence(
	const StageEntryDependencies& dependencies,
	const StageEntryConfig& config)
	: dependencies_(dependencies),
	  config_(config)
{
}

StageEntrySequence::~StageEntrySequence()
{
	StopBlur();
}

void StageEntrySequence::Start()
{
	InitializeAssets();

	state_ = State::WaitingForFadeIn;
	stateTimer_ = 0.0f;
	doorProgress_ = 0.0f;
	lookDownCameraTurnTimer_ = 0.0f;

	dependencies_.cameraManager.SetActiveCameraController("Default");
	dependencies_.defaultCamera.GetWorldTransform()->SetTranslate(
		config_.playerStartPosition +
		CalculateGameplayCameraForwardOffset(
			config_.gameplayPlayerRailPosition));
	dependencies_.defaultCamera.GetWorldTransform()->SetRotate(
		{ 0.0f, 0.0f, 0.0f });

	dependencies_.player.SetParent(nullptr);
	dependencies_.player.SetScale({ 1.0f, 1.0f, 1.0f });
	dependencies_.player.SetRotate({ 0.0f, 0.0f, 0.0f });
	dependencies_.player.SetTranslate(config_.playerStartPosition);
	dependencies_.player.SetTitleOpacity(0.0f);

	whiteOverlay_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
	StopBlur();
	UpdateEntryObjects();
}

SequenceStatus StageEntrySequence::Update(float deltaTime)
{
	if (state_ == State::Complete)
	{
		return SequenceStatus::Finished;
	}

	switch (state_)
	{
	case State::WaitingForFadeIn:
		break;

	case State::BlackHold:
		stateTimer_ += deltaTime;
		if (stateTimer_ >= config_.blackHoldDuration)
		{
			stateTimer_ = 0.0f;
			state_ = State::Approaching;
		}
		break;

	case State::Approaching:
	{
		stateTimer_ += deltaTime;
		const float duration = std::max(config_.approachDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		const float easedProgress = Dict::SmoothStep01(progress);
		const Dict::Vector3 playerPosition = Dict::Lerp(
			config_.playerStartPosition,
			config_.playerDoorPosition,
			easedProgress);
		dependencies_.player.SetTranslate(playerPosition);
		dependencies_.player.SetTitleOpacity(
			std::clamp(progress / kApproachOpacityDurationRatio, 0.0f, 1.0f));
		dependencies_.defaultCamera.GetWorldTransform()->SetTranslate(
			playerPosition +
			CalculateGameplayCameraForwardOffset(
				config_.gameplayPlayerRailPosition));

		if (progress >= 1.0f)
		{
			stateTimer_ = 0.0f;
			state_ = State::OpeningDoor;
		}
		break;
	}

	case State::OpeningDoor:
	{
		dependencies_.player.SetTranslate(config_.playerDoorPosition);
		dependencies_.defaultCamera.GetWorldTransform()->SetTranslate(
			config_.playerDoorPosition +
			CalculateGameplayCameraForwardOffset(
				config_.gameplayPlayerRailPosition));
		stateTimer_ += deltaTime;
		const float duration = std::max(config_.doorOpenDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		doorProgress_ = Dict::SmoothStep01(progress);
		if (progress >= 1.0f)
		{
			StartBlur();
			stateTimer_ = 0.0f;
			state_ = State::Diving;
		}
		break;
	}

	case State::Diving:
	{
		stateTimer_ += deltaTime;
		const float duration = std::max(config_.diveDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		const float easedProgress = progress * progress;
		const Dict::Vector3 playerPosition = Dict::Lerp(
			config_.playerDoorPosition,
			config_.playerDiveEndPosition,
			easedProgress);
		dependencies_.player.SetTranslate(playerPosition);
		dependencies_.defaultCamera.GetWorldTransform()->SetTranslate(
			playerPosition +
			CalculateGameplayCameraForwardOffset(
				config_.gameplayPlayerRailPosition));
		UpdateBlur(easedProgress);

		if (progress >= 1.0f)
		{
			StopBlur();
			stateTimer_ = 0.0f;
			state_ = State::WhiteOut;
		}
		break;
	}

	case State::WhiteOut:
	{
		dependencies_.player.SetTranslate(config_.playerDiveEndPosition);
		stateTimer_ += deltaTime;
		const float duration = std::max(config_.whiteOutDuration, kMinimumDuration);
		const float progress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		whiteOverlay_->SetColor(
			{ 1.0f, 1.0f, 1.0f, Dict::SmoothStep01(progress) });
		if (progress >= 1.0f)
		{
			BeginLookDown();
		}
		break;
	}

	case State::LookDown:
	{
		stateTimer_ += deltaTime;
		lookDownCameraTurnTimer_ += deltaTime;
		const float duration = std::max(config_.whiteFadeDuration, kMinimumDuration);
		const float whiteProgress = std::clamp(stateTimer_ / duration, 0.0f, 1.0f);
		whiteOverlay_->SetColor(
			{ 1.0f, 1.0f, 1.0f, 1.0f - Dict::SmoothStep01(whiteProgress) });
		break;
	}

	case State::Complete:
		break;
	}

	dependencies_.cameraManager.Update(deltaTime);
	if (state_ == State::LookDown)
	{
		dependencies_.railCamera.SetBattleSpaceParent(
			dependencies_.railCamera.GetWorldTransform());
		UpdateLookDownCamera();

		const float lookDownDuration =
			config_.lookDownForwardHoldDuration +
			config_.lookDownTurnDuration;
		if (lookDownCameraTurnTimer_ >= lookDownDuration)
		{
			state_ = State::Complete;
		}
	}

	UpdateEntryObjects();
	whiteOverlay_->Update();

	return state_ == State::Complete
		? SequenceStatus::Finished
		: SequenceStatus::Running;
}

SequenceCompletionAction StageEntrySequence::GetCompletionAction() const
{
	return SequenceCompletionAction::BeginGameplay;
}

SequencePolicy StageEntrySequence::GetPolicy() const
{
	SequencePolicy policy{};
	policy.world = state_ == State::LookDown || state_ == State::Complete
		? WorldPresentation::GameplayWorld
		: WorldPresentation::EntryRoom;
	policy.simulation = GameplaySimulation::Frozen;
	policy.stageProgression = StageProgression::Frozen;
	policy.playerControl = PlayerControl::Sequence;
	policy.playerVisibility =
		state_ == State::WaitingForFadeIn || state_ == State::BlackHold
		? PlayerVisibility::Hidden
		: PlayerVisibility::Visible;
	policy.gameplayActors = GameplayActorVisibility::Hidden;
	policy.hud = HudVisibility::Hidden;
	policy.pauseEnabled = false;
	return policy;
}

void StageEntrySequence::DrawWorld()
{
	if (state_ == State::LookDown || state_ == State::Complete)
	{
		return;
	}

	backdrop_->Draw();
	if (state_ == State::WaitingForFadeIn || state_ == State::BlackHold)
	{
		return;
	}

	light_->Draw();
	leftDoor_->Draw();
	rightDoor_->Draw();
	for (auto& frame : doorFrames_)
	{
		frame->Draw();
	}
}

void StageEntrySequence::DrawOverlay()
{
	if (whiteOverlay_ && whiteOverlay_->GetColor().w > 0.0f)
	{
		whiteOverlay_->Draw();
	}
}

void StageEntrySequence::DrawUI()
{
}

void StageEntrySequence::OnFadeInFinished()
{
	if (state_ != State::WaitingForFadeIn)
	{
		return;
	}

	stateTimer_ = 0.0f;
	state_ = State::BlackHold;
}

void StageEntrySequence::InitializeAssets()
{
	if (assetsInitialized_)
	{
		return;
	}

	const auto createBox = [](const Dict::Vector3& scale, const Dict::Vector3& translate,
		const Dict::Vector4& color)
		{
			auto object = std::make_unique<Dict::Object3d>();
			object->Initialize();
			object->SetModel("stage_entry_box");
			object->SetEnableLighting(false);
			object->SetScale(scale);
			object->SetTranslate(translate);
			object->SetColor(color);
			return object;
		};

	backdrop_ = createBox(
		{ 40.0f, 24.0f, 0.5f }, { 0.0f, 0.0f, 10.0f },
		{ 0.0f, 0.0f, 0.0f, 1.0f });
	light_ = createBox(
		{ 8.0f, 10.0f, 0.15f }, { 0.0f, 0.0f, 8.4f },
		{ 8.0f, 8.0f, 8.0f, 1.0f });
	leftDoor_ = createBox(
		{ 4.0f, 10.0f, 0.35f }, { -2.0f, 0.0f, 8.0f },
		{ 0.015f, 0.02f, 0.035f, 1.0f });
	rightDoor_ = createBox(
		{ 4.0f, 10.0f, 0.35f }, { 2.0f, 0.0f, 8.0f },
		{ 0.015f, 0.02f, 0.035f, 1.0f });

	doorFrames_[0] = createBox(
		{ 0.6f, 11.0f, 0.6f }, { -4.3f, 0.0f, 7.9f },
		{ 0.12f, 0.14f, 0.2f, 1.0f });
	doorFrames_[1] = createBox(
		{ 0.6f, 11.0f, 0.6f }, { 4.3f, 0.0f, 7.9f },
		{ 0.12f, 0.14f, 0.2f, 1.0f });
	doorFrames_[2] = createBox(
		{ 9.2f, 0.6f, 0.6f }, { 0.0f, 5.3f, 7.9f },
		{ 0.12f, 0.14f, 0.2f, 1.0f });

	whiteOverlay_ = std::make_unique<Dict::Sprite>();
	whiteOverlay_->Initialize("white1x1.png");
	whiteOverlay_->SetSize({
		static_cast<float>(Dict::WindowsAPI::kClientWidth),
		static_cast<float>(Dict::WindowsAPI::kClientHeight),
	});
	whiteOverlay_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });

	assetsInitialized_ = true;
}

void StageEntrySequence::BeginLookDown()
{
	StopBlur();

	stateTimer_ = 0.0f;
	lookDownCameraTurnTimer_ = 0.0f;
	state_ = State::LookDown;

	const float initialSpeed = std::clamp(
		config_.skydivingInitialSpeed,
		0.0f,
		config_.normalRailSpeed);
	dependencies_.railCamera.SetMovementEnabled(false);
	dependencies_.railCamera.SetVerticalStartHeight(
		config_.skydivingStartHeight);
	dependencies_.railCamera.SetMoveSpeed(initialSpeed);
	dependencies_.cameraManager.SetActiveCameraController("Rail");
	dependencies_.railCamera.SetBattleSpaceParent(
		dependencies_.railCamera.GetWorldTransform());

	dependencies_.player.SetTranslate(config_.gameplayPlayerRailPosition);
	dependencies_.player.SetRotate({ 0.0f, 0.0f, 0.0f });
	dependencies_.player.SetParent(
		dependencies_.railCamera.GetBattleWorldTransform());

	const float heightCorrection =
		config_.skydivingStartHeight -
		dependencies_.player.GetWorldPosition().y;
	dependencies_.railCamera.SetVerticalStartHeight(
		config_.skydivingStartHeight + heightCorrection);
	dependencies_.railCamera.SetBattleSpaceParent(
		dependencies_.railCamera.GetWorldTransform());
	dependencies_.player.SetParent(
		dependencies_.railCamera.GetBattleWorldTransform());

	UpdateLookDownCamera();
}

void StageEntrySequence::UpdateLookDownCamera()
{
	const Dict::Vector3 gameplayAnchor = Dict::TransformPosition(
		config_.gameplayPlayerRailPosition,
		dependencies_.railCamera.GetBattleWorldTransform()->GetWorldMatrix());
	const float turnDuration =
		std::max(config_.lookDownTurnDuration, kMinimumDuration);
	const float turnProgress = std::clamp(
		(lookDownCameraTurnTimer_ - config_.lookDownForwardHoldDuration) /
		turnDuration,
		0.0f,
		1.0f);
	const float easedProgress = Dict::SmoothStep01(turnProgress);
	const Dict::Quaternion railRotation =
		dependencies_.railCamera.GetWorldTransform()->GetRotateQuat();
	const Dict::Quaternion cameraRotation = Dict::Slerp(
		Dict::IdentityQuaternion(), railRotation, easedProgress);
	const Dict::Vector3 railCameraOffset =
		dependencies_.railCamera.GetWorldPosition() - gameplayAnchor;
	const Dict::Vector3 localCameraOffset = Dict::RotateVector(
		railCameraOffset, Dict::Inverse(railRotation));
	const Dict::Vector3 cameraOffset = Dict::RotateVector(
		localCameraOffset, cameraRotation);
	const Dict::Vector3 cameraPosition = gameplayAnchor + cameraOffset;

	Dict::Camera* mainCamera = dependencies_.cameraManager.GetMainCamera();
	mainCamera->SetTranslate(cameraPosition);
	mainCamera->SetRotateQuat(cameraRotation);
	mainCamera->Update();
	dependencies_.cameraManager.SetCameraWorldPosition(cameraPosition);
}

void StageEntrySequence::UpdateEntryObjects()
{
	constexpr float kDoorHalfWidth = 2.0f;
	const float leftHingeX = config_.doorPosition.x - 4.0f;
	const float rightHingeX = config_.doorPosition.x + 4.0f;
	const float leftAngle = -doorProgress_ * (Dict::kPi / 2.0f);
	const float rightAngle = doorProgress_ * (Dict::kPi / 2.0f);

	backdrop_->SetTranslate({
		config_.doorPosition.x,
		config_.doorPosition.y,
		config_.doorPosition.z + 2.0f,
	});
	light_->SetTranslate({
		config_.doorPosition.x,
		config_.doorPosition.y,
		config_.doorPosition.z + 0.4f,
	});
	leftDoor_->SetRotate({ 0.0f, leftAngle, 0.0f });
	leftDoor_->SetTranslate({
		leftHingeX + std::cos(leftAngle) * kDoorHalfWidth,
		config_.doorPosition.y,
		config_.doorPosition.z - std::sin(leftAngle) * kDoorHalfWidth,
	});
	rightDoor_->SetRotate({ 0.0f, rightAngle, 0.0f });
	rightDoor_->SetTranslate({
		rightHingeX - std::cos(rightAngle) * kDoorHalfWidth,
		config_.doorPosition.y,
		config_.doorPosition.z + std::sin(rightAngle) * kDoorHalfWidth,
	});
	doorFrames_[0]->SetTranslate({
		config_.doorPosition.x - 4.3f,
		config_.doorPosition.y,
		config_.doorPosition.z - 0.1f,
	});
	doorFrames_[1]->SetTranslate({
		config_.doorPosition.x + 4.3f,
		config_.doorPosition.y,
		config_.doorPosition.z - 0.1f,
	});
	doorFrames_[2]->SetTranslate({
		config_.doorPosition.x,
		config_.doorPosition.y + 5.3f,
		config_.doorPosition.z - 0.1f,
	});

	backdrop_->Update();
	light_->Update();
	leftDoor_->Update();
	rightDoor_->Update();
	for (auto& frame : doorFrames_)
	{
		frame->Update();
	}
}

void StageEntrySequence::StartBlur()
{
	if (dependencies_.postEffects.IsActive(blurHandle_))
	{
		return;
	}

	blurHandle_ = dependencies_.postEffects.Emit<RadialBlur>(
		"RadialBlur", std::nullopt, nullptr);
	dependencies_.postEffects.Edit<RadialBlur>(
		blurHandle_,
		[](RadialBlur& blur)
		{
			blur.SetCenter({ 0.5f, 0.5f });
			blur.SetBlurWidth(0.0f);
		});
}

void StageEntrySequence::UpdateBlur(float progress)
{
	if (!dependencies_.postEffects.IsActive(blurHandle_))
	{
		return;
	}

	const float blurWidth = std::max(0.0f, config_.blurMaxWidth) *
		std::clamp(progress, 0.0f, 1.0f);
	dependencies_.postEffects.Edit<RadialBlur>(
		blurHandle_,
		[blurWidth](RadialBlur& blur)
		{
			blur.SetBlurWidth(blurWidth);
		});
}

void StageEntrySequence::StopBlur()
{
	if (blurHandle_ == Dict::kInvalidPostEffectHandle)
	{
		return;
	}

	dependencies_.postEffects.Cancel(blurHandle_);
	blurHandle_ = Dict::kInvalidPostEffectHandle;
}
