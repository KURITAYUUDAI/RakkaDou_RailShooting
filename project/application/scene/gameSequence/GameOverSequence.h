#pragma once

#include "GamePlaySequence.h"
#include "PostEffectController.h"
#include "myMath.h"

#include <memory>

class Player;
class RailCameraController;
class Text;

struct GameOverDependencies
{
	Player& player;
	RailCameraController& railCamera;
	PostEffectController& postEffects;
};

struct GameOverConfig
{
	GameOverConfig();

	float cameraZoomDistance = 0.0f;
	float cameraCoastDuration = 0.0f;
	float cameraCoastEndSpeedRate = 0.0f;

	float vignetteThreshold = 0.0f;
	float vignetteSoftness = 0.0f;
	float vignetteIntensity = 0.0f;
	float vignetteFadeDuration = 0.0f;

	float hueShift = 0.0f;
	float saturation = 0.0f;
	float value = 0.0f;
	float hsvFadeDuration = 0.0f;

	float textDuration = 0.0f;
};

class GameOverSequence final : public GamePlaySequence
{
public:
	GameOverSequence(
		const GameOverDependencies& dependencies,
		const GameOverConfig& config = {});
	~GameOverSequence() override;

	void Start() override;
	SequenceStatus Update(float deltaTime) override;
	SequenceCompletionAction GetCompletionAction() const override;
	SequencePolicy GetPolicy() const override;

	void DrawWorld() override;
	void DrawOverlay() override;
	void DrawUI() override;

private:
	static constexpr float kAngleEpsilon = 0.0001f;
	static constexpr float kMinimumDuration = 0.0001f;

	enum class State
	{
		Impact,
		Falling,
		DisplayingText,
		Complete,
	};

	void StartCameraRelease();
	void StartVignette();
	void StartHSVAdjust();
	void CancelPostEffects();
	bool HasReachedAngle(float current, float target) const;

private:
	GameOverDependencies dependencies_;
	GameOverConfig config_;

	State state_ = State::Impact;
	float textTimer_ = 0.0f;
	Vector3 cameraBaseOffset_{};
	std::unique_ptr<Text> gameOverText_;

	PostEffectHandle vignetteHandle_ = kInvalidPostEffectHandle;
	PostEffectHandle hsvHandle_ = kInvalidPostEffectHandle;
};
