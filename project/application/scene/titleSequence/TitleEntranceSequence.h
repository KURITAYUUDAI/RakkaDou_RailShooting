#pragma once

#include "TitleSequence.h"
#include "myMath.h"

namespace Dict { class Camera; }
class DefaultCameraController;
class Player;
namespace Dict { class Sprite; }

struct TitleEntranceDependencies
{
	Player& player;
	Dict::Camera& camera;
	DefaultCameraController& cameraController;
	Dict::Sprite& titleSprite;
	Dict::Sprite& openingFadeSprite;
};

struct TitleEntranceConfig
{
	TitleEntranceConfig();

	Dict::Vector3 playerStartPosition{};
	Dict::Vector3 playerFinalPosition{};
	Dict::Vector3 cameraStartPosition{};
	Dict::Vector3 cameraSidePosition{};
	Dict::Vector3 cameraFinalPosition{};
	Dict::Vector3 cameraSideRotation{};
	Dict::Vector3 cameraFinalRotation{};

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
		const Dict::Vector3& translate,
		const Dict::Vector3& rotate);
	void Complete();

private:
	TitleEntranceDependencies dependencies_;
	TitleEntranceConfig config_;
	State state_ = State::PlayerFalling;
	float stateTimer_ = 0.0f;
};
