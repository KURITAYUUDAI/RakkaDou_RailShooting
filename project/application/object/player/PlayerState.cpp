#define NOMINMAX
#include "PlayerState.h"
#include "Player.h"

#include <array>
#include <cassert>

namespace
{
	struct MeleeComboParameter
	{
		Dict::Vector3 windupPosition;
		Dict::Vector3 attackEndPosition;
	};

	constexpr std::array<MeleeComboParameter, 3> kMeleeComboParameters = {{
		{ { 0.8f, 0.0f, -0.2f }, { 0.8f, 0.0f, 4.0f } },
		{ { -1.4f, 0.0f, 0.3f }, { 1.6f, 0.0f, 3.8f } },
		{ { 0.8f, 1.5f, -0.2f }, { 0.8f, -0.5f, 4.5f } },
	}};

	const MeleeComboParameter& GetMeleeComboParameter(std::uint32_t comboIndex)
	{
		assert(comboIndex < kMeleeComboParameters.size());
		const std::size_t index = comboIndex < kMeleeComboParameters.size()
			? static_cast<std::size_t>(comboIndex)
			: 0;
		return kMeleeComboParameters[index];
	}
}

void IPlayerState::FireShot(
	Player* player,
	const Dict::Vector3& bulletPosition,
	const Dict::Vector3& bulletVelocity)
{
	player->FireStandardShot(bulletPosition, bulletVelocity);
}

void PlayerIdleState::Initialize(Player* player)
{
	player->PlayDefaultAnimation();

	moveCommand_ = std::make_unique<MoveHorizontalCommand>(
		player->GetInputHandler());
	shotCommand_ = std::make_unique<LongPressShotCommand>(
		player->GetInputHandler());
	avoidCommand_ = std::make_unique<AvoidCommand>(
		player->GetInputHandler());
	meleeAttackCommand_ = std::make_unique<MeleeAttackCommand>(
		player->GetInputHandler());
}

void PlayerIdleState::Update(Player * player, const float& deltaTime)
{
	IInputHandler* handler = player->GetInputHandler();

	moveCommand_->Execute(player);
	
	if (handler->IsActionTriggered(InputAction::Shot))
	{
		shotCommand_->Update(player, deltaTime);
		return; // ★ 追加: Shot()内部でChangeStateされる
	}
	if (handler->IsActionTriggered(InputAction::Avoid))
	{
		shotCommand_->Cancel(player);
		avoidCommand_->Execute(player);
		return; // ★ 追加: Avoid()内部でChangeStateされる
	}
	if (handler->IsActionTriggered(InputAction::Melee))
	{
		shotCommand_->Cancel(player);
		meleeAttackCommand_->Execute(player);
		return;
	}
	const LongPressShotCommand::Result shotResult = shotCommand_->Update(player, deltaTime);
	if (shotResult == LongPressShotCommand::Result::ChargedShot)
	{
		player->ChargedShot();
		return;
	}
	if (shotResult == LongPressShotCommand::Result::NormalShot)
	{
		player->Shot();
		return;
	}
}

void PlayerIdleState::Draw(Player* player)
{
	(void)player;
}

void PlayerIdleState::Finalize(Player* player)
{
	shotCommand_->Cancel(player);
}

void PlayerShotState::Initialize(Player* player)
{
	moveCommand_ = std::make_unique<MoveHorizontalCommand>(
		player->GetInputHandler());
	shotCommand_ = std::make_unique<LongPressShotCommand>(
		player->GetInputHandler());
	rapidShotGraceTimer_ = 0.0f;
	isRapidShotActive_ = false;
	player->PlayShotAnimation();
}

