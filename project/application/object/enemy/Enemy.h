#pragma once
#include "DirectXBase.h"
#include "object3d.h"
#include "myMath.h"
#include "Model.h"
#include <memory>

#include "collision/CollisionObserver.h"
#include "collision/Collider.h"

#include "ParticleEmitter.h"

#include "EventBus.h"

#include "GamePlayUIUtility.h"

#include "Dict_Engine/tool/effect/DissolveUtility.h"
#include "EnemyUtility.h"
#include "EnemyUpdateContext.h"

class CaveRailPath;

struct EnemyRailFollowContext
{
	const CaveRailPath* path = nullptr;
	float viewerDistance = 0.0f;
	Dict::Vector3 pathWorldOffset{};
};

struct EnemyCreateConfig
{
	EnemyCreateConfig();

	EnemyType type = EnemyType::Boss;
	Dict::Vector3 scale{};
	Dict::Vector3 position{};
	Dict::Vector4 color{};
	int hitPoint = 0;
	float colliderRadius = 0.0f;
	float spawnFogMargin = 0.0f;
	float spawnApproachSpeed = 0.0f;
	float spawnSettleDuration = 0.0f;
	float forwardSpeed = 0.0f;
	float escapeHorizontalSpeed = 0.0f;
	float despawnHorizontalX = 0.0f;
	float fadeNearDistance = 0.0f;
	float fadeFarDistance = 0.0f;
	float minimumAlpha = 0.0f;
	SmallEnemyRole role = SmallEnemyRole::Basic;
	float shotInterval = 0.0f;
	float burstShotInterval = 0.0f;
	float bulletSpeed = 0.0f;
	float chargeDuration = 0.0f;
	float chargeSpeed = 0.0f;
	float rushDuration = 0.0f;
	float maxRushDistance = 0.0f;
	float approachDelay = 0.0f;
	float approachDuration = 0.0f;
	float approachStepDistance = 0.0f;
	float nearDuration = 0.0f;
	float escapeSpeed = 0.0f;
	float farLineZ = 0.0f;
	float nearLineZ = 0.0f;
	float despawnLineZ = 0.0f;
	int contactDamage = 0;
};

class Enemy : public Dict::ICollisionObserver
{
public:
	virtual ~Enemy() { Finalize(); }

	void Initialize(const EnemyCreateConfig& config = {});
	void EventDispatch();
	void Update(const float& deltaTime, const EnemyUpdateContext& context);


	void Draw();
	void Finalize();

	void OnCollision(
		Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact) override;
	virtual void Damage(int damage, const Dict::Vector3& hitPosition);

public: // Command対応

	/*void MoveAvoid(const Vector3 direction, float speed);
	void SetTargetRoll(const Vector3 rollRadian);*/

public:	//外部入出力

// Getter

	const float& GetDeltaTime() const { return deltaTime_; }

	// transform設定
	const Dict::Vector3& GetScale() const { return transform_.scale; }
	const Dict::Vector3& GetRotate() const { return transform_.rotate; }
	const Dict::Vector3& GetTranslate() const { return transform_.translate; }
	Dict::Vector3& GetLocalPositionReference() { return transform_.translate; }
	const Dict::EulerTransform& GetTransform() const { return transform_; }
	const Dict::Vector3& GetWorldVelocity() const { return worldVelocity_; }

	const Dict::Vector3 GetWorldPosition() const;
	const Dict::Vector3 GetWorldRotate() const;

	// Collider設定
	Dict::Collider* GetCollider() { return collider_.get(); }
	virtual Dict::Collider* GetAttackCollider() { return nullptr; }
	virtual bool GetIsAttackColliderActive() const { return false; }
	virtual EnemyBattlePhase GetBattlePhase() const { return EnemyBattlePhase::Ranged; }
	virtual bool CanReceiveMeleeApproach() const { return true; }
	EnemyType GetEnemyType() const { return enemyType_; }
	virtual bool GetIsBoss() const { return false; }
	virtual const char* GetRoleName() const { return "Enemy"; }
	virtual const char* GetBehaviorStateName() const { return "Common"; }

	// HP
	const int& GetHitPoint() const { return hitPoint_; }
	int GetMaxHitPoint() const { return maxHitPoint_; }
	const Dict::Vector3& GetSpawnPosition() const { return basePosition_; }
	// デスフラグ
	bool GetIsDead() const { return isDead_; }
	// システム的な削除許可フラグ
	bool GetIsRemove() const { return isRemove_; }

	// HPゲージUI設定
	EnemyID GetEnemyID() const { return enemyID_; }
	EnemyHPGageDisplayType GetHPGageDisplayType() const { return hpGageDisplayType_; }
	int GetScreenBossPriority() const { return screenBossPriority_; }
	
	// Dissolve設定
	const float& GetThreshold() { return dissolveParams_.threshold; }
	const Dict::Vector4& GetEdgeColor() { return dissolveParams_.edgeColor; }

	const Dict::Vector3& GetPlayerWorldPosition() const { return playerWorldPosition_; }
	Dict::Vector3 GetPlayerLocalPosition() const;

// Setter

	// transform設定
	void SetScale(const Dict::Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Dict::Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Dict::Vector3& translate) { transform_.translate = translate; }
	void SetTransform(const Dict::EulerTransform& transform) { transform_ = transform; }
	void SetParent(Dict::WorldTransform* worldTransform);
	void SetRailFollowContext(const EnemyRailFollowContext& context)
	{
		railFollowContext_ = context;
	}
	void SetContinuousRailFollowEnabled(bool enabled)
	{
		continuousRailFollowEnabled_ = enabled;
	}

