#pragma once

#include "GamePlaySequence.h"
#include "PostEffectController.h"
#include "MyMath.h"

#include <array>
#include <memory>

namespace Dict { class CameraManager; }
class DefaultCameraController;
namespace Dict { class Object3d; }
class Player;
class RailCameraController;
namespace Dict { class Sprite; }

struct StageEntryDependencies
{
	Player& player;
	Dict::CameraManager& cameraManager;
	DefaultCameraController& defaultCamera;
	RailCameraController& railCamera;
	Dict::PostEffectController& postEffects;
};

struct StageEntryConfig
{
	StageEntryConfig();

	Dict::Vector3 doorPosition{};
	Dict::Vector3 playerStartPosition{};
	Dict::Vector3 playerDoorPosition{};
	Dict::Vector3 playerDiveEndPosition{};
	Dict::Vector3 gameplayPlayerRailPosition{};

	float skydivingStartHeight = 0.0f;
	float skydivingInitialSpeed = 0.0f;
	float normalRailSpeed = 0.0f;

	float blackHoldDuration = 0.0f;
	float approachDuration = 0.0f;
	float doorOpenDuration = 0.0f;
	float diveDuration = 0.0f;
	float whiteOutDuration = 0.0f;
	float whiteFadeDuration = 0.0f;

	float lookDownForwardHoldDuration = 0.0f;
	float lookDownTurnDuration = 0.0f;
	float blurMaxWidth = 0.0f;
};

class StageEntrySequence final : public GamePlaySequence
{
public:
	StageEntrySequence(
		const StageEntryDependencies& dependencies,
		const StageEntryConfig& config = {});
	~StageEntrySequence() override;

	void Start() override;
	SequenceStatus Update(float deltaTime) override;
	SequenceCompletionAction GetCompletionAction() const override;
	SequencePolicy GetPolicy() const override;

	void DrawWorld() override;
	void DrawOverlay() override;
	void DrawUI() override;

	void OnFadeInFinished() override;

private:
	static constexpr float kMinimumDuration = 0.001f;

	enum class State
	{
		WaitingForFadeIn,
		BlackHold,
		Approaching,
		OpeningDoor,
		Diving,
		WhiteOut,
		LookDown,
		Complete,
	};

	void InitializeAssets();
	void BeginLookDown();
	void UpdateLookDownCamera();
	void UpdateEntryObjects();

	void StartBlur();
	void UpdateBlur(float progress);
	void StopBlur();

private:
	StageEntryDependencies dependencies_;
	StageEntryConfig config_;

	State state_ = State::WaitingForFadeIn;
	float stateTimer_ = 0.0f;
	float doorProgress_ = 0.0f;
	float lookDownCameraTurnTimer_ = 0.0f;
	bool assetsInitialized_ = false;

	std::unique_ptr<Dict::Object3d> backdrop_;
	std::unique_ptr<Dict::Object3d> light_;
	std::unique_ptr<Dict::Object3d> leftDoor_;
	std::unique_ptr<Dict::Object3d> rightDoor_;
	std::array<std::unique_ptr<Dict::Object3d>, 3> doorFrames_;
	std::unique_ptr<Dict::Sprite> whiteOverlay_;

	Dict::PostEffectHandle blurHandle_ = Dict::kInvalidPostEffectHandle;
};
