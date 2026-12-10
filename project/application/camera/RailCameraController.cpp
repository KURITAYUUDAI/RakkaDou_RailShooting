#define NOMINMAX
#include "RailCameraController.h"
#include "Camera.h"
#include "CameraManager.h"
#include "DebugDrawManager.h"
#include "SplineCurve.h"
#include "ImGuiManager.h"
#include "../object/cave/CaveRailPath.h"

#include <algorithm>

class IRailCameraMovementStrategy
{
public:
	virtual ~IRailCameraMovementStrategy() = default;

	virtual RailCameraController::Mode GetMode() const = 0;
	virtual const char* GetName() const = 0;
	virtual void Initialize(RailCameraController& controller) = 0;
	virtual void Update(
		RailCameraController& controller,
		float moveDistance,
		float deltaTime) = 0;
	virtual void ResolveFrameBasis(
		RailCameraController& controller,
		Dict::Vector3& forward,
		Dict::Vector3& right,
		Dict::Vector3& up) = 0;
	virtual void SetVerticalStartHeight(
		RailCameraController&, float) {}
	virtual void DrawDebugSettings(RailCameraController& controller) = 0;
	virtual void DrawRailDebug(RailCameraController& controller) = 0;
};

class LoopRailCameraStrategy final : public IRailCameraMovementStrategy
{
public:
	RailCameraController::Mode GetMode() const override
	{
		return RailCameraController::Mode::Loop;
	}

	const char* GetName() const override { return "Loop"; }

	void Initialize(RailCameraController& controller) override
	{
		controller.controlPoints_ =
		{
			{-10, 0,  0 },
			{-7.5, 0, 7.5 },
			{  0, 0, 10 },
			{ 7.5, 0, 7.5 },
			{ 10, 0,  0 },
			{ 7.5, 0,-7.5 },
			{  0, 0,-10 },
			{ -7.5, 0,-7.5 },
		};
		controller.moveSpeed_ = 1.0f;
		controller.isLoop_ = true;
		controller.BuildLenghthTable();
		controller.railPos_ = Dict::GetLoopSplinePosition(
			controller.controlPoints_,
			controller.GetTFromDistance(controller.currentDistance_));
		controller.target_ = Dict::GetLoopSplinePosition(
			controller.controlPoints_,
			controller.GetTFromDistance(
				controller.currentDistance_ + controller.targetRange_));
		controller.worldTransform_.SetTranslate(
			controller.CalculateEyePosition());
	}

	void Update(
		RailCameraController& controller,
		float moveDistance,
		float) override
	{
		const float previousDistance = controller.currentDistance_;
		controller.currentDistance_ += moveDistance;
		if (controller.isLoop_)
		{
			if (controller.totalLength_ > 0.0f)
			{
				controller.currentDistance_ = std::fmod(
					controller.currentDistance_, controller.totalLength_);
			}
			controller.travelledDistance_ += moveDistance;
		}
		else
		{
			controller.currentDistance_ = std::min(
				controller.currentDistance_, controller.totalLength_);
			controller.travelledDistance_ +=
				controller.currentDistance_ - previousDistance;
		}

		const float equalT =
			controller.GetTFromDistance(controller.currentDistance_);
		controller.railPos_ = Dict::GetLoopSplinePosition(
			controller.controlPoints_, equalT);

		const float targetDistance =
			controller.currentDistance_ + controller.targetRange_;
		const float targetT = controller.GetTFromDistance(targetDistance);
		controller.target_ = Dict::GetLoopSplinePosition(
			controller.controlPoints_, targetT);
		if (!controller.isLoop_ &&
			controller.currentDistance_ >= controller.totalLength_ &&
			controller.totalLength_ > 0.0f)
		{
			const float previousT = controller.GetTFromDistance(std::max(
				0.0f, controller.totalLength_ - controller.targetRange_));
			const Dict::Vector3 previousPos = Dict::GetLoopSplinePosition(
				controller.controlPoints_, previousT);
			const Dict::Vector3 tangent = Dict::Normalize(
				controller.railPos_ - previousPos);
			controller.target_ =
				controller.railPos_ + tangent * controller.targetRange_;
		}
	}

	void ResolveFrameBasis(
		RailCameraController& controller,
		Dict::Vector3& forward,
		Dict::Vector3& right,
		Dict::Vector3& up) override
	{
		controller.railForward_ = forward;
		controller.railRight_ = right;
		controller.railUp_ = up;
	}

