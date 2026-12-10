#define NOMINMAX
#include "Enemy.h"
#include "Logger.h"
#include "TextureManager.h"
#include "SrvManager.h"
#include "CameraManager.h"
#include "DebugDrawManager.h"
#include "EnemyEvent.h"
#include "Player.h"
#include "PrimitiveManager.h"
#include "ParticleManager.h"
#include "application/object/cave/CaveRailPath.h"

#include "Dict_Engine/tool/effect/DissolveManager.h"

#include <algorithm>
#include <cmath>

namespace
{
	// Default enemy presentation and collision
	const Dict::Vector3 kDefaultEnemyScale = { 2.0f, 2.0f, 2.0f };
	const Dict::Vector3 kDefaultEnemyPosition = { 0.0f, 0.0f, 7.5f };
	const Dict::Vector4 kDefaultEnemyColor = { 1.0f, 1.0f, 1.0f, 1.0f };
	const int kDefaultEnemyHitPoint = 500;
	const float kDefaultColliderRadius = 2.0f;

	// Default spawn and visibility tuning
	const float kDefaultSpawnFogMargin = 20.0f;
	const float kDefaultSpawnApproachSpeed = 100.0f;
	const float kDefaultSpawnSettleDuration = 0.5f;
	const float kDefaultForwardSpeed = 2.0f;
	const float kDefaultEscapeHorizontalSpeed = 10.0f;
	const float kDefaultDespawnHorizontalX = 12.0f;
	const float kDefaultFadeNearDistance = 2.0f;
	const float kDefaultFadeFarDistance = 7.0f;
	const float kDefaultMinimumAlpha = 0.15f;

	// Default attack tuning
	const float kDefaultShotInterval = 2.0f;
	const float kDefaultBurstShotInterval = 0.2f;
	const float kDefaultBulletSpeed = 15.0f;
	const float kDefaultChargeDuration = 1.5f;
	const float kDefaultChargeSpeed = 20.0f;
	const float kDefaultRushDuration = 0.75f;
	const float kDefaultMaxRushDistance = 30.0f;
	const int kDefaultContactDamage = 1;

	// Enemy material tuning
	const float kEnemyEnvironmentCoefficient = 0.2f;
	const Dict::Vector4 kEnemyDissolveEdgeColor = { 2.0f, 0.3f, 0.3f, 1.0f };

	// Enemy hit effect tuning
	const Dict::PrimitiveManager::RingConfig kEnemyHitRingConfig = []
	{
		Dict::PrimitiveManager::RingConfig config;
		config.segments = 48;
		config.doubleSided = true;
		config.innerRadius = 0.72f;
		config.outerRadius = 1.0f;
		config.innerColor = { 1.0f, 1.0f, 1.0f, 0.35f };
		config.outerColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		return config;
	}();
	const Dict::Vector3 kEnemyHitStartScale = { 0.2f, 0.2f, 0.2f };
	const Dict::Vector3 kEnemyHitEndScale = { 2.0f, 2.0f, 2.0f };

	// Default approach and escape tuning
	const float kDefaultApproachDelay = 4.0f;
	const float kDefaultApproachDuration = 1.5f;
	const float kDefaultApproachStepDistance = 10.0f;
	const float kDefaultNearDuration = 4.0f;
	const float kDefaultEscapeSpeed = 12.0f;
	const float kDefaultFarLineZ = 12.0f;
	const float kDefaultNearLineZ = -2.0f;
	const float kDefaultDespawnLineZ = -15.0f;
}

