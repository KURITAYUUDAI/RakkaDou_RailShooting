#include "ICameraController.h"

namespace Dict
{

Vector3 ICameraController::GetWorldPosition()
{
	Matrix4x4 worldMatrix = worldTransform_.GetWorldMatrix();

	// ワールド座標を入れる変数
	Vector3 worldPos;
	// ワールド行列の平行移動成分を取得（ワールド座標）
	worldPos.x = worldMatrix.m[3][0];
	worldPos.y = worldMatrix.m[3][1];
	worldPos.z = worldMatrix.m[3][2];

	return worldPos;
}

} // namespace Dict