void PlayerShotState::Update(Player* player, const float& deltaTime)
{
	moveCommand_->Execute(player);

	IInputHandler* handler = player->GetInputHandler();
	const bool isShotPressed =
		handler->IsActionPressed(InputAction::Shot);

	const LongPressShotCommand::Result shotResult =
		shotCommand_->Update(player, deltaTime);

	if (shotResult == LongPressShotCommand::Result::ChargedShot)
	{
		player->ChargedShot();
		return;
	}

	if (shotResult == LongPressShotCommand::Result::NormalShot)
	{
		// Shotステートへ入り直さず、アニメーション区間を維持したまま発射する。
		player->FireStandardShotWithoutStateChange();
		isRapidShotActive_ = true;
		rapidShotGraceTimer_ = 0.0f;
	}
	else if (isShotPressed)
	{
		isRapidShotActive_ = true;
		rapidShotGraceTimer_ = 0.0f;
	}
	else if (isRapidShotActive_)
	{
		rapidShotGraceTimer_ += deltaTime;
		if (rapidShotGraceTimer_ > kRapidShotGraceDuration_)
		{
			isRapidShotActive_ = false;
		}
	}

	if (isRapidShotActive_ &&
		player->GetAnimationTime() >= kRapidShotLoopEnd_)
	{
		player->SetAnimationTime(kRapidShotLoopStart_);
	}

	if (player->GetIsAnimationFinished() ||
		player->GetAnimationDuration() <= 0.0f)
	{
		player->ChangeState(std::make_unique<PlayerIdleState>());
		return;
	}
}

void PlayerShotState::Draw(Player* player)
{
	(void)player;
}

void PlayerShotState::Finalize(Player* player)
{
	shotCommand_->Cancel(player);
}

void PlayerAvoidState::Initialize(Player* player)
{
	if (inputDirection_.x != 0.0f && inputDirection_.y != 0.0f)
	{
		Dict::Vector3 currentVelocity = player->GetVelocity();
		if (currentVelocity.x != 0.0f || currentVelocity.y != 0.0f)
		{
			// 入力方向に回避速度を加算
			avoidDirection_ = currentVelocity;
		}
		else
		{
			avoidDirection_ = {1.0f, 0.0f, 0.0f};
		}
	}
	else
	{
		avoidDirection_ = { inputDirection_.x, inputDirection_.y, 0.0f };
	}

	if (inputDirection_.x != 0.0f || inputDirection_.y != 0.0f)
	{
		avoidDirection_ = Dict::Normalize(avoidDirection_);
	}
	else
	{
		avoidDirection_ = Dict::Normalize(Dict::Vector3{1.0f, 0.0f, 0.0f});
	}

	player->PlayAvoidAnimation(avoidDirection_.x < 0.0f);
	
	player->SetIsHit(false);

	player->SetAvoidDirection(avoidDirection_);
	player->SetJustAvoidAccept(true);
}

void PlayerAvoidState::Update(Player* player, const float& deltaTime)
{
	timer_ += deltaTime;

	const float animationDuration =
		std::max(player->GetAnimationDuration(), kAnimationDurationEpsilon);
	const float progress = std::clamp(
		player->GetAnimationTime() / animationDuration,
		0.0f, 1.0f);

	float oneRotation = 2.0f * Dict::pi;
	float currentRoll = 0.0f;

	if (avoidDirection_.x < 0.0f) 
	{
		currentRoll = progress * oneRotation; // 左回転
	}
	else 
	{
		currentRoll = -progress * oneRotation;  // 右回転
	}

	Dict::Vector3 currentRotate = player->GetRotate();
	currentRotate.z = currentRoll;
	player->SetRotate(currentRotate);

	float speedRate = 1.0f - (progress * progress);

	float currentSpeed = avoidSpeed_ * speedRate;

	player->MoveAvoid(avoidDirection_, currentSpeed);

	if (player->GetJustAvoidAccept() && timer_ >= justDuration_)
	{
		player->SetJustAvoidAccept(false);
	}

	if (player->GetIsAnimationFinished() ||
		player->GetAnimationDuration() <= 0.0f)
	{
		player->SetRotate(Dict::Vector3(0.0f, 0.0f, 0.0f));
		player->ChangeState(std::make_unique<PlayerIdleState>());
		return;
	}
}

