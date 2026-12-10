#define NOMINMAX
#include "SmallEnemy.h"

#include "BulletManager.h"
#include "DistanceFogManager.h"
#include "SplineCurve.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <memory>
#include <optional>

class ISmallEnemyState
{
public:
	virtual ~ISmallEnemyState() = default;

	virtual void Enter(SmallEnemy&) {}
	virtual std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) = 0;
	virtual bool CanShoot() const { return false; }
	virtual std::optional<SmallEnemyState> OnPlayerCollision(SmallEnemy&)
	{
		return std::nullopt;
	}
	virtual float GetRailFollowBlend(const SmallEnemy&) const { return 0.0f; }
};

class ISmallEnemyRoleBehavior
{
public:
	virtual ~ISmallEnemyRoleBehavior() = default;

	virtual void Initialize(SmallEnemy& enemy) = 0;
	virtual SmallEnemyState GetInitialState() const = 0;
	virtual std::optional<SmallEnemyState> UpdateRanged(
		SmallEnemy&, float) { return std::nullopt; }
	virtual std::optional<SmallEnemyState> UpdateCharging(
		SmallEnemy&, float) { return std::nullopt; }
	virtual std::optional<SmallEnemyState> UpdateRushing(
		SmallEnemy&, float) { return std::nullopt; }
	virtual std::optional<SmallEnemyState> UpdateApproaching(
		SmallEnemy&, float) { return std::nullopt; }
	virtual std::optional<SmallEnemyState> OnPlayerCollision(SmallEnemy&)
	{
		return std::nullopt;
	}
	virtual bool UsesBurstFire() const = 0;
	virtual bool EscapesDiagonally() const { return false; }
};

class BasicSmallEnemyBehavior final : public ISmallEnemyRoleBehavior
{
public:
	void Initialize(SmallEnemy& enemy) override
	{
		enemy.SetBodyCollisionDamage(1);
	}

	SmallEnemyState GetInitialState() const override
	{
		return SmallEnemyState::Ranged;
	}

	std::optional<SmallEnemyState> UpdateRanged(
		SmallEnemy& enemy, float deltaTime) override
	{
		return enemy.UpdateForwardMovement(deltaTime)
			? std::optional{ SmallEnemyState::Escaping }
			: std::nullopt;
	}

	bool UsesBurstFire() const override { return false; }
	bool EscapesDiagonally() const override { return true; }
};

class TurretSmallEnemyBehavior final : public ISmallEnemyRoleBehavior
{
public:
	void Initialize(SmallEnemy& enemy) override
	{
		enemy.SetBodyCollisionDamage(1);
	}

	SmallEnemyState GetInitialState() const override
	{
		return SmallEnemyState::Ranged;
	}

	bool UsesBurstFire() const override { return true; }
};

class ChargerSmallEnemyBehavior final : public ISmallEnemyRoleBehavior
{
public:
	void Initialize(SmallEnemy& enemy) override
	{
		Dict::ModelManager::GetInstance()->LoadModel("enemy", "CrossEnemy.obj");
		enemy.GetObject3d()->SetModel("CrossEnemy.obj");
		enemy.SetBodyCollisionDamage(0);
	}

	SmallEnemyState GetInitialState() const override
	{
		return SmallEnemyState::Charging;
	}

	std::optional<SmallEnemyState> UpdateCharging(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		const float progress = enemy.config_.chargeDuration > SmallEnemy::kMovementEpsilon_
			? std::min(
				enemy.stateElapsedTime_ / enemy.config_.chargeDuration, 1.0f)
			: 1.0f;
		enemy.SetAttackChargeProgress(progress);
		if (progress < 1.0f)
		{
			return std::nullopt;
		}
		if (!enemy.chargeReady_)
		{
			enemy.chargeReady_ = true;
			return std::nullopt;
		}

		const Dict::Vector3 toPlayer =
			enemy.GetPlayerLocalPosition() - enemy.GetTranslate();
		if (Dict::Length(toPlayer) > SmallEnemy::kMovementEpsilon_)
		{
			enemy.rushDirection_ = Dict::Normalize(toPlayer);
		}
		enemy.rushTravelledDistance_ = 0.0f;
		enemy.SetBodyCollisionDamage(enemy.config_.contactDamage);
		return SmallEnemyState::Rushing;
	}