	void DrawDebugSettings(RailCameraController& controller) override
	{
#ifdef _DEBUG
		ImGui::Checkbox("Loop", &controller.isLoop_);
#else
		(void)controller;
#endif
	}

	void DrawRailDebug(RailCameraController& controller) override
	{
		Dict::DebugDrawManager::GetInstance()->AddLoopSpline(
			controller.controlPoints_,
			{ 1.0f, 0.0f, 0.0f, 1.0f }, 300);
	}
};

class VerticalDescentRailCameraStrategy final
	: public IRailCameraMovementStrategy
{
public:
	RailCameraController::Mode GetMode() const override
	{
		return RailCameraController::Mode::VerticalDescent;
	}

	const char* GetName() const override { return "VerticalDescent"; }

	void Initialize(RailCameraController& controller) override
	{
		controller.moveSpeed_ = 300.0f;
		controller.isLoop_ = false;
		controller.lengthTable_.clear();
		controller.totalLength_ = 0.0f;
		ApplyStartHeight(controller, 0.0f);
	}

	void Update(
		RailCameraController& controller,
		float moveDistance,
		float deltaTime) override
	{
		controller.currentDistance_ += moveDistance;
		if (controller.isMovementEnabled_)
		{
			controller.travelledDistance_ += std::max(
				0.0f, controller.stageProgressSpeed_) * deltaTime;
		}

		if (controller.caveRailPath_)
		{
			const RailFrame frame = controller.caveRailPath_->GetFrame(
				controller.currentDistance_);
			controller.railPos_ = frame.position +
				controller.GetPathWorldOffset();
			controller.target_ = controller.caveRailPath_->GetPosition(
				controller.currentDistance_ + controller.targetRange_) +
				controller.GetPathWorldOffset();
			controller.railRight_ = frame.normal;
			controller.railUp_ = frame.binormal;
			controller.railForward_ = frame.tangent;
		}
		else
		{
			controller.railPos_ = {
				0.0f,
				controller.verticalStartHeight_ - controller.currentDistance_,
				0.0f,
			};
			controller.target_ = {
				0.0f,
				controller.verticalStartHeight_ - controller.currentDistance_ -
					controller.targetRange_,
				0.0f,
			};
		}
	}

	void ResolveFrameBasis(
		RailCameraController& controller,
		Dict::Vector3& forward,
		Dict::Vector3& right,
		Dict::Vector3& up) override
	{
		if (controller.caveRailPath_)
		{
			forward = controller.railForward_;
			right = controller.railRight_;
			up = controller.railUp_;
			return;
		}

		controller.railForward_ = forward;
		controller.railRight_ = right;
		controller.railUp_ = up;
	}

	void SetVerticalStartHeight(
		RailCameraController& controller, float height) override
	{
		ApplyStartHeight(controller, height);
	}

	void DrawDebugSettings(RailCameraController& controller) override
	{
#ifdef _DEBUG
		ImGui::DragFloat(
			"StageProgressSpeed", &controller.stageProgressSpeed_, 0.1f, 0.0f);
#else
		(void)controller;
#endif
	}

	void DrawRailDebug(RailCameraController& controller) override
	{
		if (controller.caveRailPath_)
		{
			constexpr float kDebugBehindDistance = 100.0f;
			constexpr float kDebugForwardDistance = 600.0f;
			constexpr float kDebugSegmentLength = 5.0f;
			const Dict::Vector4 railColor = { 1.0f, 0.0f, 0.0f, 1.0f };
			const float startDistance = std::max(
				0.0f, controller.currentDistance_ - kDebugBehindDistance);
			const float endDistance =
				controller.currentDistance_ + kDebugForwardDistance;
			Dict::Vector3 previousPosition =
				controller.caveRailPath_->GetPosition(startDistance) +
				controller.GetPathWorldOffset();
			for (float distance = startDistance + kDebugSegmentLength;
				distance <= endDistance;
				distance += kDebugSegmentLength)
			{
				const Dict::Vector3 position =
					controller.caveRailPath_->GetPosition(distance) +
					controller.GetPathWorldOffset();
				Dict::DebugDrawManager::GetInstance()->AddLine(
					previousPosition, position, railColor);
				previousPosition = position;
			}
			return;
		}

		Dict::DebugDrawManager::GetInstance()->AddLine(
			{ 0.0f, controller.railPos_.y + 100.0f, 0.0f },
			{ 0.0f, controller.railPos_.y - 100.0f, 0.0f },
			{ 1.0f, 0.0f, 0.0f, 1.0f });
	}

private:
	void ApplyStartHeight(
		RailCameraController& controller, float height)
	{
		controller.verticalStartHeight_ = height;
		controller.verticalPathOffset_ = controller.caveRailPath_
			? height - controller.caveRailPath_->GetPosition(0.0f).y
			: 0.0f;
		controller.currentDistance_ = 0.0f;
		controller.travelledDistance_ = 0.0f;
		if (controller.caveRailPath_)
		{
			const RailFrame frame =
				controller.caveRailPath_->GetFrame(0.0f);
			controller.railPos_ =
				frame.position + controller.GetPathWorldOffset();
			controller.target_ = controller.caveRailPath_->GetPosition(
				controller.targetRange_) + controller.GetPathWorldOffset();
			controller.railRight_ = frame.normal;
			controller.railUp_ = frame.binormal;
			controller.railForward_ = frame.tangent;
		}
		else
		{
			controller.railPos_ = { 0.0f, height, 0.0f };
			controller.target_ = {
				0.0f, height - controller.targetRange_, 0.0f };
		}
		controller.worldTransform_.SetTranslate(
			controller.CalculateEyePosition());
		Dict::Matrix4x4 cameraRotation = Dict::MakeIdentity4x4();
		cameraRotation.m[0][0] = controller.railRight_.x;
		cameraRotation.m[0][1] = controller.railRight_.y;
		cameraRotation.m[0][2] = controller.railRight_.z;
		cameraRotation.m[1][0] = controller.railUp_.x;
		cameraRotation.m[1][1] = controller.railUp_.y;
		cameraRotation.m[1][2] = controller.railUp_.z;
		cameraRotation.m[2][0] = controller.railForward_.x;
		cameraRotation.m[2][1] = controller.railForward_.y;
		cameraRotation.m[2][2] = controller.railForward_.z;
		controller.worldTransform_.SetRotateQuat(
			Dict::MakeFromMatrix(Dict::Transpose(cameraRotation)));
		controller.worldTransform_.UpdateMatrix();
	}
};

