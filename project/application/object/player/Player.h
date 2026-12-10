#pragma once
#include "DirectXBase.h"
#include "object3d.h"
#include "myMath.h"
#include "Model.h"
#include <memory>

#include "PlayerInputAdapter.h"
#include "PlayerState.h"
#include "collision/CollisionObserver.h"
#include "collision/Collider.h"

#include "enemy/EnemyUtility.h"
#include "enemy/IEnemyQueryProvider.h"
#include "EventBus.h"

#include "Dict_Engine/tool/effect/DissolveUtility.h"

#include "ParticleEmitter.h"
#include "JustAvoidDarken.h"
#include <unordered_set>

#include "Animation/AnimatedObject3d.h"

class IPlayerModeStrategy;
class GameplayPlayerModeStrategy;
class TitleFallingPlayerModeStrategy;
class StageEntryPlayerModeStrategy;
class StageClearPlayerModeStrategy;

class Player : public Dict::ICollisionObserver
{
public:
	enum class Mode
	{
		Gameplay,
		TitleFalling,
		StageEntry,
		StageClear,
	};

	Player();
	~Player() override;

	static constexpr Dict::Vector3 GetGameplayInitialPosition()
	{
		return { 0.0f, -1.9f, -7.5f };
	}

	void Initialize(Mode mode = Mode::Gameplay);
	void EventDispatch();
	void Update(const float& deltaTime);
	void StartGameOverSequence();
	void UpdateGameOverSequence(float deltaTime);


	void Draw();
	void Finalize();

	void ChangeState(std::unique_ptr<IPlayerState> newState);

	void OnCollision(
		Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact) override;

	void Damage(int damage);

	void UpdateLockOn();              // 選択済みのロックオン対象が有効か確認する
	void ClearLockOn() { lockOnEnemyID_ = 0; }
	EnemyID GetLockOnEnemyID() const { return lockOnEnemyID_; } // 追加

public:	// Command

	void MoveHorizontal(const float& directionX, const float& directionY);
	void Decelerate();
	void LockOn();
	void Shot();
	void ChargedShot();
	void MeleeFollowUpAttack();
	void StartChargeEffect();
	void UpdateChargeEffect(float deltaTime);
	void StopChargeEffect();
	void MeleeAttack();
	void CounterMeleeAttack();
	void EndMeleeAttack();
	void Avoid(const Dict::Vector2& direction);
	void JustAvoid(const Dict::Vector3& avoidDirection);
	void StopJustAvoid(const float& returnRate);

	void PlayDefaultAnimation();
	void PlayMeleeAnimation();
	void PlayShotAnimation();
	void PlayAvoidAnimation(bool isLeft);

public: // Command対応

	void MoveAvoid(const Dict::Vector3& direction, float speed);
	void SetTargetRoll(const Dict::Vector3& rollRadian);
	void MoveJustAvoid(const Dict::Vector3& direction, float speed);

public:	//外部入出力

	IInputHandler* GetInputHandler() { return inputAdapter_.GetHandler(); }
	
	const Dict::Vector3& GetScale() const { return transform_.scale; }
	const Dict::Vector3& GetRotate() const { return transform_.rotate; }
	const Dict::Vector3& GetTranslate() const { return transform_.translate; }
	Dict::Vector3& GetLocalPositionReference() { return transform_.translate; }
	const Dict::EulerTransform& GetTransform() const { return transform_; }
	const Dict::Vector3& GetVelocity() const { return velocity_; }

	const Dict::Vector3 GetWorldPosition() const;
	const Dict::Vector3 GetWorldRotate() const;
	const Dict::Matrix4x4& GetWorldMatrix() const { return object3d_->GetWorldTransform()->GetWorldMatrix(); }

	Dict::Collider* GetCollider() { return collider_.get(); }
	Dict::Collider* GetAttackCollider() { return colliderAttack_.get(); }
	bool GetIsAttackColliderActive() const { return isAttackColliderActive_; }
	bool TryGetNearestEnemyTarget(EnemyTargetInfo& outTarget) const;
	bool CanApproachNearestEnemy() const;
	Dict::WorldTransform* GetParentWorldTransform() const { return parentTransform_; }

	// HP
	const int& GetHitPoint() const { return hitPoint_; }
	const int& GetMaxHitPoint() const { return kMaxHitPoint; }
	// デスフラグ
	bool GetIsDead() const { return isDead_; }
	bool IsGameOverSequenceActive() const { return isGameOverSequenceActive_; }
	// システム的な削除許可フラグ
	bool GetIsRemove() const { return isRemove_; }
	bool IsGameOverFalling() const { return isGameOverFalling_; }
	float GetGameOverRecoilAngle() const { return gameOverRecoilAngle_; }
	float GetGameOverImpactAngle() const { return kGameOverImpactAngle_; }
	float GetGameOverCameraReleaseAngle() const
	{
		return kGameOverDecelerationAngle_;
	}