	std::optional<SmallEnemyState> UpdateRushing(
		SmallEnemy& enemy, float deltaTime) override
	{
		const Dict::Vector3 currentPosition = enemy.GetTranslate();
		const Dict::Vector3 toPlayer =
			enemy.GetPlayerLocalPosition() - currentPosition;
		const float movementDistance = enemy.config_.chargeSpeed * deltaTime;
		const float remainingAlongRush = Dict::Dot(toPlayer, enemy.rushDirection_);
		const Dict::Vector3 lateralOffset =
			toPlayer - enemy.rushDirection_ * remainingAlongRush;
		const float stopRadius = enemy.config_.colliderRadius + 1.0f;
		const bool reachesPlayerPlane =
			remainingAlongRush >= 0.0f && remainingAlongRush <= movementDistance;
		const bool passesCloseToPlayer =
			reachesPlayerPlane && Dict::Length(lateralOffset) <= stopRadius;
		const float appliedDistance =
			passesCloseToPlayer ? remainingAlongRush : movementDistance;
		const Dict::Vector3 movement = enemy.rushDirection_ * appliedDistance;
		enemy.SetTranslate(enemy.GetTranslate() + movement);
		enemy.rushTravelledDistance_ += Dict::Length(movement);
		if (passesCloseToPlayer ||
			enemy.rushTravelledDistance_ >= enemy.config_.maxRushDistance)
		{
			enemy.MarkForRemoval();
		}
		return std::nullopt;
	}

	std::optional<SmallEnemyState> OnPlayerCollision(
		SmallEnemy& enemy) override
	{
		enemy.MarkForRemoval();
		return std::nullopt;
	}

	bool UsesBurstFire() const override { return false; }
};

class ApproacherSmallEnemyBehavior final : public ISmallEnemyRoleBehavior
{
public:
	void Initialize(SmallEnemy& enemy) override
	{
		enemy.SetBodyCollisionDamage(1);
	}

	SmallEnemyState GetInitialState() const override
	{
		return SmallEnemyState::Ranged;
	}

	std::optional<SmallEnemyState> UpdateRanged(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		if (enemy.stateElapsedTime_ < enemy.config_.approachDelay)
		{
			return std::nullopt;
		}

		enemy.stateTargetPosition_ = enemy.GetTranslate();
		enemy.stateTargetPosition_.z = std::max(
			enemy.config_.nearLineZ,
			enemy.stateTargetPosition_.z - enemy.config_.approachStepDistance);
		return SmallEnemyState::Approaching;
	}

	std::optional<SmallEnemyState> UpdateApproaching(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		const float progress = std::min(
			enemy.stateElapsedTime_ /
				std::max(enemy.config_.approachDuration, SmallEnemy::kMovementEpsilon_),
			1.0f);
		const float smoothProgress =
			progress * progress * (3.0f - 2.0f * progress);
		enemy.SetTranslate(Dict::Lerp(
			enemy.stateStartPosition_, enemy.stateTargetPosition_, smoothProgress));
		if (progress < 1.0f)
		{
			return std::nullopt;
		}
		return enemy.stateTargetPosition_.z <= enemy.config_.nearLineZ
			? SmallEnemyState::NearCombat
			: SmallEnemyState::Ranged;
	}

	bool UsesBurstFire() const override { return false; }
};

class EliteSmallEnemyBehavior final : public ISmallEnemyRoleBehavior
{
public:
	void Initialize(SmallEnemy& enemy) override
	{
		enemy.SetBodyCollisionDamage(1);
	}

	SmallEnemyState GetInitialState() const override
	{
		return SmallEnemyState::Ranged;
	}

	std::optional<SmallEnemyState> UpdateRanged(
		SmallEnemy& enemy, float deltaTime) override
	{
		if (!enemy.eliteChargeTriggered_ &&
			enemy.GetHitPoint() <= enemy.GetMaxHitPoint() / 2)
		{
			enemy.eliteChargeTriggered_ = true;
			return SmallEnemyState::Charging;
		}

		return enemy.UpdateForwardMovement(deltaTime)
			? std::optional{ SmallEnemyState::Escaping }
			: std::nullopt;
	}

	std::optional<SmallEnemyState> UpdateCharging(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		const float progress = enemy.config_.chargeDuration > SmallEnemy::kMovementEpsilon_
			? std::min(
				enemy.stateElapsedTime_ / enemy.config_.chargeDuration, 1.0f)
			: 1.0f;
		enemy.SetAttackChargeProgress(progress);
		if (progress < 1.0f)
		{
			return std::nullopt;
		}
		if (!enemy.chargeReady_)
		{
			enemy.chargeReady_ = true;
			return std::nullopt;
		}

		enemy.stateTargetPosition_ = enemy.GetPlayerLocalPosition();
		enemy.stateTargetPosition_.z = enemy.config_.nearLineZ;
		enemy.SetBodyCollisionDamage(enemy.config_.contactDamage);
		return SmallEnemyState::Rushing;
	}