void PlayerAvoidState::Draw(Player* player)
{
	(void)player;
}

void PlayerAvoidState::Finalize(Player * player)
{
	player->SetRotate(Dict::Vector3(0.0f, 0.0f, 0.0f));
	player->SetIsHit(true);
	player->SetJustAvoidAccept(false);
}

void PlayerJustAvoidState::Initialize(Player* player)
{
	shotCommand_ = std::make_unique<ShotCommand>(
		player->GetInputHandler());

	justAvoidDarken_->SetSetting(setting);
	justAvoidDarken_->Play();

	player->SetRotate(Dict::Vector3(0.0f, 0.0f, 0.0f));
	player->SetIsHit(false);
	player->SetJustAvoidAccept(false);
}

void PlayerJustAvoidState::Update(Player* player, const float& deltaTime)
{
	IInputHandler* handler = player->GetInputHandler();

	timer_ += deltaTime;

	

	if (timer_ < duration_)
	{
		float progress = timer_ / duration_;
		if (progress > 1.0f) progress = 1.0f;

		float oneRotation = 2.0f * Dict::pi;
		float currentRoll = 0.0f;

		if (avoidDirection_.x < 0.0f)
		{
			currentRoll = progress * oneRotation; // 左回転
		} else
		{
			currentRoll = -progress * oneRotation;  // 右回転
		}

		Dict::Vector3 currentRotate = player->GetRotate();
		currentRotate.y = currentRoll;
		player->SetRotate(currentRotate);

		float speedRate = 1.0f - (progress * progress);

		float currentSpeed = avoidSpeed_ * speedRate;

		player->MoveJustAvoid(avoidDirection_, currentSpeed);
	}
	else
	{
		if (handler->IsActionTriggered(InputAction::Shot))
		{
			shotCommand_->Execute(player);
			isCounter_ = true;
			return; // ★ 追加: Shot()内部でChangeStateされる
		}
		if (handler->IsActionTriggered(InputAction::Melee))
		{
			player->CounterMeleeAttack();
			return;
		}
	}

	if (timer_ >= waitDuration_ || isCounter_)
	{
		player->SetRotate(Dict::Vector3(0.0f, 0.0f, 0.0f));
		//player->StopJustAvoid(0.05f);
		/*player->ClearLockOn();*/
		player->ChangeState(std::make_unique<PlayerIdleState>());
	}
}

void PlayerJustAvoidState::Draw(Player * player)
{

}

void PlayerJustAvoidState::Finalize(Player * player)
{
	player->SetIsHit(true);
}

void PlayerJustAvoidState::FireShot(
	Player* player,
	const Dict::Vector3& bulletPosition,
	const Dict::Vector3& bulletVelocity)
{
	player->FireCounterShot(bulletPosition, bulletVelocity);
}

void PlayerMeleeAttackState::Initialize(Player* player)
{
	comboIndex_ = 0;
	player->SetMeleeHandVisible(true);
	BeginAttack(player);
}

void PlayerMeleeAttackState::BeginAttack(Player* player)
{
	phase_ = AttackPhase::Windup;
	timer_ = 0.0f;
	player->SetVelocity({ 0.0f, 0.0f, 0.0f });
	// 各段でfalseからtrueへ切り替え、同じ敵へのヒット履歴をリセットする。
	player->SetAttackColliderActive(false);
	player->ResetMeleeAttackDamage();
	player->SetMeleeHandTranslate(kRestPosition_);
	UpdateAttackDirection(player);
}

