#define NOMINMAX
#include "Player.h"
#include "Logger.h"
#include "TextureManager.h"
#include "SrvManager.h"
#include "InputManager.h"
#include "Bullet.h"
#include "BulletManager.h"
#include "CameraManager.h"
#include "DebugDrawManager.h"
#include "PlayerEvent.h"
#include "enemy/Enemy.h"

#include <cmath>
#include <limits>

#include "Dict_Engine/tool/effect/DissolveManager.h"
#include "time/DeltaTimeManager.h"
#include "PostEffectManager.h"
#include "SceneManager.h"

#include "PrimitiveManager.h"
#include "ParticleManager.h"

namespace
{
	// Title presentation transform
	const Dict::Vector3 kTitlePlayerRotation = { Dict::pi / 2.0f, 0.0f, 0.0f };
	const Dict::Vector3 kTitlePlayerPosition = { 0.0f, 0.0f, -2.0f };
	const Dict::Vector3 kTitleRightHandScale = { 0.35f, 0.35f, 0.35f };
	const Dict::Vector3 kTitleRightHandRotation = { 0.0f, -1.84f, 0.05f };
	const Dict::Vector3 kTitleRightHandPosition = { 1.2f, 0.0f, 0.0f };
	const Dict::Vector3 kTitleLeftHandScale = { 0.35f, 0.35f, 0.35f };
	const Dict::Vector3 kTitleLeftHandRotation = { 0.0f, 1.84f, -0.05f };
	const Dict::Vector3 kTitleLeftHandPosition = { -1.2f, 0.0f, 0.0f };

	// Player material tuning
	const float kPlayerEnvironmentCoefficient = 0.2f;
	const float kPlayerShininess = 32.0f;
	const float kPlayerSpecularStrength = 0.25f;

	// Gameplay hand transforms
	const Dict::Vector3 kMeleeHandScale = { 0.35f, 0.35f, 0.35f };
	const Dict::Vector3 kMeleeHandPosition = { 0.8f, 0.0f, 0.5f };
	const Dict::Vector3 kLeftHandScale = { 0.35f, 0.35f, 0.35f };
	const Dict::Vector3 kLeftHandPosition = { -1.4f, 0.0f, 0.0f };

	// Player collision tuning
	const Dict::Vector3 kPlayerColliderSize = { 2.0f, 2.0f, 2.0f };
	const float kMeleeColliderRadius = 2.0f;

	// Melee follow-up presentation
	const Dict::Vector3 kMeleeFollowUpEffectScale = { 0.75f, 0.75f, 0.75f };
	const Dict::Vector4 kMeleeFollowUpEffectColor = { 2.0f, 2.0f, 2.0f, 0.0f };

	// Avoid effect tuning
	const Dict::PrimitiveManager::RingConfig kAvoidRingConfig = []
	{
		Dict::PrimitiveManager::RingConfig config;
		config.segments = 32;
		config.innerRadius = 1.5f;
		config.outerRadius = 2.0f;
		config.innerColor = { 0.0f, 1.0f, 1.0f, 0.2f };
		config.outerColor = { 0.0f, 5.0f, 5.0f, 1.0f };
		config.uvScaleU = 2.0f;
		config.uvScaleV = 0.1f;
		config.endAngle = 2.0f * Dict::pi;
		config.alphaFade.startFadeRange = 0.1f;
		config.alphaFade.endFadeRange = 0.1f;
		return config;
	}();
	const Dict::Vector3 kAvoidParticleStartScale = { 0.35f, 0.35f, 0.35f };
	const Dict::Vector3 kAvoidParticleEndScale = { 2.5f, 2.5f, 2.5f };
	const float kAvoidParticleLifeTime = 0.35f;

	// Charge effect tuning
	const Dict::PrimitiveManager::RingConfig kChargeRingConfig = []
	{
		Dict::PrimitiveManager::RingConfig config;
		config.segments = 48;
		config.doubleSided = true;
		config.innerRadius = 1.7f;
		config.outerRadius = 2.2f;
		config.innerColor = { 0.0f, 0.2f, 1.0f, 1.0f };
		config.outerColor = { 0.0f, 0.8f, 5.0f, 1.0f };
		return config;
	}();
	const Dict::Vector4 kChargeRingColor = { 0.0f, 0.4f, 3.0f, 1.0f };

	// Damage feedback tuning
	const float kDefeatShakeDuration = 0.45f;
	const float kDefeatShakeMagnitude = 0.8f;
	const float kDamageShakeDuration = 0.25f;
	const float kDamageShakeMagnitude = 0.35f;
}

class IPlayerModeStrategy
{
public:
	virtual ~IPlayerModeStrategy() = default;

	virtual void Initialize(Player&) {}
	virtual bool Update(Player& player, float)
	{
		player.UpdatePresentationObjects();
		return true;
	}
	virtual void SetOpacity(Player&, float) {}
	virtual std::unique_ptr<IPlayerModeStrategy> FinishStageEntry(Player&)
	{
		return nullptr;
	}
	virtual std::unique_ptr<IPlayerModeStrategy> CreateStageClearMode(
		Player& player);
};

class GameplayPlayerModeStrategy final : public IPlayerModeStrategy
{
public:
	bool Update(Player&, float) override { return false; }
};

class TitleFallingPlayerModeStrategy final : public IPlayerModeStrategy
{
public:
	void Initialize(Player& player) override
	{
		player.transform_.rotate = kTitlePlayerRotation;
		player.transform_.translate = kTitlePlayerPosition;

		player.meleeHandTransform_.scale = kTitleRightHandScale;
		player.meleeHandTransform_.rotate = kTitleRightHandRotation;
		player.meleeHandTransform_.translate = kTitleRightHandPosition;

		player.leftHandTransform_.scale = kTitleLeftHandScale;
		player.leftHandTransform_.rotate = kTitleLeftHandRotation;
		player.leftHandTransform_.translate = kTitleLeftHandPosition;
	}

	void SetOpacity(Player& player, float opacity) override
	{
		player.ApplyPresentationOpacity(opacity);
	}
};

class StageEntryPlayerModeStrategy final : public IPlayerModeStrategy
{
public:
	void SetOpacity(Player& player, float opacity) override
	{
		player.ApplyPresentationOpacity(opacity);
	}

	std::unique_ptr<IPlayerModeStrategy> FinishStageEntry(
		Player& player) override
	{
		player.ApplyPresentationOpacity(1.0f);
		player.CompleteStageEntryTransition();
		return std::make_unique<GameplayPlayerModeStrategy>();
	}
};

