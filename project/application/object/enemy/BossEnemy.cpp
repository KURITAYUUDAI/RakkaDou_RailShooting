#define NOMINMAX
#include "BossEnemy.h"

#include "BulletManager.h"
#include "CameraManager.h"
#include "DebugDrawManager.h"
#include "DistanceFogManager.h"
#include "EnemyEvent.h"

#include <algorithm>

namespace
{
	// Boss material tuning
	const float kBossEnvironmentCoefficient = 0.2f;
	const float kBossShininess = 32.0f;
	const float kBossSpecularStrength = 0.2f;
	const float kBossAlphaReference = 0.1f;

	// Boss melee tuning
	const float kBossAttackColliderRadius = 2.0f;
	const int kBossAttackDamage = 1;
	const Dict::Vector3 kBossHandRotation = { -40.0f / 180.0f * Dict::pi, 0.0f, 0.0f };
	const Dict::Vector3 kBossHandPosition = { -2.5f, 0.0f, 0.0f };

	// Boss damage feedback
	const float kDefeatShakeDuration = 0.45f;
	const float kDefeatShakeMagnitude = 0.8f;
	const float kDamageShakeDuration = 0.25f;
	const float kDamageShakeMagnitude = 0.35f;
}

void BossEnemy::InitializeSpecific(const EnemyCreateConfig& config)
{
	isDamageReactionActive_ = false;
	damageReactionTimer_ = 0.0f;
	defeatedPhase_ = DefeatedPhase::Recoil;
	defeatedPhaseTimer_ = 0.0f;
	defeatedVisualRotation_ = {};
	defeatedAngularSpeed_ = 0.0f;
	defeatedRailAdvanceSpeed_ = 0.0f;
	defeatedFogEndDistance_ = 0.0f;
	defeatedRailStartZ_ = 0.0f;
	defeatedRailTargetTravelDistance_ = 0.0f;
	defeatedRailTravelDistance_ = 0.0f;

	animatedModelAsset_ =
		Dict::CreateAnimatedModelAsset("enemy", "BossEnemy.gltf");
	animatedObject_ = std::make_unique<Dict::AnimatedObject3d>();
	animatedObject_->Initialize(animatedModelAsset_);
	animatedObject_->SetParent(GetObject3d()->GetWorldTransform());
	animatedObject_->SetPsoName("LightingDissolve");
	animatedObject_->SetColor(config.color);
	animatedObject_->SetEnvironmentCoefficient(kBossEnvironmentCoefficient);
	animatedObject_->SetShininess(kBossShininess);
	animatedObject_->SetSpecularStrength(kBossSpecularStrength);
	animatedObject_->SetAlphaReference(kBossAlphaReference);

	const auto socketJoint =
		animatedModelAsset_->skeletonAsset.jointMap.find("Socket.L");
	if (socketJoint != animatedModelAsset_->skeletonAsset.jointMap.end())
	{
		meleeSocketJointIndex_ = socketJoint->second;
	}

	colliderAttack_ = std::make_unique<Dict::Collider>();
	colliderAttack_->SetOwner(this);
	colliderAttack_->SetOnCollision(
		[this](Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact)
		{
			OnCollision(self, other, contact);
		});
	colliderAttack_->SetRadius(kBossAttackColliderRadius);
	colliderAttack_->SetAttribute(Dict::CollisionAttribute::EnemyAttack);
	colliderAttack_->SetMask(Dict::CollisionAttribute::Enemy);
	colliderAttack_->SetDamage(kBossAttackDamage);

	rightHandTransform_.scale = { 1.0f, 1.0f, 1.0f };
	rightHandTransform_.rotate = kBossHandRotation;
	rightHandTransform_.translate = kBossHandPosition;
	PlayAnimation("0_Idle", true);

	ChangeState(std::make_unique<EnemyBossBattleState>());
}

void BossEnemy::UpdateBehavior(const float& deltaTime)
{
	UpdateDamageReaction(deltaTime);
	if (GetIsDead())
	{
		return;
	}

	state_->Update(this, deltaTime);
	SetTranslate(GetTranslate() + velocity_ * deltaTime);
}