void PlayerMeleeAttackState::UpdateAttackDirection(Player* player)
{

	Dict::Vector3 currentForward = Dict::TransformNormal(
		{ 0.0f, 0.0f, 1.0f }, player->GetParentWorldTransform()
			? player->GetParentWorldTransform()->GetWorldMatrix() : Dict::MakeIdentity4x4());
	attackDirection_ = Dict::Length(currentForward) > kDirectionEpsilon
		? Dict::Normalize(currentForward)
		: Dict::Vector3{ 0.0f, 0.0f, 1.0f };

	EnemyTargetInfo nearestEnemy{};
	if (player->TryGetNearestEnemyTarget(nearestEnemy))
	{
		const Dict::Vector3 toEnemy =
			nearestEnemy.worldPosition - player->GetWorldPosition();
		const float distanceToEnemy = Dict::Length(toEnemy);
		if (distanceToEnemy > kDirectionEpsilon)
		{
			attackDirection_ = Dict::Normalize(toEnemy);
		}
	}

	player->SetMeleeAttackDirection(attackDirection_);
}

void PlayerMeleeAttackState::Update(Player* player, const float& deltaTime)
{
	IInputHandler* handler = player->GetInputHandler();
	const MeleeComboParameter& combo = GetMeleeComboParameter(comboIndex_);
	const Dict::Vector3& windupPosition = combo.windupPosition;
	const Dict::Vector3& attackEndPosition = combo.attackEndPosition;
	timer_ += deltaTime;

	const float animationTime = player->GetAnimationTime();

	switch (phase_)
	{
	case AttackPhase::Windup:
	{
		player->SetVelocity({ 0.0f, 0.0f, 0.0f });

		// アニメーション開始から判定開始時刻までを溜め動作とする。
		const float windupProgress =
			kMeleeHitStart_ > 0.0f
			? std::clamp(
				animationTime / kMeleeHitStart_,
				0.0f, 1.0f)
			: 1.0f;

		player->SetMeleeHandTranslate(Dict::Lerp(
			kRestPosition_,
			windupPosition,
			windupProgress));

		if (animationTime >= kMeleeHitStart_)
		{
			// フレーム落ちなどで終了時刻まで飛んだ場合は
			// 判定を一瞬だけ発生させない。
			if (animationTime < kMeleeHitEnd_)
			{
				phase_ = AttackPhase::Attack;
				player->SetAttackColliderActive(true);
			} else
			{
				phase_ = AttackPhase::FollowUpWindow;
				timer_ = 0.0f;
				player->SetAttackColliderActive(false);
			}
		}
		break;
	}

	case AttackPhase::Attack:
	{
		const float hitDuration =
			kMeleeHitEnd_ - kMeleeHitStart_;

		const float attackProgress =
			hitDuration > 0.0f
			? std::clamp(
				(animationTime - kMeleeHitStart_) /
					hitDuration,
				0.0f, 1.0f)
			: 1.0f;

		player->SetMeleeHandTranslate(Dict::Lerp(
			windupPosition,
			attackEndPosition,
			attackProgress));

		// 通常近接判定はMeleeアニメーションの時刻だけで制御する。
		const bool isHitActive =
			animationTime >= kMeleeHitStart_ &&
			animationTime < kMeleeHitEnd_;

		player->SetAttackColliderActive(isHitActive);

		if (!isHitActive)
		{
			player->SetAttackColliderActive(false);
			phase_ = AttackPhase::FollowUpWindow;
			timer_ = 0.0f;
		}
		break;
	}

	case AttackPhase::FollowUpWindow:
	{
		timer_ += deltaTime;

		player->SetMeleeHandTranslate(Dict::Lerp(
			attackEndPosition,
			kRestPosition_,
			std::clamp(
				timer_ / kFollowUpDuration_,
				0.0f, 1.0f)));

		// 通常攻撃の判定は終了済み。
		player->SetAttackColliderActive(false);

		if (timer_ >= kFollowUpInputStart_ &&
			timer_ <= kFollowUpDuration_ &&
			handler->IsActionTriggered(InputAction::Shot))
		{
			UpdateAttackDirection(player);
			player->MeleeFollowUpAttack();

			phase_ = AttackPhase::FollowUpAttack;
			timer_ = 0.0f;
			break;
		}

		if (timer_ >= kFollowUpDuration_)
		{
			phase_ = AttackPhase::ComboWindow;
			timer_ = 0.0f;
		}
		break;
	}
	case AttackPhase::FollowUpAttack:
	{
		timer_ += deltaTime;

		const float progress =
			std::clamp(
				timer_ / kFollowUpAttackDuration_,
				0.0f, 1.0f);

		const float thrust =
			1.0f - std::abs(progress * 2.0f - 1.0f);

		player->SetMeleeHandTranslate(Dict::Lerp(
			kRestPosition_,
			attackEndPosition,
			thrust));

		// MeleeFollowUpAttack()で有効になった判定は、
		// このフェーズ中だけ維持する。
		if (timer_ >= kFollowUpAttackDuration_)
		{
			player->SetAttackColliderActive(false);
			phase_ = AttackPhase::ComboWindow;
			timer_ = 0.0f;
		}
		break;
	}
		case AttackPhase::ComboWindow:
		{
			timer_ += deltaTime;
	
			player->SetMeleeHandTranslate(kRestPosition_);
			player->SetAttackColliderActive(false);

			if (comboIndex_ + 1 < kMeleeComboParameters.size() &&
				handler->IsActionTriggered(InputAction::Melee))
			{
				++comboIndex_;

				// 次のコンボ段でもMeleeアニメーションを0秒から再生する。
				player->PlayMeleeAnimation();
				BeginAttack(player);
				break;
			}

			if (timer_ >= kComboInputDuration_)
			{
				player->ChangeState(
					std::make_unique<PlayerIdleState>());
				return;
			}
			break;
		}
	}
}