	std::optional<SmallEnemyState> UpdateRushing(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		const float progress = std::min(
			enemy.stateElapsedTime_ /
				std::max(enemy.config_.rushDuration, SmallEnemy::kMovementEpsilon_),
			1.0f);
		const float smoothProgress =
			progress * progress * (3.0f - 2.0f * progress);
		enemy.SetTranslate(Dict::Lerp(
			enemy.stateStartPosition_, enemy.stateTargetPosition_, smoothProgress));
		if (progress < 1.0f)
		{
			return std::nullopt;
		}

		enemy.SetBodyCollisionDamage(1);
		return SmallEnemyState::NearCombat;
	}

	std::optional<SmallEnemyState> OnPlayerCollision(
		SmallEnemy& enemy) override
	{
		enemy.restoreBodyDamageNextUpdate_ = true;
		return SmallEnemyState::NearCombat;
	}

	bool UsesBurstFire() const override { return true; }
	bool EscapesDiagonally() const override { return true; }
};

class SmallEnemyEnteringState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		const Dict::Vector3 toTarget =
			enemy.spawnTargetPosition_ - enemy.GetTranslate();
		const float distance = Dict::Length(toTarget);
		const float movementDistance =
			enemy.config_.spawnApproachSpeed * deltaTime;
		if (distance <= movementDistance ||
			distance <= SmallEnemy::kMovementEpsilon_ ||
			enemy.config_.spawnApproachSpeed <= SmallEnemy::kMovementEpsilon_)
		{
			enemy.SetTranslate(enemy.spawnTargetPosition_);
			return SmallEnemyState::SpawnWait;
		}

		enemy.SetTranslate(
			enemy.GetTranslate() + Dict::Normalize(toTarget) * movementDistance);
		return std::nullopt;
	}

	float GetRailFollowBlend(const SmallEnemy& enemy) const override
	{
		const float totalDistance =
			Dict::Length(enemy.spawnTargetPosition_ - enemy.stateStartPosition_);
		if (totalDistance <= SmallEnemy::kMovementEpsilon_)
		{
			return 0.0f;
		}
		const float remainingRate = std::clamp(
			Dict::Length(enemy.spawnTargetPosition_ - enemy.GetTranslate()) /
				totalDistance,
			0.0f, 1.0f);
		return remainingRate * remainingRate *
			(3.0f - 2.0f * remainingRate);
	}
};

class SmallEnemySpawnWaitState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		if (enemy.stateElapsedTime_ >= enemy.config_.spawnSettleDuration)
		{
			return enemy.GetInitialRoleState();
		}
		return std::nullopt;
	}
};

class SmallEnemyRangedState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		return enemy.roleBehavior_->UpdateRanged(enemy, deltaTime);
	}

	bool CanShoot() const override { return true; }
};

class SmallEnemyChargingState final : public ISmallEnemyState
{
public:
	void Enter(SmallEnemy& enemy) override
	{
		enemy.shotElapsedTime_ = 0.0f;
		enemy.burstElapsedTime_ = 0.0f;
		enemy.burstShotsRemaining_ = 0;
	}

	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		return enemy.roleBehavior_->UpdateCharging(enemy, deltaTime);
	}
};

class SmallEnemyRushingState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		return enemy.roleBehavior_->UpdateRushing(enemy, deltaTime);
	}

	std::optional<SmallEnemyState> OnPlayerCollision(
		SmallEnemy& enemy) override
	{
		return enemy.roleBehavior_->OnPlayerCollision(enemy);
	}
};

class SmallEnemyApproachingState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		return enemy.roleBehavior_->UpdateApproaching(enemy, deltaTime);
	}

	bool CanShoot() const override { return true; }
};

class SmallEnemyNearCombatState final : public ISmallEnemyState
{
public:
	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.stateElapsedTime_ += deltaTime;
		if (enemy.stateElapsedTime_ >= enemy.config_.nearDuration)
		{
			return SmallEnemyState::Escaping;
		}
		return std::nullopt;
	}

	bool CanShoot() const override { return true; }
};

class SmallEnemyEscapingState final : public ISmallEnemyState
{
public:
	void Enter(SmallEnemy& enemy) override
	{
		if (enemy.roleBehavior_->EscapesDiagonally())
		{
			enemy.escapeDirectionX_ =
				enemy.GetTranslate().x >= 0.0f ? 1.0f : -1.0f;
		}
		enemy.shotElapsedTime_ = 0.0f;
		enemy.burstElapsedTime_ = 0.0f;
		enemy.burstShotsRemaining_ = 0;
	}

