#pragma once

#include "TitleSequence.h"
#include "myMath.h"

class Camera;
class DefaultCameraController;
class Player;
class Sprite;

struct TitleEntranceDependencies
{
	Player& player;
	Camera& camera;
	DefaultCameraController& cameraController;
	Sprite& titleSprite;
	Sprite& openingFadeSprite;
};

struct TitleEntranceConfig
{
	TitleEntranceConfig();

	Vector3 playerStartPosition{};
	Vector3 playerFinalPosition{};
	Vector3 cameraStartPosition{};
	Vector3 cameraSidePosition{};
	Vector3 cameraFinalPosition{};
	Vector3 cameraSideRotation{};
	Vector3 cameraFinalRotation{};

	float fallDuration = 0.0f;
	float cameraDelay = 0.0f;
	float cameraMoveDuration = 0.0f;
	float titleFadeDuration = 0.0f;
	float openingFadeDuration = 0.0f;
};

class TitleEntranceSequence final : public TitleSequence
{
public:
	TitleEntranceSequence(
		const TitleEntranceDependencies& dependencies,
		const TitleEntranceConfig& config = {});

	void Start() override;
	TitleSequenceStatus Update(float deltaTime) override;
	bool HandleConfirm() override;
	TitleSequenceCompletionAction GetCompletionAction() const override;
	void DrawOverlay(bool drawTitle) override;
	bool IsComplete() const;
	TitleEntranceConfig& GetConfig() { return config_; }
	const TitleEntranceConfig& GetConfig() const { return config_; }

private:
	static constexpr float kMinimumDuration = 0.001f;

	enum class State
	{
		PlayerFalling,
		WaitingForCamera,
		MovingCamera,
		FadingTitle,
		Complete,
	};

	void SetCameraTransform(
		const Vector3& translate,
		const Vector3& rotate);
	void Complete();

private:
	TitleEntranceDependencies dependencies_;
	TitleEntranceConfig config_;
	State state_ = State::PlayerFalling;
	float stateTimer_ = 0.0f;
};
