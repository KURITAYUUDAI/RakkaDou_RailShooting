#pragma once

#include "Enemy.h"
#include "EnemyState.h"
#include "AIHandler.h"
#include "Animation/AnimatedObject3d.h"

class BossEnemy final : public Enemy
{
public:
	bool GetIsBoss() const override { return true; }
	const char* GetRoleName() const override { return "Boss"; }
	const char* GetBehaviorStateName() const override { return "BossBattle"; }

	Dict::Collider* GetAttackCollider() override { return colliderAttack_.get(); }
	bool GetIsAttackColliderActive() const override { return isAttackColliderActive_; }
	EnemyBattlePhase GetBattlePhase() const override { return battlePhase_; }
	bool CanReceiveMeleeApproach() const override;

	AIHandler* GetAIHandler() { return &handler_; }
	const Dict::Vector3& GetVelocity() const { return velocity_; }
	const Dict::EulerTransform& GetRightHandTransform() const { return rightHandTransform_; }

	void SetVelocity(const Dict::Vector3& velocity) { velocity_ = velocity; }
	void SetRightHandScale(const Dict::Vector3& scale) { rightHandTransform_.scale = scale; }
	void SetRightHandRotate(const Dict::Vector3& rotate) { rightHandTransform_.rotate = rotate; }
	void SetRightHandTranslate(const Dict::Vector3& translate) { rightHandTransform_.translate = translate; }
	void SetRightHandTransform(const Dict::EulerTransform& transform) { rightHandTransform_ = transform; }
	void SetAttackColliderActive(bool isActive) { isAttackColliderActive_ = isActive; }
	void SetBattlePhase(EnemyBattlePhase phase) { battlePhase_ = phase; }

	void ChangeState(std::unique_ptr<IEnemyState> newState);
	void Move(float directionX, float directionY);
	void Decelerate();
	void Shot();
	void FireProjectile();
	void Attack();
	void Damage(int damage, const Dict::Vector3& hitPosition) override;

	void PlayAnimation(const std::string& name, bool isLoop = true);
	void SetAnimationRangeFrames(
		float startFrame, float endFrame,
		Dict::AnimationRangeMode mode = Dict::AnimationRangeMode::Hold);
	void ClearAnimationRange();
	void ReleaseAnimationRange();
	bool GetIsAnimationFinished() const;
	float GetAnimationTime() const;

protected:
	void InitializeSpecific(const EnemyCreateConfig& config) override;
	void UpdateBehavior(const float& deltaTime) override;
	void UpdateAfterTransform() override;
	void StartDefeatedSequence() override;
	void UpdateDefeatedSequence(float deltaTime) override;
	void UpdateDebugUI() override;
	void DrawBody() override;
	void DrawAdditionalDebug() override;
	void OnPlayerCollision() override;
	float GetRailFollowBlend() const override;
	Dict::Vector3 GetVisualRotationOffset() const override;

private:
	static constexpr float kDirectionEpsilon_ = 0.0001f;
	static constexpr float kDurationEpsilon_ = 0.001f;

	enum class DefeatedPhase
	{
		Recoil,
		Spinning,
	};

	void StartDamageReaction();
	void UpdateDamageReaction(float deltaTime);
	void UpdateAttackColliderFromJoint();
	float CalculateDamageRecoilAngle() const;

	AIHandler handler_;
	std::unique_ptr<IEnemyState> state_;

	Dict::Vector3 velocity_{};
	Dict::Vector3 maxSpeed_ = { 12.0f, 12.0f, 12.0f };
	float lerpFactor_ = 0.2f;
	float bulletSpeed_ = 15.0f;

	std::shared_ptr<Dict::AnimatedModelAsset> animatedModelAsset_;
	std::unique_ptr<Dict::AnimatedObject3d> animatedObject_;
	int32_t meleeSocketJointIndex_ = -1;
	Dict::EulerTransform rightHandTransform_;
	std::unique_ptr<Dict::Collider> colliderAttack_;
	bool isAttackColliderActive_ = false;
	EnemyBattlePhase battlePhase_ = EnemyBattlePhase::Ranged;

	bool isDamageReactionActive_ = false;
	float damageReactionTimer_ = 0.0f;
	static constexpr float kDamageReactionAngle_ = -Dict::pi / 6.0f;
	static constexpr float kDamageReactionImpactDuration_ = 0.12f;
	static constexpr float kDamageReactionDuration_ = 1.0f;
	static constexpr float kAnimationFrameRate_ = 24.0f;

	DefeatedPhase defeatedPhase_ = DefeatedPhase::Recoil;
	float defeatedPhaseTimer_ = 0.0f;
	Dict::Vector3 defeatedVisualRotation_{};
	float defeatedAngularSpeed_ = 0.0f;
	float defeatedRailAdvanceSpeed_ = 0.0f;
	float defeatedFogEndDistance_ = 0.0f;
	float defeatedRailStartZ_ = 0.0f;
	float defeatedRailTargetTravelDistance_ = 0.0f;
	float defeatedRailTravelDistance_ = 0.0f;
	static constexpr float kDefeatedRecoilImpactDuration_ = 0.12f;
	static constexpr float kDefeatedRecoilDuration_ = 0.5f;
	static constexpr float kDefeatedSequenceDuration_ = 2.5f;
	static constexpr float kDefeatedMaxAngularSpeed_ = Dict::pi / 1.0f;
	static constexpr float kDefeatedSpinAccelerationDuration_ = 1.0f;
	static constexpr float kDefeatedFogMargin_ = 5.0f;
	static constexpr float kDefeatedRailSearchStep_ = 1.0f;
	static constexpr float kDefeatedRailSearchLimit_ = 10000.0f;
};