	std::optional<SmallEnemyState> Update(
		SmallEnemy& enemy, float deltaTime) override
	{
		enemy.UpdateEscaping(deltaTime);
		return std::nullopt;
	}
};

namespace
{
	template<class T>
	std::unique_ptr<ISmallEnemyState> MakeSmallEnemyState()
	{
		return std::make_unique<T>();
	}

	using SmallEnemyStateFactory = std::unique_ptr<ISmallEnemyState>(*)();
	constexpr std::array<SmallEnemyStateFactory,
		static_cast<std::size_t>(SmallEnemyState::Count)> kStateFactories = {{
		&MakeSmallEnemyState<SmallEnemyEnteringState>,
		&MakeSmallEnemyState<SmallEnemySpawnWaitState>,
		&MakeSmallEnemyState<SmallEnemyRangedState>,
		&MakeSmallEnemyState<SmallEnemyChargingState>,
		&MakeSmallEnemyState<SmallEnemyRushingState>,
		&MakeSmallEnemyState<SmallEnemyApproachingState>,
		&MakeSmallEnemyState<SmallEnemyNearCombatState>,
		&MakeSmallEnemyState<SmallEnemyEscapingState>,
	}};

	std::unique_ptr<ISmallEnemyState> CreateStateBehavior(
		SmallEnemyState state)
	{
		const std::size_t index = ToIndex(state);
		if (index >= kStateFactories.size())
		{
			assert(false && "Invalid SmallEnemyState");
			return nullptr;
		}
		return kStateFactories[index]();
	}

	template<class T>
	std::unique_ptr<ISmallEnemyRoleBehavior> MakeSmallEnemyRoleBehavior()
	{
		return std::make_unique<T>();
	}

	using SmallEnemyRoleFactory =
		std::unique_ptr<ISmallEnemyRoleBehavior>(*)();
	constexpr std::array<SmallEnemyRoleFactory,
		static_cast<std::size_t>(SmallEnemyRole::Count)> kRoleFactories = {{
		&MakeSmallEnemyRoleBehavior<BasicSmallEnemyBehavior>,
		&MakeSmallEnemyRoleBehavior<TurretSmallEnemyBehavior>,
		&MakeSmallEnemyRoleBehavior<ChargerSmallEnemyBehavior>,
		&MakeSmallEnemyRoleBehavior<ApproacherSmallEnemyBehavior>,
		&MakeSmallEnemyRoleBehavior<EliteSmallEnemyBehavior>,
	}};

	std::unique_ptr<ISmallEnemyRoleBehavior> CreateRoleBehavior(SmallEnemyRole role)
	{
		const std::size_t index = ToIndex(role);
		if (index >= kRoleFactories.size())
		{
			assert(false && "Invalid SmallEnemyRole");
			return kRoleFactories[ToIndex(SmallEnemyRole::Basic)]();
		}
		return kRoleFactories[index]();
	}
}

SmallEnemy::SmallEnemy() = default;
SmallEnemy::~SmallEnemy() = default;

void SmallEnemy::InitializeSpecific(const EnemyCreateConfig& config)
{
	config_ = config;
	role_ = config.role;
	roleBehavior_ = CreateRoleBehavior(role_);
	roleBehavior_->Initialize(*this);

	spawnTargetPosition_ = config.position;
	Dict::Vector3 entryPosition = spawnTargetPosition_;
	entryPosition.z += Dict::DistanceFogManager::GetInstance()->GetEndDistance() +
		config_.spawnFogMargin;
	SetTranslate(entryPosition);
	ChangeState(SmallEnemyState::Entering);
}

void SmallEnemy::UpdateBehavior(const float& deltaTime)
{
	if (restoreBodyDamageNextUpdate_)
	{
		SetBodyCollisionDamage(1);
		restoreBodyDamageNextUpdate_ = false;
	}

	if (GetIsDead())
	{
		return;
	}
	if (!stateBehavior_)
	{
		return;
	}

	const std::optional<SmallEnemyState> nextState =
		stateBehavior_->Update(*this, deltaTime);
	if (nextState)
	{
		ChangeState(*nextState);
	}
}

SmallEnemyState SmallEnemy::GetInitialRoleState() const
{
	return roleBehavior_->GetInitialState();
}

void SmallEnemy::UpdateAfterTransform()
{
	UpdateCameraFade();
	UpdateShooting(GetDeltaTime());
}

void SmallEnemy::UpdateDebugUI()
{
#ifdef _DEBUG
	ImGui::Text("Role: %s", GetRoleName());
	ImGui::Text("Behavior: %s", GetBehaviorStateName());
	ImGui::Text(
		"Continuous Rail Follow: %s",
		IsContinuousRailFollowEnabled() ? "ON" : "OFF");
#endif
}