namespace
{
	std::unique_ptr<IRailCameraMovementStrategy> CreateMovementStrategy(
		RailCameraController::Mode mode)
	{
		switch (mode)
		{
		case RailCameraController::Mode::Loop:
			return std::make_unique<LoopRailCameraStrategy>();
		case RailCameraController::Mode::VerticalDescent:
			return std::make_unique<VerticalDescentRailCameraStrategy>();
		}
		return std::make_unique<LoopRailCameraStrategy>();
	}
}

RailCameraController::RailCameraController()
	: movementStrategy_(std::make_unique<LoopRailCameraStrategy>())
{
}

RailCameraController::~RailCameraController() = default;

void RailCameraController::Initialize()
{
	Initialize(Mode::Loop);
}

void RailCameraController::Initialize(Mode mode)
{
	movementStrategy_ = CreateMovementStrategy(mode);
	controlPoints_.clear();
	stageProgressSpeed_ = 1.0f;
	isMovementEnabled_ = true;
	isCameraFollowEnabled_ = true;
	isCameraCoasting_ = false;
	cameraCoastTimer_ = 0.0f;
	currentDistance_ = 0.0f;
	travelledDistance_ = 0.0f;
	verticalStartHeight_ = 0.0f;

	worldTransform_.Initialize();
	worldTransform_.SetScale({ 1.0f, 1.0f, 1.0f });
	worldTransform_.SetRotate({ 0.0f, 0.0f, 0.0f });

	battleWorldTransform_.Initialize();
	battleWorldTransform_.SetScale({ 1.0f, 1.0f, 1.0f });
	battleWorldTransform_.SetRotate({ 0.0f, 0.0f, 0.0f });
	// Player(z=15) と Enemy(z=30) の初期中点。子側は +/-7.5 に移す。
	battleWorldTransform_.SetTranslate({ 0.0f, 0.0f, 22.5f });
	battleWorldTransform_.UpdateMatrix();

	movementStrategy_->Initialize(*this);
	// GamePlayScene::Initialize() で戦闘空間の親として即座に使われるため、
	// 最初のフレームを待たずにレールカメラの行列を確定する。
	worldTransform_.UpdateMatrix();
}

