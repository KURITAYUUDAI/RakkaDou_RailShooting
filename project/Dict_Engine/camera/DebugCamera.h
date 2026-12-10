#pragma once
#include "../math/MyMath.h"
#include <Windows.h>
#include "Camera.h"

namespace Dict
{

/// <summary>
///  デバッグカメラ
/// </summary>
class DebugCamera : public Camera
{
public:
	DebugCamera();

	/// <summary>
	///  初期化
	/// </summary>
	void Initialize() override;

	/// <summary>
	///  更新
	/// </summary>
	void Update() override;

	void SetTargetPosition(WorldTransform* target) { target_ = target; }

private:

	Vector3 originRotate_;
	Vector3 originTranslate_;

	WorldTransform* target_ = nullptr;

	float radius_ = 0.0f;    // 原点からの距離
	float distanceOffset_ = 0.0f;
	float rotationSpeed_ = 0.0f; // ドラッグ速度の調整係数

	float theta_ = 0.0f;
	float phi_ = 0.0f;

	// マウス座標を取得
	int mouseX_, mouseY_;

};

} // namespace Dict