float SmallEnemy::GetRailFollowBlend() const
{
	// 新しい連続追従モードでは、登場後の戦闘中も論理座標を
	// レール上の位置と姿勢へ完全に変換する。
	if (IsContinuousRailFollowEnabled())
	{
		return 1.0f;
	}

	return stateBehavior_ ? stateBehavior_->GetRailFollowBlend(*this) : 0.0f;
}

void SmallEnemy::OnPlayerCollision()
{
	if (stateBehavior_)
	{
		const std::optional<SmallEnemyState> nextState =
			stateBehavior_->OnPlayerCollision(*this);
		if (nextState)
		{
			ChangeState(*nextState);
		}
	}
}

void SmallEnemy::ChangeState(SmallEnemyState state)
{
	state_ = state;
	stateBehavior_ = CreateStateBehavior(state);
	stateElapsedTime_ = 0.0f;
	stateStartPosition_ = GetTranslate();
	chargeReady_ = false;
	SetAttackChargeProgress(0.0f);
	if (stateBehavior_)
	{
		stateBehavior_->Enter(*this);
	}
}

bool SmallEnemy::UpdateForwardMovement(float deltaTime)
{
	Dict::Vector3 position = GetTranslate();
	position.z = std::max(
		config_.nearLineZ, position.z - config_.forwardSpeed * deltaTime);
	SetTranslate(position);
	return position.z <= config_.nearLineZ;
}

void SmallEnemy::UpdateEscaping(float deltaTime)
{
	Dict::Vector3 position = GetTranslate();
	const bool escapesDiagonally = roleBehavior_->EscapesDiagonally();
	if (escapesDiagonally)
	{
		position.x += escapeDirectionX_ * config_.escapeHorizontalSpeed * deltaTime;
	}
	position.z -= config_.escapeSpeed * deltaTime;
	SetTranslate(position);
	const bool outsideHorizontalBoundary = escapesDiagonally &&
		config_.despawnHorizontalX > 0.0f &&
		std::abs(position.x) >= config_.despawnHorizontalX;
	if (position.z <= config_.despawnLineZ || outsideHorizontalBoundary)
	{
		MarkForRemoval();
	}
}

void SmallEnemy::UpdateShooting(float deltaTime)
{
	if (GetIsDead() || !CanShootInCurrentState())
	{
		return;
	}

	if (burstShotsRemaining_ > 0)
	{
		burstElapsedTime_ += deltaTime;
		if (burstElapsedTime_ >= config_.burstShotInterval)
		{
			burstElapsedTime_ -= config_.burstShotInterval;
			FireProjectile();
			--burstShotsRemaining_;
			if (burstShotsRemaining_ == 0)
			{
				shotElapsedTime_ = 0.0f;
			}
		}
		return;
	}

	shotElapsedTime_ += deltaTime;
	if (shotElapsedTime_ < config_.shotInterval)
	{
		return;
	}

	shotElapsedTime_ -= config_.shotInterval;
	FireProjectile();
	if (UsesBurstFire())
	{
		burstShotsRemaining_ = 2;
		burstElapsedTime_ = 0.0f;
	}
}

void SmallEnemy::FireProjectile()
{
	const Dict::Vector3 worldPosition = GetWorldPosition();
	Dict::Vector3 worldDirection = { 0.0f, 0.0f, -1.0f };
	const Dict::Vector3 toPlayer = GetPlayerWorldPosition() - worldPosition;
	if (Dict::Length(toPlayer) > kMovementEpsilon_)
	{
		worldDirection = Dict::Normalize(toPlayer);
	}

	const Dict::WorldTransform* parent = GetParentWorldTransform();
	Dict::Vector3 localPosition = worldPosition;
	Dict::Vector3 localDirection = worldDirection;
	if (parent)
	{
		const Dict::Matrix4x4 inverseParent = Dict::Inverse(parent->GetWorldMatrix());
		localPosition = Dict::TransformPosition(worldPosition, inverseParent);
		localDirection = Dict::TransformNormal(worldDirection, inverseParent);
		if (Dict::Length(localDirection) > kMovementEpsilon_)
		{
			localDirection = Dict::Normalize(localDirection);
		}
	}
	BulletManager::GetInstance()->CreateSmallEnemyBullet(
		localPosition, localDirection * config_.bulletSpeed, parent);
}

bool SmallEnemy::UsesBurstFire() const
{
	return roleBehavior_->UsesBurstFire();
}

bool SmallEnemy::CanShootInCurrentState() const
{
	return stateBehavior_ && stateBehavior_->CanShoot();
}