EnemyCreateConfig::EnemyCreateConfig()
	: scale(kDefaultEnemyScale),
	  position(kDefaultEnemyPosition),
	  color(kDefaultEnemyColor),
	  hitPoint(kDefaultEnemyHitPoint),
	  colliderRadius(kDefaultColliderRadius),
	  spawnFogMargin(kDefaultSpawnFogMargin),
	  spawnApproachSpeed(kDefaultSpawnApproachSpeed),
	  spawnSettleDuration(kDefaultSpawnSettleDuration),
	  forwardSpeed(kDefaultForwardSpeed),
	  escapeHorizontalSpeed(kDefaultEscapeHorizontalSpeed),
	  despawnHorizontalX(kDefaultDespawnHorizontalX),
	  fadeNearDistance(kDefaultFadeNearDistance),
	  fadeFarDistance(kDefaultFadeFarDistance),
	  minimumAlpha(kDefaultMinimumAlpha),
	  shotInterval(kDefaultShotInterval),
	  burstShotInterval(kDefaultBurstShotInterval),
	  bulletSpeed(kDefaultBulletSpeed),
	  chargeDuration(kDefaultChargeDuration),
	  chargeSpeed(kDefaultChargeSpeed),
	  rushDuration(kDefaultRushDuration),
	  maxRushDistance(kDefaultMaxRushDistance),
	  approachDelay(kDefaultApproachDelay),
	  approachDuration(kDefaultApproachDuration),
	  approachStepDistance(kDefaultApproachStepDistance),
	  nearDuration(kDefaultNearDuration),
	  escapeSpeed(kDefaultEscapeSpeed),
	  farLineZ(kDefaultFarLineZ),
	  nearLineZ(kDefaultNearLineZ),
	  despawnLineZ(kDefaultDespawnLineZ),
	  contactDamage(kDefaultContactDamage)
{
}

void Enemy::Initialize(const EnemyCreateConfig& config)
{
	deltaTime_ = 1.0f / 60.0f; // 仮の値。実際のゲームループで更新されるべ

	Dict::PSOManager::GetInstance()->CreateLightingDissolvePSO();

	Dict::ModelManager::GetInstance()->LoadModel("enemy", "enemy.obj");

	object3d_ = std::make_unique<Dict::Object3d>();
	object3d_->Initialize();
	object3d_->SetModel("enemy.obj");
	object3d_->SetEnvironmentCoefficient(kEnemyEnvironmentCoefficient);
	object3d_->SetColor(config.color);

	collider_ = std::make_unique<Dict::Collider>();
	collider_->SetOwner(this);
	collider_->SetRadius(config.colliderRadius);
	collider_->SetAttribute(Dict::CollisionAttribute::Enemy);
	collider_->SetMask(Dict::CollisionAttribute::Enemy);
	collider_->SetDamage(1);

	transform_.scale = config.scale;
	transform_.rotate = { 0.0f, 0.0f, 0.0f };
	transform_.translate = config.position;
	basePosition_ = config.position;
	baseColor_ = config.color;
	enemyType_ = config.type;
	fadeNearDistance_ = config.fadeNearDistance;
	fadeFarDistance_ = config.fadeFarDistance;
	minimumAlpha_ = std::clamp(config.minimumAlpha, 0.0f, 1.0f);
	if (!GetIsBoss())
	{
		object3d_->SetAlphaReference(0.0f);
	}

	maxHitPoint_ = std::max(config.hitPoint, 1);
	hitPoint_ = maxHitPoint_;
	isDead_ = false;
	isDeathEffectActive_ = false;
	isRemove_ = false;
	deathEffectElapsedTime_ = 0.0f;

	slashEmitter_ = std::make_unique<Dict::ParticleEmitter>();
	slashEmitter_->Initialize("slash",
		{ {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} }, 3, 0.2f);
	particleParentHandle_ =
		Dict::ParticleManager::GetInstance()->RegisterParticleParent();
	slashEmitter_->SetParentHandle(particleParentHandle_);

	dissolveParams_.threshold = 0.0f;
	dissolveParams_.edgeColor = kEnemyDissolveEdgeColor;

	Dict::PrimitiveManager::GetInstance()->CreateRing(
		"enemy_hit_circle_primitive", kEnemyHitRingConfig);
	Dict::ParticleManager::GetInstance()->CreateParticleGroup(
		"enemy_hit_ring", "gradationLine.png");
	Dict::ParticleManager::GetInstance()->SetModel(
		"enemy_hit_ring", "enemy_hit_circle_primitive");
	Dict::ParticleManager::GetInstance()->SetIsMoveAccelerationField(
		"enemy_hit_ring", false);
	Dict::ParticleManager::GetInstance()->SetIsBillboard("enemy_hit_ring", true);
	Dict::ParticleManager::GetInstance()->SetScaleOverLife(
		"enemy_hit_ring", kEnemyHitStartScale, kEnemyHitEndScale);
	Dict::ParticleManager::GetInstance()->SetParticleLifeTime(
		"enemy_hit_ring", kHitCircleDuration_);
	Dict::ParticleManager::GetInstance()->SetBlendMode(
		"enemy_hit_ring", Dict::PSOManager::BlendMode::Add);


	InitializeSpecific(config);
}