void PlayerMeleeAttackState::Draw(Player* player) { (void)player; }

void PlayerMeleeAttackState::Finalize(Player* player)
{
	player->SetAttackColliderActive(false);
	player->SetMeleeHandVisible(false);
	player->SetVelocity({ 0.0f, 0.0f, 0.0f });
	player->EndMeleeAttack();
}

void PlayerCounterMeleeState::Initialize(Player* player)
{
	timer_ = 0.0f;
	startPosition_ = player->GetTranslate();
	isApproachFinished_ = false;
	player->SetVelocity({ 0.0f, 0.0f, 0.0f });
	player->SetAttackColliderActive(false);
	player->SetMeleeHandVisible(false);
}

void PlayerCounterMeleeState::Update(Player* player, const float& deltaTime)
{
	player->SetVelocity({ 0.0f, 0.0f, 0.0f });

	// 接近完了フレームの画面内制限とWorldTransform更新を待ってから攻撃へ移る。
	if (isApproachFinished_)
	{
		player->MeleeAttack();
		return;
	}

	timer_ += deltaTime;
	const float progress = std::min(timer_ / kApproachDuration_, 1.0f);
	const float smoothProgress = progress * progress * (3.0f - 2.0f * progress);
	const Dict::Vector3 targetPosition = GetTargetLocalPosition(player);
	player->SetTranslate(Dict::Lerp(startPosition_, targetPosition, smoothProgress));

	if (progress >= 1.0f)
	{
		isApproachFinished_ = true;
	}
}

void PlayerCounterMeleeState::Draw(Player* player)
{
	(void)player;
}

void PlayerCounterMeleeState::Finalize(Player* player)
{
	player->SetVelocity({ 0.0f, 0.0f, 0.0f });
}

Dict::Vector3 PlayerCounterMeleeState::GetTargetLocalPosition(Player* player) const
{
	Dict::Vector3 targetPosition = player->GetWorldPosition();
	EnemyTargetInfo nearestEnemy{};
	if (player->TryGetNearestEnemyTarget(nearestEnemy))
	{
		targetPosition = nearestEnemy.worldPosition;
	}
	if (const Dict::WorldTransform* parent = player->GetParentWorldTransform())
	{
		targetPosition = Dict::TransformPosition(
			targetPosition, Dict::Inverse(parent->GetWorldMatrix()));
	}

	// カウンター接近は通常移動と同じ画面平面上だけで行う。
	// 奥行きは維持し、敵との近接間合いは既存のZ配置に任せる。
	targetPosition.z = startPosition_.z;
	return targetPosition;
}