void BossEnemy::Damage(int damage, const Dict::Vector3& hitPosition)
{
	const int previousHitPoint = GetHitPoint();
	Enemy::Damage(damage, hitPosition);
	if (GetHitPoint() == previousHitPoint)
	{
		return;
	}

	if (GetIsDead())
	{
		Dict::CameraManager::GetInstance()->StartShake(
			kDefeatShakeDuration, kDefeatShakeMagnitude);
		return;
	}

	StartDamageReaction();
	Dict::CameraManager::GetInstance()->StartShake(
		kDamageShakeDuration, kDamageShakeMagnitude);
}

void BossEnemy::StartDamageReaction()
{
	damageReactionTimer_ = 0.0f;
	isDamageReactionActive_ = true;
}

void BossEnemy::UpdateDamageReaction(float deltaTime)
{
	if (!isDamageReactionActive_)
	{
		return;
	}

	damageReactionTimer_ += deltaTime;
	if (damageReactionTimer_ >= kDamageReactionDuration_)
	{
		damageReactionTimer_ = 0.0f;
		isDamageReactionActive_ = false;
	}
}

float BossEnemy::CalculateDamageRecoilAngle() const
{
	if (damageReactionTimer_ < kDamageReactionImpactDuration_)
	{
		const float progress = std::clamp(
			damageReactionTimer_ / kDamageReactionImpactDuration_, 0.0f, 1.0f);
		const float inverse = 1.0f - progress;
		return kDamageReactionAngle_ * (1.0f - inverse * inverse);
	}

	const float returnDuration = std::max(
		kDamageReactionDuration_ - kDamageReactionImpactDuration_,
		kDurationEpsilon_);
	const float progress = std::clamp(
		(damageReactionTimer_ - kDamageReactionImpactDuration_) / returnDuration,
		0.0f, 1.0f);
	const float smoothProgress = progress * progress * (3.0f - 2.0f * progress);
	return kDamageReactionAngle_ * (1.0f - smoothProgress);
}

void BossEnemy::UpdateAfterTransform()
{
	ApplyVisualColor();
	if (!animatedObject_)
	{
		return;
	}

	animatedObject_->SetColor(GetObject3d()->GetColor());
	animatedObject_->Update(GetDeltaTime());
	UpdateAttackColliderFromJoint();
}

void BossEnemy::UpdateAttackColliderFromJoint()
{
	if (!animatedObject_ || meleeSocketJointIndex_ < 0)
	{
		colliderAttack_->SetWorldPosition(GetWorldPosition());
		return;
	}

	const Dict::SkeletonPose& pose = animatedObject_->GetSkeletonPose();
	const Dict::Matrix4x4 socketWorldMatrix =
		pose.GetJoint(static_cast<uint32_t>(meleeSocketJointIndex_)).skeletonSpaceMatrix *
		animatedObject_->GetWorldTransform()->GetWorldMatrix();
	colliderAttack_->SetWorldPosition(Dict::TransformPosition({}, socketWorldMatrix));
}