void Enemy::EventDispatch()
{
	eventBus_->Publish(EnemyAppearedEvent
		{
			.enemyID = enemyID_,
			.enemyType = enemyType_,
			.worldPosition = GetWorldPosition(),
		}
	);

	eventBus_->Dispatch();
}

void Enemy::Update(const float& deltaTime, const EnemyUpdateContext& context)
{
	deltaTime_ = deltaTime;
	playerWorldPosition_ = context.playerWorldPosition;
	const Dict::Vector3 previousWorldPosition = GetWorldPosition();

	if (isDeathEffectActive_)
	{
		UpdateDefeatedSequence(deltaTime);
	}
	else if (!isDead_)
	{
		UpdateBehavior(deltaTime);
	}

#ifdef _DEBUG
	ImGui::Begin("EnemySetting");
	bool isDraw = isDraw_;
	if (ImGui::Checkbox("DrawEnemy", &isDraw))
	{
		isDraw_ = isDraw;
	}

	ImGui::InputInt("HitPoint", &hitPoint_);
	ImGui::InputFloat3("PlayerPos", &playerWorldPosition_.x);

	float dissolveThreshold = dissolveParams_.threshold;
	Dict::Vector4 dissolveEdgeColor = dissolveParams_.edgeColor;
	if (ImGui::SliderFloat("threshold", &dissolveThreshold, 0.0f, 1.0f))
	{
		SetThreshold(dissolveThreshold);
	}
	if (ImGui::DragFloat4("EdgeColor", &dissolveEdgeColor.x, 0.1f, 0.0f, 10.0f))
	{
		SetEdgeColor(dissolveEdgeColor);
	}

	UpdateDebugUI();
	if (GetRailFollowBlend() > 0.0f && railFollowContext_.path)
	{
		float sampleDistance = railSampleDistance_;
		float railBlend = GetRailFollowBlend();
		ImGui::InputFloat3(
			"Rail Logical XYZ", &transform_.translate.x, "%.3f",
			ImGuiInputTextFlags_ReadOnly);
		ImGui::InputFloat(
			"Rail Sample Distance", &sampleDistance, 0.0f, 0.0f, "%.3f",
			ImGuiInputTextFlags_ReadOnly);
		ImGui::InputFloat(
			"Rail Follow Blend", &railBlend, 0.0f, 0.0f, "%.3f",
			ImGuiInputTextFlags_ReadOnly);
	}

	ImGui::End();
#endif

	UpdateObjectTransform();
	Dict::ParticleManager::GetInstance()->UpdateParticleParent(
		particleParentHandle_, object3d_->GetWorldTransform()->GetWorldMatrix());
	const Dict::Vector3 currentWorldPosition = GetWorldPosition();
	if (hasWorldVelocitySample_ && deltaTime_ > kTimeEpsilon_)
	{
		worldVelocity_ = (currentWorldPosition - previousWorldPosition) / deltaTime_;
	}
	else
	{
		worldVelocity_ = {};
	}
	hasWorldVelocitySample_ = true;

#ifdef _DEBUG
	if (GetRailFollowBlend() > 0.0f && railFollowContext_.path)
	{
		Dict::DebugDrawManager::GetInstance()->AddLine(
			railCenterWorldPosition_, currentWorldPosition,
			{ 0.2f, 1.0f, 0.4f, 1.0f });
	}
#endif

	UpdateAfterTransform();

	if (damageTimer_ > 0.0f)
	{
		damageTimer_ -= Dict::kDeltaTime;
	}
	if (damageTimer_ < 0.0f)
	{
		damageTimer_ = 0.0f;
		// isPlayHitSE_ = false;
	}

	collider_->SetWorldPosition(GetWorldPosition());

}