class StageClearPlayerModeStrategy final : public IPlayerModeStrategy
{
public:
	std::unique_ptr<IPlayerModeStrategy> CreateStageClearMode(
		Player&) override
	{
		return nullptr;
	}
};

std::unique_ptr<IPlayerModeStrategy>
IPlayerModeStrategy::CreateStageClearMode(Player& player)
{
	player.PrepareStageClearTransition();
	return std::make_unique<StageClearPlayerModeStrategy>();
}

namespace
{
	std::unique_ptr<IPlayerModeStrategy> CreatePlayerModeStrategy(
		Player::Mode mode)
	{
		switch (mode)
		{
		case Player::Mode::Gameplay:
			return std::make_unique<GameplayPlayerModeStrategy>();
		case Player::Mode::TitleFalling:
			return std::make_unique<TitleFallingPlayerModeStrategy>();
		case Player::Mode::StageEntry:
			return std::make_unique<StageEntryPlayerModeStrategy>();
		case Player::Mode::StageClear:
			return std::make_unique<StageClearPlayerModeStrategy>();
		}
		return std::make_unique<GameplayPlayerModeStrategy>();
	}
}

Player::Player()
	: modeStrategy_(std::make_unique<GameplayPlayerModeStrategy>())
{
}

Player::~Player() = default;

void Player::Initialize(Mode mode)
{
	modeStrategy_ = CreatePlayerModeStrategy(mode);
	deltaTime_ = 1.0f / 60.0f; // 仮の値。実際のゲームループで更新されるべ

	Dict::PSOManager::GetInstance()->RegisterSkinningPSO();
	Dict::PSOManager::GetInstance()->RegisterSkinningComputePSO();
	Dict::PSOManager::GetInstance()->CreateLightingDissolvePSO();

	Dict::ModelManager::GetInstance()->LoadModel("", "sphere.obj");
	Dict::ModelManager::GetInstance()->LoadModel("player", "player.obj");
	Dict::ModelManager::GetInstance()->LoadModel("Animation", "walk.gltf");
	Dict::ModelManager::GetInstance()->LoadModel("RightHand", "RightHand.obj");
	Dict::ModelManager::GetInstance()->LoadModel("LeftHand", "LeftHand.obj");
	Dict::ModelManager::GetInstance()->LoadModel("playerBullet", "playerBullet.obj");

	Dict::ModelManager::GetInstance()->LoadModel("Player", "Player.gltf");

	animatedModelAsset_ = Dict::CreateAnimatedModelAsset("Player", "Player.gltf");

	object3d_ = std::make_unique<Dict::AnimatedObject3d>();
	object3d_->Initialize(animatedModelAsset_);
	object3d_->SetModel("Player.gltf");
	PlayDefaultAnimation();
	object3d_->SetEnvironmentCoefficient(kPlayerEnvironmentCoefficient);
	object3d_->SetShininess(kPlayerShininess);
	object3d_->SetSpecularStrength(kPlayerSpecularStrength);
	particleParentHandle_ =
		Dict::ParticleManager::GetInstance()->RegisterParticleParent();
	effectSpaceParticleParentHandle_ =
		Dict::ParticleManager::GetInstance()->RegisterParticleParent();

	objectMeleeHand_ = std::make_unique<Dict::Object3d>();
	objectMeleeHand_->Initialize();
	objectMeleeHand_->SetModel("RightHand.obj");
	objectMeleeHand_->SetPsoName("LightingDissolve");
	objectMeleeHand_->SetEnvironmentCoefficient(kPlayerEnvironmentCoefficient);
	objectMeleeHand_->SetShininess(kPlayerShininess);
	objectMeleeHand_->SetSpecularStrength(kPlayerSpecularStrength);
	objectMeleeHand_->SetParent(object3d_->GetWorldTransform());
	meleeHandTransform_.scale = kMeleeHandScale;
	meleeHandTransform_.rotate = { 0.0f, Dict::pi, 0.0f };
	meleeHandTransform_.translate = kMeleeHandPosition;

	objectLeftHand_ = std::make_unique<Dict::Object3d>();
	objectLeftHand_->Initialize();
	objectLeftHand_->SetModel("LeftHand.obj");
	objectLeftHand_->SetPsoName("LightingDissolve");
	objectLeftHand_->SetEnvironmentCoefficient(kPlayerEnvironmentCoefficient);
	objectLeftHand_->SetShininess(kPlayerShininess);
	objectLeftHand_->SetSpecularStrength(kPlayerSpecularStrength);
	objectLeftHand_->SetParent(object3d_->GetWorldTransform());
	leftHandTransform_.scale = kLeftHandScale;
	leftHandTransform_.rotate = { 0.0f, 0.0f, -Dict::pi / 2.0f };
	leftHandTransform_.translate = kLeftHandPosition;

	objectMeleeFollowUpEffect_ = std::make_unique<Dict::Object3d>();
	objectMeleeFollowUpEffect_->Initialize();
	objectMeleeFollowUpEffect_->SetModel("playerBullet.obj");
	objectMeleeFollowUpEffect_->SetEnableLighting(false);
	objectMeleeFollowUpEffect_->SetBlendMode(Dict::PSOManager::BlendMode::Add);
	objectMeleeFollowUpEffect_->SetColor(kMeleeFollowUpEffectColor);
	meleeFollowUpEffectTransform_.scale = kMeleeFollowUpEffectScale;
	meleeFollowUpEffectTransform_.rotate = { 0.0f, 0.0f, 0.0f };
	meleeFollowUpEffectTransform_.translate = {};

	/*animation_ = LoadAnimationFile("Animation", "walk.gltf");
	animationTime = 0.0f;

	skeleton_ = CreateSkeleton(object3d_->GetModel()->GetRootNode(0));

	skinCluster_ = CreateSkinCluster(skeleton_, object3d_->GetModel()->GetMesh(0), skinClusterHeap_);*/

	collider_ = std::make_unique<Dict::Collider>();
	collider_->SetOwner(this);
	collider_->SetShape(Dict::ColliderShape::AABB);
	collider_->SetSize(kPlayerColliderSize);
	collider_->SetAttribute(Dict::CollisionAttribute::Player);
	collider_->SetMask(Dict::CollisionAttribute::Player);

	colliderAttack_ = std::make_unique<Dict::Collider>();
	colliderAttack_->SetOwner(this);
	colliderAttack_->SetOnCollision(
		[this](Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact)
		{ OnCollision(self, other, contact); });
	colliderAttack_->SetRadius(kMeleeColliderRadius);
	colliderAttack_->SetAttribute(Dict::CollisionAttribute::PlayerAttack);
	colliderAttack_->SetMask(Dict::CollisionAttribute::Player);
	colliderAttack_->SetDamage(kMeleeDamage_);

	transform_.scale = { 1.0f, 1.0f, 1.0f };
	transform_.rotate = { 0.0f, 0.0f, 0.0f };
	transform_.translate = GetGameplayInitialPosition();
	modeStrategy_->Initialize(*this);

	hitPoint_ = kMaxHitPoint;

	dissolveParams_.threshold = 0.0f;
	dissolveParams_.edgeColor = { 0.5f, 0.5f, 2.0f, 1.0f };

	justAvoidDarken_ = std::make_unique<JustAvoidDarken>(
		SceneManager::GetInstance()->GetPostEffectController());

	Dict::PrimitiveManager::GetInstance()->CreateRing("ring_avoid", kAvoidRingConfig);

	Dict::PrimitiveManager::GetInstance()->CreateRing("ring_charge", kChargeRingConfig);

	Dict::ParticleManager::GetInstance()->CreateParticleGroup("ring_avoid", "gradationLine.png");
	Dict::ParticleManager::GetInstance()->SetModel("ring_avoid", "ring_avoid");
	Dict::ParticleManager::GetInstance()->SetIsMoveAccelerationField("ring_avoid", false);
	Dict::ParticleManager::GetInstance()->SetIsBillboard("ring_avoid", true);
	Dict::ParticleManager::GetInstance()->SetScaleOverLife(
		"ring_avoid", kAvoidParticleStartScale, kAvoidParticleEndScale);
	Dict::ParticleManager::GetInstance()->SetParticleLifeTime(
		"ring_avoid", kAvoidParticleLifeTime);

	Dict::ParticleManager::GetInstance()->CreateParticleGroup(
		"ring_bullet_parry", "gradationLine.png");
	Dict::ParticleManager::GetInstance()->SetModel(
		"ring_bullet_parry", "ring_avoid");
	Dict::ParticleManager::GetInstance()->SetIsMoveAccelerationField(
		"ring_bullet_parry", false);
	Dict::ParticleManager::GetInstance()->SetIsBillboard(
		"ring_bullet_parry", true);
	Dict::ParticleManager::GetInstance()->SetScaleOverLife(
		"ring_bullet_parry", { 0.25f, 0.25f, 0.25f }, { 1.8f, 1.8f, 1.8f });
	Dict::ParticleManager::GetInstance()->SetParticleLifeTime(
		"ring_bullet_parry", 0.2f);
	Dict::ParticleManager::GetInstance()->SetBlendMode(
		"ring_bullet_parry", Dict::PSOManager::BlendMode::Add);

	Dict::PrimitiveManager::RingConfig hitRingConfig;
	hitRingConfig.segments = 48;
	hitRingConfig.innerRadius = 0.72f;
	hitRingConfig.outerRadius = 1.0f;
	hitRingConfig.innerColor = { 1.0f, 0.0f, 0.0f, 0.35f };
	hitRingConfig.outerColor = { 1.0f, 0.0f, 0.0f, 1.0f };
	hitRingConfig.doubleSided = true;
	Dict::PrimitiveManager::GetInstance()->CreateRing("ring_player_hit", hitRingConfig);

	Dict::ParticleManager::GetInstance()->CreateParticleGroup(
		"ring_player_hit", "gradationLine.png");
	Dict::ParticleManager::GetInstance()->SetModel("ring_player_hit", "ring_player_hit");
	Dict::ParticleManager::GetInstance()->SetIsMoveAccelerationField(
		"ring_player_hit", false);
	Dict::ParticleManager::GetInstance()->SetIsBillboard("ring_player_hit", true);
	Dict::ParticleManager::GetInstance()->SetLockToParentOrigin("ring_player_hit", true);
	Dict::ParticleManager::GetInstance()->SetScaleOverLife(
		"ring_player_hit", { 0.2f, 0.2f, 0.2f }, { 2.0f, 2.0f, 2.0f });
	Dict::ParticleManager::GetInstance()->SetParticleLifeTime("ring_player_hit", 0.25f);
	Dict::ParticleManager::GetInstance()->SetBlendMode("ring_player_hit", Dict::PSOManager::BlendMode::Add);

	justAvoidEmitter_ = std::make_unique<Dict::ParticleEmitter>();
	justAvoidEmitter_->Initialize("ring_avoid",
		{ {1.0f, 2.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} }, 1, 0.1f);
	justAvoidEmitter_->SetParentHandle(effectSpaceParticleParentHandle_);

	objectChargeRing_ = std::make_unique<Dict::Object3d>();
	objectChargeRing_->Initialize();
	objectChargeRing_->SetModel("ring_charge");
	objectChargeRing_->SetEnableLighting(false);
	objectChargeRing_->SetColor(kChargeRingColor);
	objectChargeRing_->SetBlendMode(Dict::PSOManager::BlendMode::Add);
	chargeRingTransform_.scale = { 1.0f, 1.0f, 1.0f };
	chargeRingTransform_.rotate = { 0.0f, 0.0f, 0.0f };
	chargeRingTransform_.translate = { 0.0f, 0.0f, 0.0f };

	ChangeState(std::make_unique<PlayerIdleState>());
}