void RailCameraController::Update(Dict::Camera* mainCamera, const float& deltaTime)
{
#ifdef _DEBUG

	ImGui::Begin("ReilCamera");

	ImGui::Text("Mode: %s", movementStrategy_->GetName());
	ImGui::DragFloat3("Offset", &offset_.x, 0.1f);
	ImGui::DragFloat("MoveSpeed", &moveSpeed_, 0.1f);
	ImGui::Checkbox("MovementEnabled", &isMovementEnabled_);
	movementStrategy_->DrawDebugSettings(*this);
	ImGui::InputFloat("StageProgressDistance", &travelledDistance_, 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_ReadOnly);
	ImGui::InputFloat3("RailPos", &railPos_.x, "%.3f", ImGuiInputTextFlags_ReadOnly);

	ImGui::End();

#endif

	if (!mainCamera) return;
	const Dict::Vector3 previousCameraPosition = worldTransform_.GetTranslate();

	// 1. 毎フレーム「時間 × 速度」で実際の移動距離を加算する
	const float moveDistance = isMovementEnabled_
		? std::max(0.0f, moveSpeed_) * deltaTime
		: 0.0f;
	movementStrategy_->Update(*this, moveDistance, deltaTime);

	// --- 以降のベクトル計算やカメラ設定はそのまま流用 ---
	Dict::Vector3 forward = target_ - railPos_;
	forward = Dict::Normalize(forward);

	Dict::Vector3 upIndex = { 0.0f, 1.0f, 0.0f };
	Dict::Vector3 xAxis = Dict::Cross(upIndex, forward);
	float xLength = std::sqrt(xAxis.x * xAxis.x + xAxis.y * xAxis.y + xAxis.z * xAxis.z);
	if (xLength > kDirectionEpsilon) { xAxis.x /= xLength; xAxis.y /= xLength; xAxis.z /= xLength; } else { xAxis = { 1.0f, 0.0f, 0.0f }; }

	Dict::Vector3 localUp = Dict::Cross(forward, xAxis);
	movementStrategy_->ResolveFrameBasis(*this, forward, xAxis, localUp);

	Dict::Vector3 eyePos = {
		railPos_.x + xAxis.x * offset_.x + localUp.x * offset_.y + forward.x * offset_.z,
		railPos_.y + xAxis.y * offset_.x + localUp.y * offset_.y + forward.y * offset_.z,
		railPos_.z + xAxis.z * offset_.x + localUp.z * offset_.y + forward.z * offset_.z
	};

	worldTransform_.SetTranslate(eyePos);
	Dict::Matrix4x4 cameraRotation = Dict::MakeIdentity4x4();
	cameraRotation.m[0][0] = xAxis.x;
	cameraRotation.m[0][1] = xAxis.y;
	cameraRotation.m[0][2] = xAxis.z;
	cameraRotation.m[1][0] = localUp.x;
	cameraRotation.m[1][1] = localUp.y;
	cameraRotation.m[1][2] = localUp.z;
	cameraRotation.m[2][0] = forward.x;
	cameraRotation.m[2][1] = forward.y;
	cameraRotation.m[2][2] = forward.z;
	worldTransform_.SetRotateQuat(Dict::MakeFromMatrix(Dict::Transpose(cameraRotation)));
	worldTransform_.UpdateMatrix();

	if (isCameraFollowEnabled_)
	{
		mainCamera->SetRotateQuat(worldTransform_.GetRotateQuat());
		mainCamera->SetTranslate(worldTransform_.GetTranslate());
	}
	else if (isCameraCoasting_)
	{
		const float progress = std::clamp(
			cameraCoastTimer_ / cameraCoastDuration_, 0.0f, 1.0f);
		const float easedProgress = progress * progress * (3.0f - 2.0f * progress);
		const float speedRate =
			1.0f + (cameraCoastEndSpeedRate_ - 1.0f) * easedProgress;
		cameraCoastPosition_ +=
			(worldTransform_.GetTranslate() - previousCameraPosition) * speedRate;
		mainCamera->SetTranslate(cameraCoastPosition_);
		cameraCoastTimer_ += deltaTime;
	}
}

