#pragma once
#include "MyMath.h"
#include <memory>
#include "AIHandler.h"
#include "EnemyCommand.h"
#include "EnemyUtility.h"

class BossEnemy;
class IEnemyBossBattlePhase;
class EnemyMoveToRangedPhase;
class EnemyRangedPhase;
class EnemyApproachPhase;
class EnemyCloseWaitPhase;
class EnemyCloseAttackPhase;
class EnemyRecoveryPhase;
class IEnemyAttackPhase;
class EnemyAttackApproachPhase;
class EnemyAttackHomingPhase;
class EnemyAttackStrikePhase;
class EnemyAttackAwayPhase;

class IEnemyState
{
public:
	virtual ~IEnemyState() = default;
	virtual void Initialize(BossEnemy* enemy) = 0;
	virtual void Update(BossEnemy* enemy, const float& deltaTime) = 0;
	virtual void Draw(BossEnemy* enemy) = 0;
	virtual void Finalize(BossEnemy* enemy) = 0;
};

class EnemyIdleState : public IEnemyState
{
public:
	void Initialize(BossEnemy* enemy) override;
	void Update(BossEnemy* enemy, const float& deltaTime) override;
	void Draw(BossEnemy* enemy) override;
	void Finalize(BossEnemy* enemy) override;

private:

	std::unique_ptr<IEnemyCommand> moveCommand_;
	std::unique_ptr<IEnemyCommand> shotCommand_;
	std::unique_ptr<IEnemyCommand> attackCommand_;
};

class EnemyMoveState : public IEnemyState
{
public:
	void Initialize(BossEnemy* enemy) override;
	void Update(BossEnemy* enemy, const float& deltaTime) override;
	void Draw(BossEnemy* enemy) override;
	void Finalize(BossEnemy* enemy) override;
};

class EnemyBossBattleState : public IEnemyState
{
public:
	EnemyBossBattleState();
	~EnemyBossBattleState() override;
	void Initialize(BossEnemy* enemy) override;
	void Update(BossEnemy* enemy, const float& deltaTime) override;
	void Draw(BossEnemy* enemy) override;
	void Finalize(BossEnemy* enemy) override;

private:
	friend class EnemyMoveToRangedPhase;
	friend class EnemyRangedPhase;
	friend class EnemyApproachPhase;
	friend class EnemyCloseWaitPhase;
	friend class EnemyCloseAttackPhase;
	friend class EnemyRecoveryPhase;

	void ChangePhase(BossEnemy* enemy, EnemyBattlePhase phase);
	Dict::Vector3 GetHorizontalTrackingTarget(BossEnemy* enemy) const;

	EnemyBattlePhase phase_ = EnemyBattlePhase::MoveToRanged;
	std::unique_ptr<IEnemyBossBattlePhase> phaseBehavior_;
	float timer_ = 0.0f;
	uint32_t shotCount_ = 0;
	bool shotAnimationReleased_ = false;
	bool shotIdleAnimationStarted_ = false;
	bool recoveryAnimationReleased_ = false;
	Dict::Vector3 stageStartPosition_{};
	Dict::Vector3 rangedPosition_{};
	Dict::Vector3 closePosition_{};
	Dict::Vector3 phaseStartPosition_{};
	Dict::Vector3 handStartPosition_{};
	Dict::Vector3 trackedPlayerPosition_{};

	static constexpr float kRangedDuration = 8.0f;
	static constexpr float kShotInterval = 1.0f;
	static constexpr float kMoveToRangedDuration = 0.3f;
	static constexpr float kApproachDuration = 0.3f;
	static constexpr float kCloseWaitDuration = 3.0f;
	static constexpr float kCloseAttackDuration = 1.0f;
	static constexpr float kBossAnimationFrameRate = 24.0f;
	static constexpr float kMeleeColliderEndFrame = 8.0f;
	static constexpr float kRecoveryDuration = 3.0f;
	// 接近中は攻撃中より遅く追従させ、Playerの移動に少し遅れて左右へ動かす。
	static constexpr float kApproachHomingSpeed = 4.0f;
	static constexpr float kCloseAttackHomingSpeed = 8.0f;
	static constexpr Dict::Vector3 kRangedOffset = { 0.0f, 0.0f, 20.0f };
	// 2倍サイズの腕先だけがPlayer付近へ届く距離で止まり、モデルのめり込みを防ぐ。
	static constexpr Dict::Vector3 kCloseOffset = { 0.0f, 0.0f, 6.0f };
};

class EnemyShotState : public IEnemyState
{
public:
	void Initialize(BossEnemy* enemy) override;
	void Update(BossEnemy* enemy, const float& deltaTime) override;
	void Draw(BossEnemy* enemy) override;
	void Finalize(BossEnemy* enemy) override;

private:

	float timer_ = 0.0f;
	float duration_ = 0.1f;

	std::unique_ptr<IEnemyCommand> moveCommand_;
};

class EnemyAttackState : public IEnemyState
{
private:
	enum class AttackPhase
	{
		Approach,
		Homing,
		Attack,
		Away,
		Count,
	};

public:
	EnemyAttackState();
	~EnemyAttackState() override;
	void Initialize(BossEnemy* enemy) override;
	void Update(BossEnemy* enemy, const float& deltaTime) override;
	void Draw(BossEnemy* enemy) override;
	void Finalize(BossEnemy* enemy) override;

private:
	friend class IEnemyAttackPhase;
	friend class EnemyAttackApproachPhase;
	friend class EnemyAttackHomingPhase;
	friend class EnemyAttackStrikePhase;
	friend class EnemyAttackAwayPhase;

	void ChangePhase(BossEnemy* enemy, AttackPhase phase);
	std::unique_ptr<IEnemyAttackPhase> phaseBehavior_;

	Dict::Vector3 beforePosition_ = { 0.0f, 0.0f, 0.0f };
	Dict::Vector3 approachPosition_ = { 0.0f, 0.0f, 20.0f };
	Dict::Vector3 handPosition_ = { 0.0f, 0.0f, 0.0f };
	Dict::Vector3 homingPosition_ = { 0.0f, 0.0f, 0.0f };

	float timer_ = 0.0f;
	float duration_ = 0.5f;
	std::unique_ptr<IEnemyCommand> attackCommand_;
};