	// 描画設定
	void SetEnvironmentTextureIndex(const uint32_t& srvIndex){ environmentTextureIndex_ = srvIndex; }
	// イベント設定
	void SetEventBus(Dict::EventBus* eventBus) { eventBus_ = eventBus; }

	// その他変数設定
	void SetIsHPChanged(const int isHPChanged){ isHPChanged_ = isHPChanged; }
	void SetAttackChargeProgress(float progress);
	float GetAttackChargeProgress() const { return attackChargeProgress_; }

	// HPゲージUI設定
	void SetEnemyID(EnemyID id) { enemyID_ = id; }
	void SetHPGageDisplayType(EnemyHPGageDisplayType type) { hpGageDisplayType_ = type; }
	void SetScreenBossPriority(int priority) { screenBossPriority_ = priority; }

	// Dissolve設定
	void SetThreshold(const float threshold) { dissolveParams_.threshold = threshold; }
	void SetEdgeColor(const Dict::Vector4& edgeColor) { dissolveParams_.edgeColor = edgeColor; }

protected:
	virtual void InitializeSpecific(const EnemyCreateConfig& config);
	virtual void UpdateBehavior(const float& deltaTime);
	virtual void UpdateAfterTransform();
	virtual void StartDefeatedSequence();
	virtual void UpdateDefeatedSequence(float deltaTime);
	virtual void UpdateDebugUI();
	virtual void DrawBody();
	virtual void DrawAdditional();
	virtual void DrawAdditionalDebug();
	virtual void OnPlayerCollision();
	virtual float GetRailFollowBlend() const { return 0.0f; }
	virtual Dict::Vector3 GetVisualRotationOffset() const { return {}; }
	bool IsContinuousRailFollowEnabled() const
	{
		return continuousRailFollowEnabled_;
	}

	Dict::Object3d* GetObject3d() { return object3d_.get(); }
	const Dict::WorldTransform* GetParentWorldTransform() const
	{
		return object3d_->GetWorldTransform()->GetParent();
	}
	void UpdateCameraFade();
	void ApplyVisualColor(float alphaScale = 1.0f);
	bool TryGetRailWorldPositionAtLogicalZ(
		float logicalZ, Dict::Vector3& worldPosition) const;
	template<class EventType>
	void PublishEvent(const EventType& event)
	{
		if (eventBus_)
		{
			eventBus_->Publish(event);
		}
	}
	bool IsDeathEffectActive() const { return isDeathEffectActive_; }
	float GetDeathEffectProgress() const;
	void FinishDefeatedSequenceAndRemove();
	void MarkForRemoval()
	{
		isDead_ = true;
		isRemove_ = true;
	}
	void SetBodyCollisionDamage(int damage) { collider_->SetDamage(damage); }

private:
	static constexpr float kDirectionEpsilon_ = 0.0001f;
	static constexpr float kTimeEpsilon_ = 0.000001f;

	void UpdateObjectTransform();
	bool BuildRailFollowLocalMatrix(Dict::Matrix4x4& localMatrix);
	void SpawnHitCircle(const Dict::Vector3& localHitPosition);
	void BeginDeathEffect();

	EnemyID enemyID_ = 0;

	EnemyHPGageDisplayType hpGageDisplayType_ =
		EnemyHPGageDisplayType::None;

	int screenBossPriority_ = 0;

	// イベント
	Dict::EventBus* eventBus_ = nullptr;

	float deltaTime_ = 0.0f;

	std::string psoName_ = "LightingDissolve";
	Dict::PSOManager::BlendMode blendMode_ = Dict::PSOManager::BlendMode::Normal;
	Dict::PSOManager::FillMode fillMode_ = Dict::PSOManager::FillMode::kSolid;

	std::unique_ptr<Dict::Object3d> object3d_;
	std::unique_ptr<Dict::Collider> collider_;

	Dict::EulerTransform transform_;

	Dict::Vector3 worldVelocity_ = { 0.0f, 0.0f, 0.0f };
	bool hasWorldVelocitySample_ = false;

	// 環境テクスチャのsrvIndex
	uint32_t environmentTextureIndex_ = 0;

	bool isDraw_ = true;
	EnemyType enemyType_ = EnemyType::Boss;
	Dict::Vector3 basePosition_{};
	Dict::Vector4 baseColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	float fadeNearDistance_ = 2.0f;
	float fadeFarDistance_ = 7.0f;
	float minimumAlpha_ = 0.15f;
	float attackChargeProgress_ = 0.0f;

	// HP
	int hitPoint_ = 0;
	// 最大HP
	static inline const int kMaxHitPoint = 500;
	int maxHitPoint_ = kMaxHitPoint;

	float damageTimer_ = 0.0f;
	const float kDamageInvincible_ = 0.1f;

	// デスフラグ
	bool isDead_ = false;
	bool isDeathEffectActive_ = false;
	// システム的な削除許可フラグ
	bool isRemove_ = false;
	float deathEffectElapsedTime_ = 0.0f;
	static constexpr float kDeathEffectDuration_ = 0.8f;

	static constexpr float kHitCircleDuration_ = 0.25f;
	static constexpr float kHitEffectPositionRatio_ = 0.5f;

	bool isHPChanged_ = false;

	Dict::Vector3 playerWorldPosition_{};
	EnemyRailFollowContext railFollowContext_{};
	bool continuousRailFollowEnabled_ = false;
	float railSampleDistance_ = 0.0f;
	Dict::Vector3 railCenterWorldPosition_{};

	std::unique_ptr<Dict::ParticleEmitter> slashEmitter_ = nullptr;
	Dict::ParticleParentHandle particleParentHandle_;

	Dict::DissolveParams dissolveParams_;
};