void BossEnemy::StartDefeatedSequence()
{
	PublishEvent(BossDefeatedSequenceStartedEvent
		{
			.enemyID = GetEnemyID(),
		});

	velocity_ = {};
	isDamageReactionActive_ = false;
	damageReactionTimer_ = 0.0f;
	isAttackColliderActive_ = false;
	colliderAttack_->SetDamage(0);
	SetAttackChargeProgress(0.0f);
	SetThreshold(0.0f);

	defeatedPhase_ = DefeatedPhase::Recoil;
	defeatedPhaseTimer_ = 0.0f;
	defeatedVisualRotation_ = {};
	defeatedAngularSpeed_ = 0.0f;

	const Dict::Vector3 cameraPosition =
		Dict::CameraManager::GetInstance()->GetCameraWorldPosition();
	defeatedFogEndDistance_ =
		Dict::DistanceFogManager::GetInstance()->GetEndDistance() + kDefeatedFogMargin_;
	defeatedRailStartZ_ = GetTranslate().z;
	defeatedRailTravelDistance_ = 0.0f;
	defeatedRailTargetTravelDistance_ = 0.0f;

	Dict::Vector3 sampledWorldPosition{};
	for (float travelDistance = 0.0f;
		travelDistance <= kDefeatedRailSearchLimit_;
		travelDistance += kDefeatedRailSearchStep_)
	{
		if (!TryGetRailWorldPositionAtLogicalZ(
			defeatedRailStartZ_ + travelDistance, sampledWorldPosition))
		{
			break;
		}
		if (Dict::Length(sampledWorldPosition - cameraPosition) >= defeatedFogEndDistance_)
		{
			defeatedRailTargetTravelDistance_ = travelDistance;
			break;
		}
	}

	if (defeatedRailTargetTravelDistance_ <= 0.0f)
	{
		const float currentCameraDistance =
			Dict::Length(GetWorldPosition() - cameraPosition);
		defeatedRailTargetTravelDistance_ =
			defeatedFogEndDistance_ + currentCameraDistance;
	}
	defeatedRailAdvanceSpeed_ =
		defeatedRailTargetTravelDistance_ / kDefeatedSequenceDuration_;
}

void BossEnemy::UpdateDefeatedSequence(float deltaTime)
{
	defeatedPhaseTimer_ += deltaTime;
	if (defeatedPhase_ == DefeatedPhase::Recoil)
	{
		const float progress = std::clamp(
			defeatedPhaseTimer_ / kDefeatedRecoilImpactDuration_, 0.0f, 1.0f);
		const float inverse = 1.0f - progress;
		const float eased = 1.0f - inverse * inverse * inverse;
		defeatedVisualRotation_.x = kDamageReactionAngle_ * eased;
		if (defeatedPhaseTimer_ >= kDefeatedRecoilDuration_)
		{
			defeatedPhase_ = DefeatedPhase::Spinning;
			defeatedPhaseTimer_ = 0.0f;
		}
		return;
	}

	defeatedRailTravelDistance_ = std::min(
		defeatedRailTravelDistance_ + defeatedRailAdvanceSpeed_ * deltaTime,
		defeatedRailTargetTravelDistance_);
	Dict::Vector3 position = GetTranslate();
	position.z = defeatedRailStartZ_ + defeatedRailTravelDistance_;
	SetTranslate(position);
	const float accelerationProgress = std::clamp(
		defeatedPhaseTimer_ / kDefeatedSpinAccelerationDuration_, 0.0f, 1.0f);
	const float spinDirection = kDamageReactionAngle_ >= 0.0f ? 1.0f : -1.0f;
	defeatedAngularSpeed_ = spinDirection *
		kDefeatedMaxAngularSpeed_ * accelerationProgress;
	defeatedVisualRotation_.x += defeatedAngularSpeed_ * deltaTime;

	if (defeatedRailTravelDistance_ >= defeatedRailTargetTravelDistance_)
	{
		PublishEvent(BossDefeatedSequenceFinishedEvent
			{
				.enemyID = GetEnemyID(),
			});
		MarkForRemoval();
	}
}

float BossEnemy::GetRailFollowBlend() const
{
	// のけぞりと回転で座標基準を切り替えない。
	// レール方向への移動自体はSpinningフェーズから開始する。
	return IsDeathEffectActive() ? 1.0f : 0.0f;
}

Dict::Vector3 BossEnemy::GetVisualRotationOffset() const
{
	if (IsDeathEffectActive())
	{
		return defeatedVisualRotation_;
	}
	if (isDamageReactionActive_)
	{
		return { CalculateDamageRecoilAngle(), 0.0f, 0.0f };
	}
	return {};
}

