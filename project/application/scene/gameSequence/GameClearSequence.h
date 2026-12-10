#pragma once

#include "GamePlaySequence.h"
#include "PostEffectController.h"
#include "MyMath.h"

#include <memory>

namespace Dict { class ParticleEmitter; }
class Player;
namespace Dict { class Text; }

struct GameClearDependencies
{
	Player& player;
	Dict::PostEffectController& postEffects;
};

struct GameClearConfig
{
	GameClearConfig();

	Dict::Vector3 playerTargetPosition{};
	float repositionDuration = 0.0f;
	float textDuration = 0.0f;
	float diveDuration = 0.0f;
	float diveDistance = 0.0f;
	float transitionDelay = 0.0f;
	float blurMaxWidth = 0.0f;
};

class GameClearSequence final : public GamePlaySequence
{
public:
	GameClearSequence(
		const GameClearDependencies& dependencies,
		const GameClearConfig& config = {});
	~GameClearSequence() override;

	void Start() override;
	SequenceStatus Update(float deltaTime) override;
	SequenceCompletionAction GetCompletionAction() const override;
	SequencePolicy GetPolicy() const override;

	void DrawWorld() override;
	void DrawOverlay() override;
	void DrawUI() override;

private:
	static constexpr float kMinimumDuration = 0.001f;

	enum class State
	{
		RepositioningPlayer,
		DisplayingText,
		Diving,
		WaitingForTransition,
		Complete,
	};

	void InitializeAssets();
	void StartDive();
	void StartBlur();
	void UpdateBlur(float progress);
	void StopBlur();

private:
	GameClearDependencies dependencies_;
	GameClearConfig config_;

	State state_ = State::RepositioningPlayer;
	float stateTimer_ = 0.0f;
	Dict::Vector3 playerStartPosition_{};
	Dict::Vector3 diveStartPosition_{};
	std::unique_ptr<Dict::Text> clearText_;
	std::unique_ptr<Dict::ParticleEmitter> shockwaveEmitter_;
	Dict::PostEffectHandle blurHandle_ = Dict::kInvalidPostEffectHandle;
};