void Enemy::Draw()
{
	object3d_->SetPsoName(psoName_);
	object3d_->SetBlendMode(blendMode_);
	object3d_->SetFillMode(fillMode_);
	auto psoSet = Dict::PSOManager::GetInstance()->GetPSOData(psoName_, blendMode_, fillMode_);

	// パイプラインステートとルートシグネチャをセット
	Dict::DirectXBase::GetInstance()->GetCommandList()->SetPipelineState(psoSet.pipelineState.Get());
	Dict::DirectXBase::GetInstance()->GetCommandList()->SetGraphicsRootSignature(psoSet.rootSignature.Get());

	// 形状を設定。PS0に設定しているものとはまた別。同じものを設定すると考えておけば良い
	Dict::DirectXBase::GetInstance()->GetCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	if (psoName_ == "Environment")
	{
		Dict::SrvManager::GetInstance()->SetGraphicsRootDescriptorTable(
			5, environmentTextureIndex_);
	}

	Dict::DissolveManager::GetInstance()->SetCbufferDissolveResource(6, dissolveParams_);
	Dict::DissolveManager::GetInstance()->SetCbufferMaskTexture(7, 1);

	if (isDraw_)
	{
		DrawBody();
		DrawAdditional();
	}
#ifdef _DEBUG
	if (Dict::DebugDrawManager::GetInstance()->IsCollisionDebugDrawEnabled())
	{
		collider_->DrawDebug({ 1.0f, 0.0f, 1.0f, 1.0f });
		DrawAdditionalDebug();
	}
#endif
}

void Enemy::Finalize()
{
	if (particleParentHandle_.IsValid())
	{
		Dict::ParticleManager::GetInstance()->UnregisterParticleParent(
			particleParentHandle_);
		particleParentHandle_ = {};
	}
}

void Enemy::OnCollision(
	Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact)
{
	if (other->GetAttribute() == static_cast<uint32_t>(Dict::CollisionAttribute::Player))
	{
		OnPlayerCollision();
		return;
	}

	// Player本体の近接攻撃はPlayer::OnCollisionで一度だけ処理する。
	// 同じPlayerAttack属性を持つ弾は、従来どおり下の処理でダメージを受ける。
	if (other->GetAttribute() == static_cast<uint32_t>(Dict::CollisionAttribute::PlayerAttack) &&
		dynamic_cast<Player*>(other->GetOwner()) != nullptr)
	{
		return;
	}

	if (damageTimer_ == 0.0f && other->GetDamage() > 0)
	{
		Damage(other->GetDamage(), contact.position);
		damageTimer_ = kDamageInvincible_;
		//PlaySEHit();
	}
	if (hitPoint_ <= 0)
	{
		BeginDeathEffect();
		//PlaySEDead();
	}
}

void Enemy::Damage(int damage, const Dict::Vector3& hitPosition)
{
	const int previousHP = hitPoint_;

	hitPoint_ -= damage;

	if (hitPoint_ < 0)
	{
		hitPoint_ = 0;
	}
	if (hitPoint_ == 0)
	{
		BeginDeathEffect();
	}

	if (hitPoint_ == previousHP)
	{
		return;
	}

	const Dict::Vector3 localContactPosition = Dict::TransformPosition(
		hitPosition, Dict::Inverse(object3d_->GetWorldTransform()->GetWorldMatrix()));
	// コライダー表面はモデル表面より外側にあるため、敵原点側へ寄せて
	// ビルボードのヒットエフェクトが手前に浮いて見えるのを抑える。
	const Dict::Vector3 localHitPosition =
		localContactPosition * kHitEffectPositionRatio_;
	slashEmitter_->SetTranslate(localHitPosition);
	slashEmitter_->EmitSlash(
		{ 1.0f, 1.0f, 1.0f, 1.0f }, 2.0f, kHitCircleDuration_);
	SpawnHitCircle(localHitPosition);

	if (eventBus_)
	{
		eventBus_->Publish(EnemyHPChangeEvent
			{
				.enemyID = enemyID_,
				.currentHitPoint = hitPoint_,
				.previousHitPoint = previousHP,
				.maxHitPoint = maxHitPoint_
			}
		);
	}
}