	const float& GetThreshold() { return dissolveParams_.threshold; }
	const Dict::Vector4& GetEdgeColor() { return dissolveParams_.edgeColor; }

	const bool GetJustAvoidAccept() { return justAvoidAccept_; }

	float GetAnimationTime() const { return object3d_->GetAnimationPlayer().GetCurrentTime(); }
	void SetAnimationTime(float time) { object3d_->SetAnimationTime(time); }

	float GetAnimationDuration() const  
	{  
		const Dict::Animation* animation = object3d_->GetAnimationPlayer().GetCurrentAnimation();
		return animation ? animation->duration : 0.0f;
	}

	bool GetIsAnimationFinished() const { return object3d_->GetAnimationPlayer().GetIsFinished(); }

	void SetScale(const Dict::Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Dict::Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Dict::Vector3& translate) { transform_.translate = translate; }
	void SetTransform(const Dict::EulerTransform& transform) { transform_ = transform; }
	void SetVelocity(const Dict::Vector3& velocity) { velocity_ = velocity; }

	void SetEnvironmentTextureIndex(const uint32_t& srvIndex){ environmentTextureIndex_ = srvIndex; }
	void SetEventBus(Dict::EventBus* eventBus) { eventBus_ = eventBus; }
	void SetEnemyQueryProvider(const IEnemyQueryProvider* provider)
	{
		enemyQueryProvider_ = provider;
	}

	void SetParent(Dict::WorldTransform* worldTransform);

	void SetIsHPChanged(const int isHPChanged){ isHPChanged_ = isHPChanged; }


	void SetThreshold(const float threshold) { dissolveParams_.threshold = threshold; }
	void SetEdgeColor(const Dict::Vector4& edgeColor) { dissolveParams_.edgeColor = edgeColor; }

	void SetAvoidDirection(const Dict::Vector3& avoidDirection){ avoidDirection_ = avoidDirection; }
	void SetJustAvoidAccept(const bool justAvoidAccept) { justAvoidAccept_ = justAvoidAccept; }
	void SetAttackColliderActive(bool active);
	void SetAttackColliderDamage(int damage) { colliderAttack_->SetDamage(damage); }
	void ResetMeleeAttackDamage() { SetAttackColliderDamage(kMeleeDamage_); }
	void SetMeleeAttackDirection(const Dict::Vector3& direction) { meleeAttackDirection_ = direction; }
	void SetMeleeHandVisible(bool visible) { isMeleeHandVisible_ = visible; }
	void SetMeleeHandTranslate(const Dict::Vector3& translate) { meleeHandTransform_.translate = translate; }
	void SetTitleOpacity(float opacity);
	void FinishStageEntry();
	void StartStageClearSequence();

private:
	static constexpr float kDurationEpsilon_ = 0.001f;
	static constexpr float kDirectionEpsilon_ = 0.0001f;
	static constexpr float kTimeEpsilon_ = 0.000001f;

	friend class IPlayerState;
	friend class PlayerShotState;
	friend class PlayerJustAvoidState;
	friend class IPlayerModeStrategy;
	friend class GameplayPlayerModeStrategy;
	friend class TitleFallingPlayerModeStrategy;
	friend class StageEntryPlayerModeStrategy;
	friend class StageClearPlayerModeStrategy;

	Dict::Vector3 CalculateShotDirection();
	void UpdateParentWorldVelocity(float deltaTime);
	void UpdateMeleeFollowUpEffect(float deltaTime);
	void EmitBulletParryEffect(const Dict::Vector3& worldPosition);
	void UpdatePresentationObjects();
	void ApplyPresentationOpacity(float opacity);
	void CompleteStageEntryTransition();
	void PrepareStageClearTransition();
	void FireStandardShot(
		const Dict::Vector3& bulletPosition, const Dict::Vector3& bulletVelocity);
	void FireStandardShotWithoutStateChange();
	void FireCounterShot(
		const Dict::Vector3& bulletPosition, const Dict::Vector3& bulletVelocity);
	void SyncParticleParent();
	float CalculateDamageRecoilAngle() const;
	bool TryGetEnemyTarget(EnemyID id, EnemyTargetInfo& outTarget) const;

	// 入力ハンドル
	PlayerInputAdapter inputAdapter_;

	// 現在の状態
	std::unique_ptr<IPlayerState> state_;

	// イベント
	Dict::EventBus* eventBus_ = nullptr;
	const IEnemyQueryProvider* enemyQueryProvider_ = nullptr;

	
	float deltaTime_ = 0.0f;

	std::string psoName_ = "LightingDissolve";
	Dict::PSOManager::BlendMode blendMode_ = Dict::PSOManager::BlendMode::Normal;
	Dict::PSOManager::FillMode fillMode_ = Dict::PSOManager::FillMode::kSolid;

