#define NOMINMAX
#include "DebugCamera.h"
#include "InputManager.h"
#include "ImGuiManager.h"

namespace Dict
{

namespace
{
	// Orbit camera defaults
	const float kInitialRadius = 6.0f;
	const float kInitialTheta = 0.52f;
	const float kRotationSensitivity = 0.005f;

	// Orbit camera limits
	const float kPitchLimitRatio = 0.4999f;
	const float kMinimumRadius = 1.0f;
	const float kMaximumRadius = 20.0f;
	const float kMinimumDistanceOffset = -19.0f;
	const float kMaximumDistanceOffset = 100.0f;
}

DebugCamera::DebugCamera()
	: radius_(kInitialRadius), rotationSpeed_(kRotationSensitivity)
{
}

void DebugCamera::Initialize()
{
	Camera::Initialize();
	theta_ = kInitialTheta;
	phi_ = 0.0f;
}

void DebugCamera::Update()
{
#ifdef _DEBUG

	originRotate_ = rotate_;
	originTranslate_ = translate_;

	ImGui::Begin("DebugCameraWindow");

	if (InputManager::GetInstance()->PushMouse(1) && !ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow))
	{
		// ウィンドウ上ではない領域でのドラッグ
		ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Right, 0.0f);

		// カメラ角度に反映
		phi_ += delta.x * rotationSpeed_;
		theta_ += delta.y * rotationSpeed_;

		if (phi_ > kPi)
		{
			phi_ = phi_ - 2.0f * kPi;
		} else if (phi_ < -kPi)
		{
			phi_ = phi_ + 2.0f * kPi;
		}

		// ピッチを上下90°未満にクランプ
		const float limit = kPitchLimitRatio * kPi;
		theta_ = std::clamp(theta_, -limit, limit);

		ImGui::ResetMouseDragDelta(ImGuiMouseButton_Right);

		ImGui::Text("Delta x : %3.6f, y : %3.6f", delta.x, delta.y);

	}

	LONG wheel = InputManager::GetInstance()->MouseWheel(); // 前フレームとの差分
	radius_ -= wheel * kRotationSensitivity;
	radius_ = std::clamp(radius_, kMinimumRadius, kMaximumRadius);
	ImGui::DragFloat(
		"Distance Offset", &distanceOffset_, 0.1f,
		kMinimumDistanceOffset, kMaximumDistanceOffset);
	const float effectiveRadius =
		std::max(kMinimumRadius, radius_ + distanceOffset_);

	rotate_.x = phi_;
	rotate_.y = theta_;

	translate_.x = target_->GetTranslate().x + effectiveRadius * std::cos(theta_) * std::sin(phi_);
	translate_.y = target_->GetTranslate().y + effectiveRadius * std::sin(theta_);
	translate_.z = target_->GetTranslate().z + effectiveRadius * std::cos(theta_) * std::cos(phi_);

	viewMatrix_ = MakeLookAtMatrix(translate_, target_->GetTranslate(), { 0.0f, 1.0f, 0.0f });

	ImGui::Text("Target Pos : X:%3.2f, Y:%3.2f, Z:%3.2f", 
		target_->GetTranslate().x, target_->GetTranslate().y, target_->GetTranslate().z);
	ImGui::Text("Camera Distance : %3.2f", radius_);
	ImGui::Text("Effective Distance : %3.2f", effectiveRadius);

	ImGui::End();

	worldMatrix_ = Inverse(viewMatrix_);
	Matrix4x4 cameraRotation = worldMatrix_;
	cameraRotation.m[3][0] = 0.0f;
	cameraRotation.m[3][1] = 0.0f;
	cameraRotation.m[3][2] = 0.0f;
	rotateQuat_ = Normalize(MakeFromMatrix(Transpose(cameraRotation)));
	rotate_ = MakeToEuler(rotateQuat_);

	projectionMatrix_ = MakePerspectiveFovMatrix(fovY_, aspectRatio_, nearClip_, farClip_);

	Matrix4x4 backToFrontMatrix = MakeRotateYMatrix(kPi);
	billboardMatrix_ = Multiply(backToFrontMatrix, worldMatrix_);
	billboardMatrix_.m[3][0] = 0.0f;
	billboardMatrix_.m[3][1] = 0.0f;
	billboardMatrix_.m[3][2] = 0.0f;

	viewProjectionMatrix_ = Multiply(viewMatrix_, projectionMatrix_);

#endif
}

} // namespace Dict