void RailCameraController::StartCameraCoast(
	float decelerationDuration, float endSpeedRate)
{
	isCameraFollowEnabled_ = false;
	isCameraCoasting_ = true;
	cameraCoastPosition_ = worldTransform_.GetTranslate();
	cameraCoastTimer_ = 0.0f;
	cameraCoastDuration_ = std::max(decelerationDuration, kDurationEpsilon);
	cameraCoastEndSpeedRate_ = std::clamp(endSpeedRate, 0.0f, 1.0f);
}

void RailCameraController::SetVerticalStartHeight(float height)
{
	movementStrategy_->SetVerticalStartHeight(*this, height);
}

RailCameraController::Mode RailCameraController::GetMode() const
{
	return movementStrategy_->GetMode();
}

void RailCameraController::SetOffset(const Dict::Vector3& offset)
{
	offset_ = offset;
	worldTransform_.SetTranslate(CalculateEyePosition());
	worldTransform_.UpdateMatrix();
}

Dict::Vector3 RailCameraController::CalculateEyePosition() const
{
	return railPos_ +
		railRight_ * offset_.x +
		railUp_ * offset_.y +
		railForward_ * offset_.z;
}

Dict::Matrix4x4 RailCameraController::GetRailFrameWorldMatrix() const
{
	Dict::Matrix4x4 matrix = Dict::MakeIdentity4x4();
	matrix.m[0][0] = railRight_.x;
	matrix.m[0][1] = railRight_.y;
	matrix.m[0][2] = railRight_.z;
	matrix.m[1][0] = railUp_.x;
	matrix.m[1][1] = railUp_.y;
	matrix.m[1][2] = railUp_.z;
	matrix.m[2][0] = railForward_.x;
	matrix.m[2][1] = railForward_.y;
	matrix.m[2][2] = railForward_.z;
	matrix.m[3][0] = railPos_.x;
	matrix.m[3][1] = railPos_.y;
	matrix.m[3][2] = railPos_.z;
	return matrix;
}

void RailCameraController::SetBattleSpaceParent(Dict::WorldTransform* parent)
{
	if (battleWorldTransform_.GetParent() == parent)
	{
		battleWorldTransform_.UpdateMatrix();
		if (parent)
		{
			battleWorldTransform_.SetWorldMatrix(battleWorldTransform_.GetWorldMatrix() * parent->GetWorldMatrix());
		}
		return;
	}
	if (battleWorldTransform_.GetParent() == nullptr)
	{
		// 初回だけは z=22.5 の初期ローカル配置をそのまま親へ載せる。
		battleWorldTransform_.SetParent(parent);
		battleWorldTransform_.UpdateMatrix();
		if (parent)
		{
			battleWorldTransform_.SetWorldMatrix(battleWorldTransform_.GetWorldMatrix() * parent->GetWorldMatrix());
		}
		return;
	}

	// 親の切り替え前後で戦闘空間のワールド姿勢を維持する。
	Dict::Matrix4x4 oldWorld = battleWorldTransform_.GetWorldMatrix();

	battleWorldTransform_.SetParent(parent);
	Dict::Matrix4x4 localMatrix = oldWorld;
	if (parent)
	{
		localMatrix = oldWorld * Dict::Inverse(parent->GetWorldMatrix());
	}

	battleWorldTransform_.SetTranslate(
	{
		localMatrix.m[3][0], localMatrix.m[3][1], localMatrix.m[3][2]
	});
	battleWorldTransform_.SetScale({ 1.0f, 1.0f, 1.0f });
	battleWorldTransform_.SetRotateQuat(Dict::MakeFromMatrix(localMatrix));
	battleWorldTransform_.UpdateMatrix();
	if (parent)
	{
		battleWorldTransform_.SetWorldMatrix(battleWorldTransform_.GetWorldMatrix() * parent->GetWorldMatrix());
	}
}