void Enemy::InitializeSpecific(const EnemyCreateConfig& config)
{
	(void)config;
}

void Enemy::UpdateBehavior(const float& deltaTime)
{
	(void)deltaTime;
}

void Enemy::UpdateAfterTransform()
{
}

void Enemy::StartDefeatedSequence()
{
	dissolveParams_.threshold = 0.0f;
	dissolveParams_.edgeColor = { 2.0f, 0.0f, 2.0f, 1.0f };
}

void Enemy::UpdateDefeatedSequence(float deltaTime)
{
	deathEffectElapsedTime_ += deltaTime;
	dissolveParams_.threshold = GetDeathEffectProgress();
	ApplyVisualColor();
	if (deathEffectElapsedTime_ >= kDeathEffectDuration_)
	{
		FinishDefeatedSequenceAndRemove();
	}
}

void Enemy::UpdateDebugUI()
{
}

void Enemy::DrawBody()
{
	object3d_->Draw();
}

void Enemy::DrawAdditional()
{
}

void Enemy::DrawAdditionalDebug()
{
}

void Enemy::OnPlayerCollision()
{
}

void Enemy::SetAttackChargeProgress(float progress)
{
	attackChargeProgress_ = std::clamp(progress, 0.0f, 1.0f);
}

void Enemy::ApplyVisualColor(float alphaScale)
{
	if (isDeathEffectActive_)
	{
		const float progress = GetDeathEffectProgress();
		const Dict::Vector4 magenta = { 1.0f, 0.0f, 1.0f, 1.0f };
		Dict::Vector4 color = {
			baseColor_.x + (magenta.x - baseColor_.x) * progress,
			baseColor_.y + (magenta.y - baseColor_.y) * progress,
			baseColor_.z + (magenta.z - baseColor_.z) * progress,
			baseColor_.w * (1.0f - progress) * alphaScale
		};
		object3d_->SetColor(color);
		return;
	}

	Dict::Vector4 color = baseColor_;
	color.x += (1.0f - color.x) * attackChargeProgress_;
	color.y *= 1.0f - attackChargeProgress_;
	color.z *= 1.0f - attackChargeProgress_;
	color.w *= alphaScale;
	object3d_->SetColor(color);
}

void Enemy::SpawnHitCircle(const Dict::Vector3& localHitPosition)
{
	Dict::ParticleManager::GetInstance()->EmitParticle(
		"enemy_hit_ring",
		{ { 0.2f, 0.2f, 0.2f }, {}, localHitPosition },
		{},
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		kHitCircleDuration_,
		particleParentHandle_);
}

void Enemy::BeginDeathEffect()
{
	if (isDead_ || isDeathEffectActive_ || isRemove_)
	{
		return;
	}

	isDead_ = true;
	isDeathEffectActive_ = true;
	deathEffectElapsedTime_ = 0.0f;
	collider_->SetDamage(0);
	StartDefeatedSequence();
}

void Enemy::FinishDefeatedSequenceAndRemove()
{
	isDeathEffectActive_ = false;
	isRemove_ = true;
}

float Enemy::GetDeathEffectProgress() const
{
	return std::clamp(
		deathEffectElapsedTime_ / kDeathEffectDuration_, 0.0f, 1.0f);
}

void Enemy::UpdateCameraFade()
{
	const Dict::Vector3 cameraPosition =
		Dict::CameraManager::GetInstance()->GetCameraWorldPosition();
	const float distance = Dict::Length(GetWorldPosition() - cameraPosition);
	const float nearDistance = std::min(fadeNearDistance_, fadeFarDistance_);
	const float farDistance = std::max(fadeNearDistance_, fadeFarDistance_);
	const float range =
		std::max(farDistance - nearDistance, kDirectionEpsilon_);
	const float fade = std::clamp((distance - nearDistance) / range, 0.0f, 1.0f);
	ApplyVisualColor(minimumAlpha_ + (1.0f - minimumAlpha_) * fade);
}