void BossEnemy::UpdateDebugUI()
{
#ifdef _DEBUG
	if (animatedObject_)
	{
		Dict::MaterialInstance* material = animatedObject_->GetMaterial(0);
		float environmentCoefficient = material->GetEnvironmentCoefficient();
		if (ImGui::SliderFloat(
			"Environment Coefficient##BossEnemy",
			&environmentCoefficient, 0.0f, 1.0f))
		{
			animatedObject_->SetEnvironmentCoefficient(environmentCoefficient);
		}
		float shininess = material->GetShininess();
		if (ImGui::SliderFloat(
			"Shininess##BossEnemy", &shininess, 0.0f, 100.0f))
		{
			animatedObject_->SetShininess(shininess);
		}
		float specularStrength = material->GetSpecularStrength();
		if (ImGui::SliderFloat(
			"Specular Strength##BossEnemy",
			&specularStrength, 0.0f, 2.0f))
		{
			animatedObject_->SetSpecularStrength(specularStrength);
		}
	}
	ImGui::Text("Animation Time: %.3f", GetAnimationTime());
	ImGui::Text("Melee Socket Joint: %d", meleeSocketJointIndex_);
#endif
}

void BossEnemy::DrawBody()
{
	if (!animatedObject_)
	{
		return;
	}
	animatedObject_->PreDraw();
	animatedObject_->Draw();
}

void BossEnemy::DrawAdditionalDebug()
{
#ifdef _DEBUG
	colliderAttack_->DrawDebug({ 1.0f, 0.0f, 1.0f, 1.0f });
#endif
}

void BossEnemy::OnPlayerCollision()
{
	isAttackColliderActive_ = false;
}

void BossEnemy::ChangeState(std::unique_ptr<IEnemyState> newState)
{
	state_ = std::move(newState);
	state_->Initialize(this);
}

void BossEnemy::PlayAnimation(const std::string& name, bool isLoop)
{
	if (animatedObject_)
	{
		animatedObject_->PlayAnimation(name, isLoop);
	}
}

void BossEnemy::SetAnimationRangeFrames(
	float startFrame, float endFrame, Dict::AnimationRangeMode mode)
{
	if (animatedObject_)
	{
		animatedObject_->SetAnimationPlaybackRange(
			startFrame / kAnimationFrameRate_,
			endFrame / kAnimationFrameRate_, mode);
	}
}

void BossEnemy::ClearAnimationRange()
{
	if (animatedObject_)
	{
		animatedObject_->ClearAnimationPlaybackRange();
	}
}

void BossEnemy::ReleaseAnimationRange()
{
	if (animatedObject_)
	{
		animatedObject_->ReleaseAnimationPlaybackRange();
	}
}

bool BossEnemy::GetIsAnimationFinished() const
{
	return animatedObject_ && animatedObject_->GetIsAnimationFinished();
}

float BossEnemy::GetAnimationTime() const
{
	return animatedObject_ ? animatedObject_->GetAnimationTime() : 0.0f;
}

void BossEnemy::Move(float directionX, float directionY)
{
	const float targetVelocityX = maxSpeed_.x * directionX;
	const float targetVelocityY = maxSpeed_.y * directionY;
	velocity_.x += (targetVelocityX - velocity_.x) * lerpFactor_;
	velocity_.y += (targetVelocityY - velocity_.y) * lerpFactor_;
}

void BossEnemy::Decelerate()
{
	velocity_.x += (0.0f - velocity_.x) * lerpFactor_;
	velocity_.y += (0.0f - velocity_.y) * lerpFactor_;
}

void BossEnemy::Shot()
{
	FireProjectile();
	ChangeState(std::make_unique<EnemyShotState>());
}

void BossEnemy::FireProjectile()
{
	Dict::Vector3 bulletDirection = { 0.0f, 0.0f, -1.0f };
	const Dict::Vector3 toPlayer = GetPlayerLocalPosition() - GetTranslate();
	if (Dict::Length(toPlayer) > kDirectionEpsilon_)
	{
		bulletDirection = Dict::Normalize(toPlayer);
	}
	BulletManager::GetInstance()->CreateEnemyBullet(
		GetTranslate(), bulletDirection * bulletSpeed_, GetParentWorldTransform());
}

void BossEnemy::Attack()
{
	ChangeState(std::make_unique<EnemyAttackState>());
}

bool BossEnemy::CanReceiveMeleeApproach() const
{
	return battlePhase_ == EnemyBattlePhase::CloseWait ||
		battlePhase_ == EnemyBattlePhase::CloseAttack ||
		battlePhase_ == EnemyBattlePhase::Recovery;
}
