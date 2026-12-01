#pragma once
#include "myMath.h"
#include <memory>
#include "GameSceneCommand.h"
#include "JustAvoidDarken.h"

class Player;

class IPlayerState
{
public:
	virtual ~IPlayerState() = default;

	virtual void Initialize(Player* player) = 0;
	virtual void Update(Player* player, const float& deltaTime) = 0;
	virtual void Draw(Player* player) = 0;
	virtual void Finalize(Player* player) = 0;
	virtual void FireShot(
		Player* player,
		const Vector3& bulletPosition,
		const Vector3& bulletVelocity);
};

class PlayerIdleState : public IPlayerState
{
public:
	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;

private:

	std::unique_ptr<IPlayerCommand>      moveCommand_;
	std::unique_ptr<LongPressShotCommand> shotCommand_;
	std::unique_ptr<IPlayerCommand>      avoidCommand_;
	std::unique_ptr<IPlayerCommand>      meleeAttackCommand_;
};

class PlayerMeleeAttackState : public IPlayerState
{
private:
	enum class AttackPhase
	{
		Windup,
		Attack,
		FollowUpWindow,
		FollowUpAttack,
		ComboWindow,
	};

public:
	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;

private:
	void BeginAttack(Player* player);
	void UpdateAttackDirection(Player* player);
	Vector3 GetWindupPosition() const;
	Vector3 GetAttackEndPosition() const;

	AttackPhase phase_ = AttackPhase::Windup;
	float timer_ = 0.0f;
	uint32_t comboIndex_ = 0;
	Vector3 attackDirection_{ 0.0f, 0.0f, 1.0f };

	static constexpr float kWindupDuration_ = 10.0f / 24.0f;
	static constexpr float kAttackDuration_ = 1.0f / 24.0f;

	static constexpr float kMeleeHitStart_ = 10.0f / 24.0f;
	static constexpr float kMeleeHitEnd_ = 15.0f / 24.0f;

	// 近接終了直後の0.10秒だけ射撃追撃を受け付ける。
	static constexpr float kFollowUpInputStart_ = 0.04f;
	static constexpr float kFollowUpDuration_ = 0.24f;
	static constexpr float kFollowUpAttackDuration_ = 0.08f;
	static constexpr float kComboInputDuration_ = 0.60f;
	static constexpr uint32_t kMaxComboCount_ = 3;
	static constexpr Vector3 kRestPosition_ = { 0.8f, 0.0f, 0.5f };
};

class PlayerCounterMeleeState : public IPlayerState
{
public:
	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;

private:
	Vector3 GetTargetLocalPosition(Player* player) const;

	float timer_ = 0.0f;
	Vector3 startPosition_{};
	bool isApproachFinished_ = false;

	static constexpr float kApproachDuration_ = 0.22f;
};

class PlayerShotState : public IPlayerState
{
public:
	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;

private:
	std::unique_ptr<IPlayerCommand>      moveCommand_;
	std::unique_ptr<LongPressShotCommand> shotCommand_;
	float rapidShotGraceTimer_ = 0.0f;
	bool isRapidShotActive_ = false;

	static constexpr float kShotAnimationFrameRate_ = 24.0f;
	static constexpr float kRapidShotLoopStart_ = 2.0f / kShotAnimationFrameRate_;
	static constexpr float kRapidShotLoopEnd_ = 10.0f / kShotAnimationFrameRate_;
	static constexpr float kRapidShotGraceDuration_ = 0.35f;
};

class PlayerAvoidState : public IPlayerState
{
public:

	PlayerAvoidState(const Vector2& direction) : inputDirection_(direction) {}
	
	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;

private:
	float timer_ = 0.0f;
	float justDuration_ = 0.3f;

	Vector3 avoidDirection_ = { 0.0f, 0.0f, 0.0f };
	Vector2 inputDirection_ = { 0.0f, 0.0f };
	float avoidSpeed_ = 25.0f; // 回避の速度

};

class PlayerJustAvoidState : public IPlayerState
{
public:
	PlayerJustAvoidState(
		const Vector3& direction, JustAvoidDarken* justAvoidDarken) 
		: avoidDirection_(direction), justAvoidDarken_(justAvoidDarken) {}

	void Initialize(Player* player) override;
	void Update(Player* player, const float& deltaTime) override;
	void Draw(Player* player) override;
	void Finalize(Player* player) override;
	void FireShot(
		Player* player,
		const Vector3& bulletPosition,
		const Vector3& bulletVelocity) override;

private:
	float timer_ = 0.0f;
	float duration_ = 0.5f;
	float waitDuration_ = 1.0f;

	Vector3 avoidDirection_ = { 0.0f, 0.0f, 0.0f };
	float avoidSpeed_ = 15.0f; // 回避の速度

	bool isCounter_ = false;

	std::unique_ptr<IPlayerCommand> shotCommand_;

	JustAvoidDarken* justAvoidDarken_;

	JustAvoidDarken::Setting setting
	{
		.duration = 1.0f,
		.maxIntensity = 0.55f,
		.attackRate = 0.05f,
		.returnRate = 0.05f,
		.darkColor = { 0.0f, 0.0f, 0.0f, 1.0f }
	};
};