const Dict::Vector3 Enemy::GetWorldPosition() const
{
	
	Dict::Matrix4x4 worldMatrix = object3d_->GetWorldTransform()->GetWorldMatrix();
	
	// ワールド座標を入れる変数
	Dict::Vector3 worldPos;
	// ワールド行列の平行移動成分を取得（ワールド座標）
	worldPos.x = worldMatrix.m[3][0];
	worldPos.y = worldMatrix.m[3][1];
	worldPos.z = worldMatrix.m[3][2];

	return worldPos;
}

Dict::Vector3 Enemy::GetPlayerLocalPosition() const
{
	const Dict::WorldTransform* parent = object3d_->GetWorldTransform()->GetParent();
	if (!parent)
	{
		return playerWorldPosition_;
	}
	return Dict::TransformPosition(playerWorldPosition_, Dict::Inverse(parent->GetWorldMatrix()));
}

const Dict::Vector3 Enemy::GetWorldRotate() const
{
	Dict::Matrix4x4 worldMatrix = object3d_->GetWorldTransform()->GetWorldMatrix();

	Dict::Vector3 worldRotEuler;
	// 行列からエウラー角を計算する（一般的な公式に基づく抽出）
	// ※アークサイン等を使うため、XYZの回転順序に依存します
	worldRotEuler.y = std::asin(-worldMatrix.m[0][2]);
	if (std::cos(worldRotEuler.y) > kDirectionEpsilon_) {
		worldRotEuler.x = std::atan2(worldMatrix.m[1][2], worldMatrix.m[2][2]);
		worldRotEuler.z = std::atan2(worldMatrix.m[0][1], worldMatrix.m[0][0]);
	} else {
		worldRotEuler.x = std::atan2(-worldMatrix.m[2][1], worldMatrix.m[1][1]);
		worldRotEuler.z = 0.0f;
	}

	return worldRotEuler;
}

void Enemy::SetParent(Dict::WorldTransform* worldTransform)
{
	object3d_->SetParent(worldTransform);
	UpdateObjectTransform();
	Dict::ParticleManager::GetInstance()->UpdateParticleParent(
		particleParentHandle_, object3d_->GetWorldTransform()->GetWorldMatrix());
}

void Enemy::UpdateObjectTransform()
{
	Dict::EulerTransform renderTransform = transform_;
	renderTransform.rotate += GetVisualRotationOffset();
	object3d_->SetTransform(renderTransform);
	Dict::Matrix4x4 railLocalMatrix{};
	if (BuildRailFollowLocalMatrix(railLocalMatrix))
	{
		object3d_->Update(&railLocalMatrix);
		return;
	}
	object3d_->Update();
}

