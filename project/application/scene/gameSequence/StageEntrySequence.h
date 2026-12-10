#pragma once

#include "GamePlaySequence.h"
#include "PostEffectController.h"
#include "myMath.h"

#include <array>
#include <memory>

class CameraManager;
class DefaultCameraController;
class Object3d;
class Player;
class RailCameraController;
class Sprite;

struct StageEntryDependencies
{
	Player& player;
	CameraManager& cameraManager;
	DefaultCameraController& defaultCamera;
	RailCameraController& railCamera;
	PostEffectController& postEffects;
};

struct StageEntryConfig
{
	StageEntryConfig();

	Vector3 doorPosition{};
	Vector3 playerStartPosition{};
	Vector3 playerDoorPosition{};
	Vector3 playerDiveEndPosition{};
	Vector3 gameplayPlayerRailPosition{};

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

	std::unique_ptr<Object3d> backdrop_;
	std::unique_ptr<Object3d> light_;
	std::unique_ptr<Object3d> leftDoor_;
	std::unique_ptr<Object3d> rightDoor_;
	std::array<std::unique_ptr<Object3d>, 3> doorFrames_;
	std::unique_ptr<Sprite> whiteOverlay_;

	PostEffectHandle blurHandle_ = kInvalidPostEffectHandle;
};