void RailCameraController::RecenterBattleSpace(
	Dict::Vector3& playerLocalPosition, Dict::Vector3& enemyLocalPosition)
{
	const Dict::Vector3 localMidpoint = (playerLocalPosition + enemyLocalPosition) * 0.5f;
	if (Dict::Length(localMidpoint) <= 0.00001f)
	{
		return;
	}

	// 原点を中点へ移し、同量を子から引くことでワールド位置を保存する。
	const Dict::Matrix4x4 localRotation = Dict::MakeRotateMatrix(battleWorldTransform_.GetRotateQuat());
	battleWorldTransform_.SetTranslate(battleWorldTransform_.GetTranslate() + Dict::TransformNormal(localMidpoint, localRotation));
	playerLocalPosition -= localMidpoint;
	enemyLocalPosition -= localMidpoint;

	battleWorldTransform_.UpdateMatrix();
	if (battleWorldTransform_.GetParent())
	{
		battleWorldTransform_.SetWorldMatrix(battleWorldTransform_.GetWorldMatrix() * battleWorldTransform_.GetParent()->GetWorldMatrix());
	}
}

void RailCameraController::Finalize()
{
	battleWorldTransform_.Finalize();
	worldTransform_.Finalize();
}

void RailCameraController::DrawDebugUI(const Dict::Camera* mainCamera, bool& isDebugCamera)
{
	if (isDebugCamera)
	{
		Dict::DebugDrawManager::GetInstance()->AddSphere(GetWorldPosition(), 0.2f, { 0.0f, 1.0f, 0.0f, 1.0f }, 12);
		Dict::DebugDrawManager::GetInstance()->AddLine(GetWorldPosition(), railPos_, {0.0f, 0.0f, 1.0f, 1.0f});
		Dict::DebugDrawManager::GetInstance()->AddSphere(railPos_, 0.2f, { 1.0f, 1.0f, 0.0f, 1.0f }, 12);
		Dict::DebugDrawManager::GetInstance()->AddSphere(target_, 0.2f, { 0.0f, 1.0f, 1.0f, 1.0f }, 12);
	}
	
	movementStrategy_->DrawRailDebug(*this);
}

void RailCameraController::BuildLenghthTable()
{
	lengthTable_.clear();
	totalLength_ = 0.0f;

	// 分割数（制御点の数やレールの長さに応じて 200~500 程度に調整）
	const uint32_t sampleCount = 400;

	// 始点 (t = 0.0) の座標
	Dict::Vector3 previousP = Dict::GetLoopSplinePosition(controlPoints_, 0.0f);
	lengthTable_.push_back({ 0.0f, 0.0f });

	for (uint32_t i = 1; i <= sampleCount; ++i)
	{
		float t = static_cast<float>(i) / static_cast<float>(sampleCount);
		Dict::Vector3 currentP = Dict::GetLoopSplinePosition(controlPoints_, t);

		// 前のサンプリング点からの微小距離を計算
		float diffX = currentP.x - previousP.x;
		float diffY = currentP.y - previousP.y;
		float diffZ = currentP.z - previousP.z;
		float segmentLength = std::sqrt(diffX * diffX + diffY * diffY + diffZ * diffZ);

		// 累積距離を更新してテーブルに登録
		totalLength_ += segmentLength;
		lengthTable_.push_back({ totalLength_, t });

		previousP = currentP;
	}
}

float RailCameraController::GetTFromDistance(float distance)
{
	if (lengthTable_.empty()) return 0.0f;

	// 距離をレール全長の範囲に収める。周回時だけ終端から先頭へ循環させる。
	if (distance < 0.0f) distance = 0.0f;
	if (distance > totalLength_)
	{
		distance = isLoop_ && totalLength_ > 0.0f
			? std::fmod(distance, totalLength_)
			: totalLength_;
	}

	// 二分探索で distance 以上の最初の要素（It）を検索
	auto it = std::lower_bound(lengthTable_.begin(), lengthTable_.end(), distance,
		[](const Dict::SplineSample& sample, float dist){
			return sample.distance < dist;
		});

	if (it == lengthTable_.begin()) return lengthTable_.front().t;
	if (it == lengthTable_.end()) return lengthTable_.back().t;

	// 見つかった位置とその手前の要素で線形補間を行う
	const auto& prevSample = *(it - 1);
	const auto& nextSample = *it;

	float denom = nextSample.distance - prevSample.distance;
	if (denom < kDurationEpsilon) return prevSample.t;

	// 距離の割合を算出し、tを補間
	float factor = (distance - prevSample.distance) / denom;
	return prevSample.t + (nextSample.t - prevSample.t) * factor;
}