bool Enemy::BuildRailFollowLocalMatrix(Dict::Matrix4x4& localMatrix)
{
	const float railBlend = std::clamp(GetRailFollowBlend(), 0.0f, 1.0f);
	if (railBlend <= 0.0f || !railFollowContext_.path)
	{
		return false;
	}

	// 敵の論理座標はbattleWorldTransform基準なので、カメラ位置を直接Z=0に
	// すると戦闘空間原点（通常は約22.5m前方）との分だけPlayerとずれる。
	// 現在の親原点をビュー位置の接線へ射影し、その距離をレールZへ加える。
	const RailFrame viewerFrame =
		railFollowContext_.path->GetFrame(railFollowContext_.viewerDistance);
	const Dict::Vector3 viewerCenter =
		viewerFrame.position + railFollowContext_.pathWorldOffset;
	float battleOriginDistance = 0.0f;
	const Dict::WorldTransform* parent = object3d_->GetWorldTransform()->GetParent();
	if (parent)
	{
		const Dict::Vector3 parentPosition =
		{
			parent->GetWorldMatrix().m[3][0],
			parent->GetWorldMatrix().m[3][1],
			parent->GetWorldMatrix().m[3][2]
		};
		battleOriginDistance = Dict::Dot(
			parentPosition - viewerCenter, viewerFrame.tangent);
	}

	railSampleDistance_ = std::max(
		0.0f,
		railFollowContext_.viewerDistance + battleOriginDistance +
		transform_.translate.z);
	const RailFrame frame = railFollowContext_.path->GetFrame(railSampleDistance_);

	Dict::Matrix4x4 railWorldMatrix = Dict::MakeIdentity4x4();
	railWorldMatrix.m[0][0] = frame.normal.x;
	railWorldMatrix.m[0][1] = frame.normal.y;
	railWorldMatrix.m[0][2] = frame.normal.z;
	railWorldMatrix.m[1][0] = frame.binormal.x;
	railWorldMatrix.m[1][1] = frame.binormal.y;
	railWorldMatrix.m[1][2] = frame.binormal.z;
	railWorldMatrix.m[2][0] = frame.tangent.x;
	railWorldMatrix.m[2][1] = frame.tangent.y;
	railWorldMatrix.m[2][2] = frame.tangent.z;
	railWorldMatrix.m[3][0] = frame.position.x + railFollowContext_.pathWorldOffset.x;
	railWorldMatrix.m[3][1] = frame.position.y + railFollowContext_.pathWorldOffset.y;
	railWorldMatrix.m[3][2] = frame.position.z + railFollowContext_.pathWorldOffset.z;

	railCenterWorldPosition_ =
		{ railWorldMatrix.m[3][0], railWorldMatrix.m[3][1], railWorldMatrix.m[3][2] };
	const Dict::Vector3 renderRotation =
		transform_.rotate + GetVisualRotationOffset();
	const Dict::Matrix4x4 logicalOffsetMatrix = Dict::MakeAffineMatrix(
		{ 1.0f, 1.0f, 1.0f }, renderRotation,
		{ transform_.translate.x, transform_.translate.y, 0.0f });
	const Dict::Matrix4x4 enemyWorldMatrix = logicalOffsetMatrix * railWorldMatrix;
	const Dict::Matrix4x4 railLocalMatrix =
		parent ? enemyWorldMatrix * Dict::Inverse(parent->GetWorldMatrix()) : enemyWorldMatrix;
	const Dict::Vector3 railLocalPosition =
	{
		railLocalMatrix.m[3][0],
		railLocalMatrix.m[3][1],
		railLocalMatrix.m[3][2]
	};
	const Dict::Quaternion railLocalRotation = Dict::MakeFromMatrix(railLocalMatrix);
	const Dict::Quaternion battleLocalRotation = Dict::MakeFromEuler(renderRotation);
	const Dict::Vector3 blendedPosition =
		Dict::Lerp(transform_.translate, railLocalPosition, railBlend);
	const Dict::Quaternion blendedRotation =
		Dict::Slerp(battleLocalRotation, railLocalRotation, railBlend);
	localMatrix = Dict::MakeAffineMatrix(
		transform_.scale, blendedRotation, blendedPosition);
	return true;
}

bool Enemy::TryGetRailWorldPositionAtLogicalZ(
	float logicalZ, Dict::Vector3& worldPosition) const
{
	if (!railFollowContext_.path)
	{
		return false;
	}

	const RailFrame viewerFrame =
		railFollowContext_.path->GetFrame(railFollowContext_.viewerDistance);
	const Dict::Vector3 viewerCenter =
		viewerFrame.position + railFollowContext_.pathWorldOffset;
	float battleOriginDistance = 0.0f;
	const Dict::WorldTransform* parent = object3d_->GetWorldTransform()->GetParent();
	if (parent)
	{
		const Dict::Vector3 parentPosition =
		{
			parent->GetWorldMatrix().m[3][0],
			parent->GetWorldMatrix().m[3][1],
			parent->GetWorldMatrix().m[3][2]
		};
		battleOriginDistance = Dict::Dot(
			parentPosition - viewerCenter, viewerFrame.tangent);
	}

	const float sampleDistance = std::max(
		0.0f,
		railFollowContext_.viewerDistance + battleOriginDistance + logicalZ);
	const RailFrame frame = railFollowContext_.path->GetFrame(sampleDistance);
	worldPosition =
		frame.position + railFollowContext_.pathWorldOffset +
		frame.normal * transform_.translate.x +
		frame.binormal * transform_.translate.y;
	return true;
}