	std::shared_ptr<const Dict::AnimatedModelAsset> animatedModelAsset_;
	std::unique_ptr<Dict::AnimatedObject3d> object3d_;
	std::unique_ptr<Dict::Object3d> objectMeleeHand_;
	std::unique_ptr<Dict::Object3d> objectLeftHand_;
	std::unique_ptr<Dict::Object3d> objectChargeRing_;
	std::unique_ptr<Dict::Object3d> objectMeleeFollowUpEffect_;

	Dict::EulerTransform meleeHandTransform_{};
	Dict::EulerTransform leftHandTransform_{};
	Dict::EulerTransform chargeRingTransform_{};
	Dict::EulerTransform meleeFollowUpEffectTransform_{};
	bool isMeleeHandVisible_ = false;
	std::unique_ptr<IPlayerModeStrategy> modeStrategy_;
	bool isMeleeFollowUpEffectActive_ = false;
	float meleeFollowUpEffectTimer_ = 0.0f;
	static constexpr float kMeleeFollowUpEffectDuration_ = 0.18f;
	static constexpr Dict::Vector3 kMeleeFollowUpEffectLocalPosition_ =
		{ -1.0f, 0.2f, 1.5f };

	

	std::unique_ptr<Dict::Collider> collider_;
	std::unique_ptr<Dict::Collider> colliderAttack_;
	bool isAttackColliderActive_ = false;
	static constexpr int kMeleeDamage_ = 5;
	static constexpr int kMeleeFollowUpDamage_ = 3;
	Dict::Vector3 meleeAttackDirection_{ 0.0f, 0.0f, 1.0f };
	std::unordered_set<Dict::ICollisionObserver*> meleeHitEnemies_;

	Dict::EulerTransform transform_;

	Dict::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
	Dict::Vector3 maxSpeed_ = { 12.0f, 12.0f, 12.0f }; // スティック全倒し時の最高速度
	float lerpFactor_ = 0.2f;                  // 追従の滑らかさ（0〜1）
	Dict::Vector3 targetRoll_ = {0.0f, 0.0f, 0.0f};                   // 目標のロール角Z（回転の傾き）

	// 環境テクスチャのsrvIndex
	uint32_t environmentTextureIndex_ = 0;

	bool isDraw_ = true;

	float bulletSpeed_ = 300.0f;

	// HP
	int hitPoint_;
	// 最大HP
	static inline const int kMaxHitPoint = 50;

	float damageTimer_ = 0.0f;
	const float kDamageInvincible_ = 1.0f;
	static constexpr float kDamageRecoilAngle_ = -Dict::pi / 6.0f;
	static constexpr float kDamageRecoilImpactDuration_ = 0.12f;

	// デスフラグ
	bool isDead_ = false;
	bool isGameOverSequenceActive_ = false;
	// システム的な削除許可フラグ
	bool isRemove_ = false;
	bool isGameOverFalling_ = false;
	float gameOverSequenceTimer_ = 0.0f;
	enum class GameOverRecoilPhase
	{
		Impact,
		Deceleration,
		Gravity,
	};
	GameOverRecoilPhase gameOverRecoilPhase_ = GameOverRecoilPhase::Impact;
	float gameOverRecoilTimer_ = 0.0f;
	float gameOverRecoilStartRotationX_ = 0.0f;
	float gameOverRecoilAngle_ = 0.0f;
	const float kGameOverImpactAngle_ = -Dict::pi / 3.0f;
	const float kGameOverDecelerationAngle_ = -2.0f * Dict::pi / 3.0f;
	const float kGameOverGravityAngle_ = -Dict::pi;
	const float kGameOverImpactDuration_ = 0.12f;
	const float kGameOverDecelerationDuration_ = 0.55f;
	const float kGameOverGravityDuration_ = 0.9f;
	const float kGameOverFallDuration_ = 3.0f;

	

	bool isHPChanged_ = false;

	bool isLockOnHeld_ = false;
	EnemyID lockOnEnemyID_ = 0;

	Dict::DissolveParams dissolveParams_;

	Dict::Vector3 avoidDirection_ = {};
	bool justAvoidAccept_ = false;

	std::unique_ptr<Dict::ParticleEmitter> justAvoidEmitter_;
	Dict::ParticleParentHandle particleParentHandle_{};
	Dict::ParticleParentHandle effectSpaceParticleParentHandle_{};
	bool isChargeEffectActive_ = false;


	std::unique_ptr<JustAvoidDarken> justAvoidDarken_;
	Dict::WorldTransform* parentTransform_ = nullptr;
	Dict::Matrix4x4 previousParentWorldMatrix_{};
	Dict::Vector3 parentWorldVelocity_{};
	bool hasParentWorldMatrixSample_ = false;
};