void Player::EventDispatch()
{
	eventBus_->Publish(PlayerHPChangeEvent
		{
			.currentHitPoint = hitPoint_,
			.previousHitPoint = hitPoint_,
			.maxHitPoint = kMaxHitPoint
		}
	);

	eventBus_->Dispatch();
}

void Player::Update(const float& deltaTime)
{
	UpdateParentWorldVelocity(deltaTime);

	if (modeStrategy_->Update(*this, deltaTime))
	{
		return;
	}

	deltaTime_ = Dict::DeltaTimeManager::GetInstance()->GetDeltaTime(Dict::DeltaTimeGroup::Player);
	if (isGameOverSequenceActive_)
	{
		UpdateGameOverSequence(deltaTime_);
		return;
	}

	IInputHandler* handler = inputAdapter_.GetHandler();
	if (handler->IsActionPressed(InputAction::LockOn))
	{
		// 押した瞬間だけ対象を決定する。
		// 押し続けている間は最近敵が変わっても対象を切り替えない。
		if (!isLockOnHeld_)
		{
			LockOn();
		}
		isLockOnHeld_ = true;
		UpdateLockOn();
	} else
	{
		ClearLockOn();
		isLockOnHeld_ = false;
	}

	state_->Update(this, deltaTime_);

	transform_.translate += velocity_ * deltaTime_;
	/*transform_.rotate += (targetRoll_ - transform_.rotate) * 0.1f;*/

	justAvoidEmitter_->SetTranslate(
		parentTransform_ ? transform_.translate : GetWorldPosition());

#ifdef _DEBUG
	ImGui::Begin("PlayerSetting");
	bool isDraw = isDraw_;
	if (ImGui::Checkbox("DrawPlayer", &isDraw))
	{
		isDraw_ = isDraw;
	}

	Dict::EulerTransform transform = transform_;
	if (ImGui::DragFloat3("Scale", &transform.scale.x, 0.1f))
	{
		transform_ = transform;
	}
	if (ImGui::DragFloat3("Rotate", &transform.rotate.x, 0.1f))
	{
		transform_ = transform;
	}
	if (ImGui::DragFloat3("Translate", &transform.translate.x, 0.1f))
	{
		transform_ = transform;
	}
	ImGui::InputFloat3 ("Velocity", &velocity_.x, "%.3f", ImGuiInputTextFlags_ReadOnly);
	ImGui::InputFloat3(
		"ParentWorldVelocity", &parentWorldVelocity_.x, "%.3f",
		ImGuiInputTextFlags_ReadOnly);
	Dict::Vector3 worldPosition = GetWorldPosition();
	ImGui::InputFloat3 ("WorldPosition", &worldPosition.x, "%.3f", ImGuiInputTextFlags_ReadOnly);
	Dict::Vector3 worldRotate = GetWorldRotate();
	ImGui::InputFloat3 ("WorldRotate", &worldRotate.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

	Dict::MaterialInstance* playerMaterial = object3d_->GetMaterial(0);
	float environmentCoefficient = playerMaterial->GetEnvironmentCoefficient();
	if (ImGui::SliderFloat(
		"Environment Coefficient##Player",
		&environmentCoefficient, 0.0f, 1.0f))
	{
		object3d_->SetEnvironmentCoefficient(environmentCoefficient);
		objectMeleeHand_->SetEnvironmentCoefficient(environmentCoefficient);
		objectLeftHand_->SetEnvironmentCoefficient(environmentCoefficient);
	}
	float shininess = playerMaterial->GetShininess();
	if (ImGui::SliderFloat("Shininess##Player", &shininess, 0.0f, 100.0f))
	{
		object3d_->SetShininess(shininess);
		objectMeleeHand_->SetShininess(shininess);
		objectLeftHand_->SetShininess(shininess);
	}
	float specularStrength = playerMaterial->GetSpecularStrength();
	if (ImGui::SliderFloat(
		"Specular Strength##Player", &specularStrength, 0.0f, 2.0f))
	{
		object3d_->SetSpecularStrength(specularStrength);
		objectMeleeHand_->SetSpecularStrength(specularStrength);
		objectLeftHand_->SetSpecularStrength(specularStrength);
	}

	ImGui::Text("PlayerState: %s", typeid(*state_).name());

	ImGui::Text("LockOnEnemyID: %d", static_cast<int>(lockOnEnemyID_));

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

	ImGui::Text("isHit: %d", GetIsHit());
	ImGui::Text("justAvoidAccept : %d", justAvoidAccept_);

	ImGui::End();
#endif

	const Dict::WorldTransform* playerParent = object3d_->GetWorldTransform()->GetParent();
	Dict::CameraManager::GetInstance()->LimitPlayerInFrustum(
		transform_.translate, playerParent ? &playerParent->GetWorldMatrix() : nullptr);

	/*animationTime += deltaTime;
	animationTime = std::fmod(animationTime, animation_.duration);*/

	/*skeletonPose_.ApplyAnimation(animation_, animationTime);
	skeletonPose_.Update();
	UpdateSkinCluster(skinCluster_, skeletonPose_);*/

	Dict::EulerTransform renderTransform = transform_;
	renderTransform.rotate.x += CalculateDamageRecoilAngle();
	object3d_->SetTransform(renderTransform);
	object3d_->Update(deltaTime);
	SyncParticleParent();
	objectMeleeHand_->SetTransform(meleeHandTransform_);
	objectMeleeHand_->Update();
	UpdateMeleeFollowUpEffect(deltaTime_);
	Dict::Matrix4x4 chargeRingBillboard = Dict::CameraManager::GetInstance()->GetMainCamera()->
		GetBillboardWorldMatrix(chargeRingTransform_.scale, chargeRingTransform_.rotate,
			GetWorldPosition());
	objectChargeRing_->Update(&chargeRingBillboard, nullptr, false);

	if (damageTimer_ > 0.0f)
	{
		damageTimer_ -= deltaTime_;
	}
	if (damageTimer_ < 0.0f)
	{
		damageTimer_ = 0.0f;
		//isPlayHitSE_ = false;
	}

	collider_->SetWorldPosition(GetWorldPosition());
	// 大型Enemyの近接停止位置まで届くよう、攻撃判定を前方へ伸ばす。
	colliderAttack_->SetWorldPosition(GetWorldPosition() + meleeAttackDirection_ * 4.0f);
}

float Player::CalculateDamageRecoilAngle() const
{
	if (damageTimer_ <= 0.0f || isGameOverSequenceActive_)
	{
		return 0.0f;
	}

	const float elapsedTime = kDamageInvincible_ - damageTimer_;
	if (elapsedTime < kDamageRecoilImpactDuration_)
	{
		const float progress = std::clamp(
			elapsedTime / kDamageRecoilImpactDuration_, 0.0f, 1.0f);
		const float eased = 1.0f - (1.0f - progress) * (1.0f - progress);
		return kDamageRecoilAngle_ * eased;
	}

	const float returnDuration =
		std::max(
			kDamageInvincible_ - kDamageRecoilImpactDuration_, kDurationEpsilon_);
	const float progress = std::clamp(
		(elapsedTime - kDamageRecoilImpactDuration_) / returnDuration,
		0.0f, 1.0f);
	const float smoothProgress = progress * progress * (3.0f - 2.0f * progress);
	return kDamageRecoilAngle_ * (1.0f - smoothProgress);
}

void Player::StartGameOverSequence()
{
	if (isGameOverSequenceActive_)
	{
		return;
	}

	isGameOverSequenceActive_ = true;
	isRemove_ = false;
	isGameOverFalling_ = false;
	gameOverSequenceTimer_ = 0.0f;
	gameOverRecoilPhase_ = GameOverRecoilPhase::Impact;
	gameOverRecoilTimer_ = 0.0f;
	gameOverRecoilStartRotationX_ = transform_.rotate.x;
	gameOverRecoilAngle_ = 0.0f;
	velocity_ = {};
	ClearLockOn();
	SetAttackColliderActive(false);
	StopChargeEffect();
	isMeleeFollowUpEffectActive_ = false;
	isMeleeHandVisible_ = false;
	damageTimer_ = 0.0f;
}

void Player::UpdateGameOverSequence(float deltaTime)
{
	if (!isGameOverSequenceActive_ || isRemove_)
	{
		return;
	}

	if (!isGameOverFalling_)
	{
		gameOverRecoilTimer_ += deltaTime;
		switch (gameOverRecoilPhase_)
		{
		case GameOverRecoilPhase::Impact:
		{
			const float progress = std::clamp(
				gameOverRecoilTimer_ / kGameOverImpactDuration_, 0.0f, 1.0f);
			const float inverse = 1.0f - progress;
			const float eased = 1.0f - inverse * inverse * inverse;
			gameOverRecoilAngle_ = kGameOverImpactAngle_ * eased;
			if (progress >= 1.0f)
			{
				gameOverRecoilAngle_ = kGameOverImpactAngle_;
				gameOverRecoilPhase_ = GameOverRecoilPhase::Deceleration;
				gameOverRecoilTimer_ = 0.0f;
			}
			break;
		}
		case GameOverRecoilPhase::Deceleration:
		{
			const float progress = std::clamp(
				gameOverRecoilTimer_ / kGameOverDecelerationDuration_,
				0.0f, 1.0f);
			const float inverse = 1.0f - progress;
			const float eased = 1.0f - inverse * inverse * inverse;
			gameOverRecoilAngle_ = std::lerp(
				kGameOverImpactAngle_, kGameOverDecelerationAngle_, eased);
			if (progress >= 1.0f)
			{
				gameOverRecoilAngle_ = kGameOverDecelerationAngle_;
				gameOverRecoilPhase_ = GameOverRecoilPhase::Gravity;
				gameOverRecoilTimer_ = 0.0f;
			}
			break;
		}
		case GameOverRecoilPhase::Gravity:
		{
			const float progress = std::clamp(
				gameOverRecoilTimer_ / kGameOverGravityDuration_, 0.0f, 1.0f);
			const float eased = progress * progress;
			gameOverRecoilAngle_ = std::lerp(
				kGameOverDecelerationAngle_, kGameOverGravityAngle_, eased);
			if (progress >= 1.0f)
			{
				gameOverRecoilAngle_ = kGameOverGravityAngle_;
				isGameOverFalling_ = true;
				gameOverSequenceTimer_ = 0.0f;
			}
			break;
		}
		}

		transform_.rotate.x =
			gameOverRecoilStartRotationX_ + gameOverRecoilAngle_;
	}
	else
	{
		gameOverSequenceTimer_ += deltaTime;
	}

	object3d_->SetTransform(transform_);
	object3d_->Update(deltaTime);
	SyncParticleParent();

	if (isGameOverFalling_ &&
		gameOverSequenceTimer_ >= kGameOverFallDuration_)
	{
		isDraw_ = false;
		isRemove_ = true;
	}
}

void Player::UpdatePresentationObjects()
{
#ifdef _DEBUG
	ImGui::Begin("Title Player Setting");
	ImGui::DragFloat3("Player Scale", &transform_.scale.x, 0.05f);
	ImGui::DragFloat3("Player Rotate", &transform_.rotate.x, 0.01f);
	ImGui::DragFloat3("Player Translate", &transform_.translate.x, 0.05f);
	ImGui::Separator();
	ImGui::DragFloat3("Right Hand Scale", &meleeHandTransform_.scale.x, 0.05f);
	ImGui::DragFloat3("Right Hand Rotate", &meleeHandTransform_.rotate.x, 0.01f);
	ImGui::DragFloat3("Right Hand Translate", &meleeHandTransform_.translate.x, 0.05f);
	ImGui::Separator();
	ImGui::DragFloat3("Left Hand Scale", &leftHandTransform_.scale.x, 0.05f);
	ImGui::DragFloat3("Left Hand Rotate", &leftHandTransform_.rotate.x, 0.01f);
	ImGui::DragFloat3("Left Hand Translate", &leftHandTransform_.translate.x, 0.05f);
	ImGui::End();
#endif

	object3d_->SetTransform(transform_);
	object3d_->Update(deltaTime_);
	SyncParticleParent();
	objectMeleeHand_->SetTransform(meleeHandTransform_);
	objectMeleeHand_->Update();
	objectLeftHand_->SetTransform(leftHandTransform_);
	objectLeftHand_->Update();
}

void Player::SetTitleOpacity(float opacity)
{
	modeStrategy_->SetOpacity(*this, opacity);
}

void Player::ApplyPresentationOpacity(float opacity)
{
	opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
	auto setOpacity = [opacity](Dict::Object3d* object)
	{
		Dict::Vector4 color = object->GetColor();
		color.w = opacity;
		object->SetColor(color);
	};

	setOpacity(object3d_.get()->GetObject3d());
	setOpacity(objectMeleeHand_.get());
	setOpacity(objectLeftHand_.get());
}

void Player::FinishStageEntry()
{
	auto nextMode = modeStrategy_->FinishStageEntry(*this);
	if (nextMode)
	{
		modeStrategy_ = std::move(nextMode);
	}
}

void Player::CompleteStageEntryTransition()
{
	transform_.rotate = { 0.0f, 0.0f, 0.0f };
	velocity_ = { 0.0f, 0.0f, 0.0f };

	meleeHandTransform_.scale = kMeleeHandScale;
	meleeHandTransform_.rotate = { 0.0f, Dict::pi, 0.0f };
	meleeHandTransform_.translate = { 0.8f, 0.0f, 0.5f };
	leftHandTransform_.scale = kLeftHandScale;
	leftHandTransform_.rotate = { 0.0f, 0.0f, -Dict::pi / 2.0f };
	leftHandTransform_.translate = { -1.4f, 0.0f, 0.0f };

	SetAttackColliderActive(false);
	SetMeleeHandVisible(false);
	ChangeState(std::make_unique<PlayerIdleState>());
}

void Player::StartStageClearSequence()
{
	auto nextMode = modeStrategy_->CreateStageClearMode(*this);
	if (nextMode)
	{
		modeStrategy_ = std::move(nextMode);
	}
}

void Player::PrepareStageClearTransition()
{
	velocity_ = {};
	ClearLockOn();
	StopChargeEffect();
	SetAttackColliderActive(false);
	SetMeleeHandVisible(false);
	ChangeState(std::make_unique<PlayerIdleState>());
}

void Player::Draw()
{
	object3d_->SetPsoName(psoName_);
	object3d_->SetBlendMode(blendMode_);
	object3d_->SetFillMode(fillMode_);
	
	

	if (isDraw_)
	{
		object3d_->PreDraw();

		if (psoName_ == "Environment")
		{
			Dict::SrvManager::GetInstance()->SetGraphicsRootDescriptorTable(
				5, environmentTextureIndex_);
		}

		Dict::DissolveManager::GetInstance()->SetCbufferDissolveResource(6, dissolveParams_);
		Dict::DissolveManager::GetInstance()->SetCbufferMaskTexture(7, 0);

		object3d_->Draw(/*&skinCluster_.influenceBufferView, &skinCluster_.paletteSrvHandle.second*/);
	}
	if (isDraw_ && isChargeEffectActive_)
	{
		objectChargeRing_->Draw();
	}
	if (isDraw_ && isMeleeFollowUpEffectActive_)
	{
		objectMeleeFollowUpEffect_->Draw();
	}

#ifdef _DEBUG
	if (Dict::DebugDrawManager::GetInstance()->IsCollisionDebugDrawEnabled())
	{
		collider_->DrawDebug({ 1.0f, 1.0f, 1.0f, 1.0f });
		if (isAttackColliderActive_)
		{
			colliderAttack_->DrawDebug({ 0.0f, 1.0f, 1.0f, 1.0f });
		}
	}
#endif
}

void Player::Finalize()
{
	if (particleParentHandle_.IsValid())
	{
		Dict::ParticleManager::GetInstance()->UnregisterParticleParent(
			particleParentHandle_);
		particleParentHandle_ = {};
	}
	if (effectSpaceParticleParentHandle_.IsValid())
	{
		Dict::ParticleManager::GetInstance()->UnregisterParticleParent(
			effectSpaceParticleParentHandle_);
		effectSpaceParticleParentHandle_ = {};
	}
	enemyQueryProvider_ = nullptr;
}

void Player::ChangeState(std::unique_ptr<IPlayerState> newState)
{
	if (state_)
	{
		state_->Finalize(this);
	}
	state_ = std::move(newState);
	state_->Initialize(this);
}

void Player::OnCollision(
	Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact)
{
	if (self->GetAttribute() == static_cast<uint32_t>(Dict::CollisionAttribute::PlayerAttack))
	{
		if (other->GetAttribute() ==
			static_cast<uint32_t>(Dict::CollisionAttribute::EnemyAttack))
		{
			Bullet* bullet = dynamic_cast<Bullet*>(other->GetOwner());
			if (bullet && bullet->TryParry())
			{
				EmitBulletParryEffect(contact.position);
			}
			return;
		}

		if (other->GetAttribute() == static_cast<uint32_t>(Dict::CollisionAttribute::Enemy) &&
			meleeHitEnemies_.insert(other->GetOwner()).second)
		{
			static_cast<Enemy*>(other->GetOwner())->Damage(
				self->GetDamage(), contact.position);
		}
		return;
	}

	if (justAvoidAccept_ && other->GetOwner()->GetIsHit())
	{
		JustAvoid(avoidDirection_);
		return;
	}

	if (GetIsHit() && other->GetOwner()->GetIsHit())
	{
		if (damageTimer_ == 0.0f)
		{
			Damage(other->GetDamage());
			//PlaySEHit();
		}
		if (hitPoint_ <= 0)
		{
			isDead_ = true;
			//PlaySEDead();
		}
	}
	else if(!GetIsHit() && other->GetOwner()->GetIsHit())
	{
		other->GetOwner()->SetIsHit(false);
	}

	/*if (other->GetAttribute() == static_cast<uint32_t>(CollisionAttribute::Enemy))
	{
		
	}*/
}

void Player::EmitBulletParryEffect(const Dict::Vector3& worldPosition)
{
	Dict::Vector3 effectPosition = worldPosition;
	if (parentTransform_)
	{
		effectPosition = Dict::TransformPosition(
			worldPosition, Dict::Inverse(parentTransform_->GetWorldMatrix()));
	}

	Dict::ParticleManager::GetInstance()->Emit(
		"ring_bullet_parry", effectPosition, 1,
		effectSpaceParticleParentHandle_);
}

void Player::Damage(int damage)
{
	const int previousHP = hitPoint_;

	hitPoint_ -= damage;
	damageTimer_ = kDamageInvincible_;
	if (hitPoint_ < 0)
	{
		hitPoint_ = 0;
	}
	if (hitPoint_ == 0)
	{
		isDead_ = true;
	}

	if (hitPoint_ == previousHP)
	{
		return;
	}

	Dict::ParticleManager::GetInstance()->EmitParticle(
		"ring_player_hit",
		{ { 0.2f, 0.2f, 0.2f }, {}, {} },
		{}, { 1.0f, 0.05f, 0.05f, 1.0f }, 0.25f,
		particleParentHandle_);
	Dict::ParticleManager::GetInstance()->EmitSlash(
		"slash", {}, 3, particleParentHandle_,
		{ 1.0f, 0.05f, 0.05f, 1.0f }, 2.0f, 0.25f);
	if (hitPoint_ == 0)
	{
		Dict::CameraManager::GetInstance()->StartShake(
			kDefeatShakeDuration, kDefeatShakeMagnitude);
	}
	else
	{
		Dict::CameraManager::GetInstance()->StartShake(
			kDamageShakeDuration, kDamageShakeMagnitude);
	}

	if (eventBus_)
	{
		eventBus_->Publish(PlayerHPChangeEvent
			{
				.currentHitPoint = hitPoint_,
				.previousHitPoint = previousHP,
				.maxHitPoint = kMaxHitPoint
			}
		);
	}
}

void Player::UpdateLockOn()
{
	if (lockOnEnemyID_ == 0)
	{
		return;
	}

	EnemyTargetInfo target{};
	if (!TryGetEnemyTarget(lockOnEnemyID_, target))
	{
		// ボタンが押されたままなら対象を失うだけにする。
		// 別の敵の選択は、ボタンを離して再度押したときに行う。
		ClearLockOn();
	}
}

void Player::MoveHorizontal(const float& directionX, const float& directionY)
{
	float targetVelocityX = maxSpeed_.x * directionX;
	float targetVelocityY = maxSpeed_.y * directionY;

	// 現在速度を目標速度へ線形補間
	// → スティックの倒し具合に応じた速度に滑らかに追従する
	velocity_.x += (targetVelocityX - velocity_.x) * lerpFactor_;
	velocity_.y += (targetVelocityY - velocity_.y) * lerpFactor_;
}

void Player::Decelerate()
{
	velocity_.x += (0.0f - velocity_.x) * lerpFactor_;
	velocity_.y += (0.0f - velocity_.y) * lerpFactor_;
}

void Player::LockOn()
{
	EnemyTargetInfo target{};
	if (!TryGetNearestEnemyTarget(target))
	{
		lockOnEnemyID_ = 0;
		return;
	}
	lockOnEnemyID_ = target.id;
}

void Player::Shot()
{
	const Dict::Vector3 bulletDirection = CalculateShotDirection();
	const Dict::Vector3 bulletPosition = GetWorldPosition();
	// 発射時の戦闘空間の速度だけを慣性として引き継ぐ。
	// 弾自体はワールド空間へ生成し、発射後のRail移動には追従させない。
	const Dict::Vector3 bulletVelocity =
		parentWorldVelocity_ + bulletDirection * bulletSpeed_;

	if (BulletManager::GetInstance() == nullptr)
	{
		assert(false);
	}

	state_->FireShot(this, bulletPosition, bulletVelocity);
}

void Player::FireStandardShot(
	const Dict::Vector3& bulletPosition, const Dict::Vector3& bulletVelocity)
{
	BulletManager::GetInstance()->CreatePlayerBullet(
		bulletPosition, bulletVelocity);
	ChangeState(std::make_unique<PlayerShotState>());
}

void Player::FireStandardShotWithoutStateChange()
{
	const Dict::Vector3 bulletDirection = CalculateShotDirection();
	const Dict::Vector3 bulletPosition = GetWorldPosition();
	const Dict::Vector3 bulletVelocity =
		parentWorldVelocity_ + bulletDirection * bulletSpeed_;

	BulletManager::GetInstance()->CreatePlayerBullet(
		bulletPosition, bulletVelocity);
}

void Player::FireCounterShot(
	const Dict::Vector3& bulletPosition, const Dict::Vector3& bulletVelocity)
{
	justAvoidEmitter_->Emit();
	BulletManager::GetInstance()->CreateCounterBullet(
		bulletPosition, bulletVelocity);
}

void Player::ChargedShot()
{
	const Dict::Vector3 bulletDirection = CalculateShotDirection();
	const Dict::Vector3 bulletPosition = GetWorldPosition();
	const Dict::Vector3 bulletVelocity =
		parentWorldVelocity_ + bulletDirection * bulletSpeed_;

	BulletManager::GetInstance()->CreateChargedPlayerBullet(
		bulletPosition, bulletVelocity);
	ChangeState(std::make_unique<PlayerShotState>());
}

void Player::MeleeFollowUpAttack()
{
	SetAttackColliderDamage(kMeleeFollowUpDamage_);
	SetAttackColliderActive(true);
	isMeleeFollowUpEffectActive_ = true;
	meleeFollowUpEffectTimer_ = 0.0f;
}

void Player::UpdateMeleeFollowUpEffect(float deltaTime)
{
	if (!objectMeleeFollowUpEffect_)
	{
		return;
	}

	if (!isMeleeFollowUpEffectActive_)
	{
		return;
	}

	meleeFollowUpEffectTimer_ += deltaTime;
	const float progress = std::min(
		meleeFollowUpEffectTimer_ / kMeleeFollowUpEffectDuration_, 1.0f);
	const float alpha = (1.0f - progress) * (1.0f - progress);
	const float scale = 0.75f + progress * 0.45f;
	meleeFollowUpEffectTransform_.scale = { scale, scale, scale };
	objectMeleeFollowUpEffect_->SetColor({
		kMeleeFollowUpEffectColor.x,
		kMeleeFollowUpEffectColor.y,
		kMeleeFollowUpEffectColor.z,
		alpha });

	const Dict::Vector3 worldPosition = Dict::TransformPosition(
		kMeleeFollowUpEffectLocalPosition_, object3d_->GetWorldTransform()->GetWorldMatrix());
	const Dict::Matrix4x4 billboard = Dict::CameraManager::GetInstance()->GetMainCamera()->
		GetBillboardWorldMatrix(
			meleeFollowUpEffectTransform_.scale,
			meleeFollowUpEffectTransform_.rotate,
			worldPosition);
	objectMeleeFollowUpEffect_->Update(&billboard, nullptr, false);

	if (progress >= 1.0f)
	{
		isMeleeFollowUpEffectActive_ = false;
	}
}

Dict::Vector3 Player::CalculateShotDirection()
{
	Dict::Vector3 forward = Dict::TransformNormal(
		{ 0.0f, 0.0f, 1.0f }, object3d_->GetWorldTransform()->GetWorldMatrix());
	if (Dict::Length(forward) <= kDirectionEpsilon_)
	{
		forward = { 0.0f, 0.0f, 1.0f };
	}
	else
	{
		forward = Dict::Normalize(forward);
	}

	if (lockOnEnemyID_ == 0)
	{
		return forward;
	}

	EnemyTargetInfo target{};
	if (!TryGetEnemyTarget(lockOnEnemyID_, target))
	{
		ClearLockOn();
		return forward;
	}

	const Dict::Vector3 shooterPosition = GetWorldPosition();
	const Dict::Vector3 targetPosition = target.worldPosition;
	const Dict::Vector3 targetOffset = targetPosition - shooterPosition;
	if (Dict::Length(targetOffset) <= kDirectionEpsilon_)
	{
		return forward;
	}

	// Player・Enemyに共通する戦闘空間の移動を除き、相対運動だけで偏差を求める。
	// 発射時には同じ速度を弾のワールド初速へ一度だけ加える。
	const Dict::Vector3 targetVelocity =
		target.worldVelocity - parentWorldVelocity_;
	const float speedSquared = bulletSpeed_ * bulletSpeed_;
	const float a = Dict::Dot(targetVelocity, targetVelocity) - speedSquared;
	const float b = 2.0f * Dict::Dot(targetOffset, targetVelocity);
	const float c = Dict::Dot(targetOffset, targetOffset);
	constexpr float kEpsilon = 0.000001f;
	constexpr float kMaxInterceptTime = 5.0f;
	float interceptTime = std::numeric_limits<float>::infinity();

	if (std::abs(a) <= kEpsilon)
	{
		if (std::abs(b) > kEpsilon)
		{
			const float candidate = -c / b;
			if (candidate > kEpsilon)
			{
				interceptTime = candidate;
			}
		}
	}
	else
	{
		const float discriminant = b * b - 4.0f * a * c;
		if (discriminant >= 0.0f && std::isfinite(discriminant))
		{
			const float sqrtDiscriminant = std::sqrt(discriminant);
			const float denominator = 2.0f * a;
			const float t0 = (-b - sqrtDiscriminant) / denominator;
			const float t1 = (-b + sqrtDiscriminant) / denominator;
			if (t0 > kEpsilon)
			{
				interceptTime = t0;
			}
			if (t1 > kEpsilon && t1 < interceptTime)
			{
				interceptTime = t1;
			}
		}
	}

	Dict::Vector3 aimOffset = targetOffset;
	if (std::isfinite(interceptTime) && interceptTime <= kMaxInterceptTime)
	{
		aimOffset = targetPosition + targetVelocity * interceptTime - shooterPosition;
	}

	return Dict::Length(aimOffset) > kDirectionEpsilon_ ? Dict::Normalize(aimOffset) : forward;
}

void Player::StartChargeEffect()
{
	isChargeEffectActive_ = true;
}

void Player::UpdateChargeEffect(float deltaTime)
{
	(void)deltaTime;
}

void Player::StopChargeEffect()
{
	isChargeEffectActive_ = false;
}

void Player::PlayDefaultAnimation()
{
	object3d_->PlayAnimation("00_Fall", true);
}

void Player::PlayMeleeAnimation()
{
	object3d_->PlayAnimation("01_Melee", false);
}

void Player::PlayShotAnimation()
{
	object3d_->PlayAnimation("04_Shot", false);
}

void Player::PlayAvoidAnimation(bool isLeft)
{
	object3d_->PlayAnimation(
		isLeft ? "02_LeftAvoid" : "03_RightAvoid", false);
}

void Player::MeleeAttack()
{
	ChangeState(std::make_unique<PlayerMeleeAttackState>());
	PlayMeleeAnimation();
}

void Player::CounterMeleeAttack()
{
	justAvoidEmitter_->Emit();
	if (!CanApproachNearestEnemy())
	{
		MeleeAttack();
		return;
	}
	ChangeState(std::make_unique<PlayerCounterMeleeState>());
}

void Player::EndMeleeAttack()
{
	PlayDefaultAnimation();
}

bool Player::CanApproachNearestEnemy() const
{
	EnemyTargetInfo target{};
	return TryGetNearestEnemyTarget(target) && target.canReceiveMeleeApproach;
}

bool Player::TryGetNearestEnemyTarget(EnemyTargetInfo& outTarget) const
{
	outTarget = {};
	return enemyQueryProvider_ &&
		enemyQueryProvider_->TryGetNearestEnemyTarget(
			GetWorldPosition(), outTarget);
}

bool Player::TryGetEnemyTarget(
	EnemyID id, EnemyTargetInfo& outTarget) const
{
	outTarget = {};
	return enemyQueryProvider_ &&
		enemyQueryProvider_->TryGetEnemyTarget(id, outTarget);
}

void Player::SetAttackColliderActive(bool active)
{
	if (active && !isAttackColliderActive_)
	{
		meleeHitEnemies_.clear();
	}
	isAttackColliderActive_ = active;
}

void Player::Avoid(const Dict::Vector2& direction)
{
	justAvoidEmitter_->SetTranslate(
		parentTransform_ ? transform_.translate : GetWorldPosition());
	justAvoidEmitter_->Emit();
	ChangeState(std::make_unique<PlayerAvoidState>(direction));
}

void Player::JustAvoid(const Dict::Vector3& avoidDirection)
{
	Dict::DeltaTimeManager::GetInstance()->RequestOtherSlowMotion(Dict::DeltaTimeGroup::Player,
		0.3f, 0.05f, 1.0f, 0.05f);
	ChangeState(std::make_unique<PlayerJustAvoidState>(avoidDirection, justAvoidDarken_.get()));
}

void Player::StopJustAvoid(const float& returnRate)
{
	justAvoidDarken_->StartReturn(returnRate);
}

void Player::MoveAvoid(const Dict::Vector3& direction, float speed)
{
	velocity_ = direction * speed;
	
	// 回避方向に回転する
	
}

void Player::SetTargetRoll(const Dict::Vector3& rollRadian)
{
	targetRoll_ = rollRadian;
}

void Player::MoveJustAvoid(const Dict::Vector3& direction, float speed)
{
	velocity_ = direction * speed;
}

const Dict::Vector3 Player::GetWorldPosition() const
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

const Dict::Vector3 Player::GetWorldRotate() const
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

void Player::SetParent(Dict::WorldTransform* worldTransform)
{
	parentTransform_ = worldTransform;
	parentWorldVelocity_ = {};
	hasParentWorldMatrixSample_ = worldTransform != nullptr;
	if (worldTransform)
	{
		previousParentWorldMatrix_ = worldTransform->GetWorldMatrix();
	}
	object3d_->SetParent(worldTransform);
	// EventDispatch() は最初の Update() より前にワールド座標を配信する。
	object3d_->SetTransform(transform_);
	object3d_->Update(deltaTime_);
	SyncParticleParent();
}

void Player::SyncParticleParent()
{
	Dict::ParticleManager* particleManager = Dict::ParticleManager::GetInstance();
	if (particleParentHandle_.IsValid())
	{
		particleManager->UpdateParticleParent(
			particleParentHandle_, object3d_->GetWorldTransform()->GetWorldMatrix());
	}

	if (effectSpaceParticleParentHandle_.IsValid())
	{
		particleManager->UpdateParticleParent(
			effectSpaceParticleParentHandle_,
			parentTransform_ ? parentTransform_->GetWorldMatrix() : Dict::MakeIdentity4x4());
	}
}

void Player::UpdateParentWorldVelocity(float deltaTime)
{
	if (!parentTransform_ || deltaTime <= kTimeEpsilon_)
	{
		parentWorldVelocity_ = {};
		hasParentWorldMatrixSample_ = false;
		return;
	}

	const Dict::Matrix4x4 currentParentWorldMatrix = parentTransform_->GetWorldMatrix();
	if (!hasParentWorldMatrixSample_)
	{
		previousParentWorldMatrix_ = currentParentWorldMatrix;
		parentWorldVelocity_ = {};
		hasParentWorldMatrixSample_ = true;
		return;
	}

	// 同じPlayerローカル座標を前後の親行列で変換し、
	// 親の平行移動と回転が発射地点へ与えた速度だけを取り出す。
	const Dict::Vector3 previousWorldPosition =
		Dict::TransformPosition(transform_.translate, previousParentWorldMatrix_);
	const Dict::Vector3 currentWorldPosition =
		Dict::TransformPosition(transform_.translate, currentParentWorldMatrix);
	parentWorldVelocity_ =
		(currentWorldPosition - previousWorldPosition) / deltaTime;
	previousParentWorldMatrix_ = currentParentWorldMatrix;
}

