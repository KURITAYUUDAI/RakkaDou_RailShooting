#pragma once
#include "ICameraController.h"
#include "SplineCurve.h"
#include <memory>

class CaveRailPath;
class IRailCameraMovementStrategy;
class LoopRailCameraStrategy;
class VerticalDescentRailCameraStrategy;

class RailCameraController :public ICameraController
{
public:
	enum class Mode
	{
		Loop,
		VerticalDescent,
	};

	RailCameraController();
	~RailCameraController();

	void Initialize() override;
	void Initialize(Mode mode);
	void Update(Camera* mainCamera, const float& deltaTime) override;
	void Finalize() override;
	void DrawDebugUI(const Camera* mainCamera, bool& isDebugCamera) override;

	void BuildLenghthTable();
	float GetTFromDistance(float distance);
	float GetTotalLength() const { return totalLength_; }
	float GetCurrentDistance() const { return currentDistance_; }
	float GetTravelledDistance() const { return travelledDistance_; }
	void SetLoop(bool isLoop) { isLoop_ = isLoop; }
	bool IsLoop() const { return isLoop_; }
	void SetMovementEnabled(bool enabled) { isMovementEnabled_ = enabled; }
	bool IsMovementEnabled() const { return isMovementEnabled_; }
	void SetCameraFollowEnabled(bool enabled) { isCameraFollowEnabled_ = enabled; }
	bool IsCameraFollowEnabled() const { return isCameraFollowEnabled_; }
	void StartCameraCoast(float decelerationDuration, float endSpeedRate);
	void SetMoveSpeed(float speed) { moveSpeed_ = speed < 0.0f ? 0.0f : speed; }
	float GetMoveSpeed() const { return moveSpeed_; }
	void SetOffset(const Vector3& offset);
	const Vector3& GetOffset() const { return offset_; }
	void ResetTravelledDistance() { travelledDistance_ = 0.0f; }
	void SetTravelledDistance(float distance)
	{
		travelledDistance_ = distance < 0.0f ? 0.0f : distance;
	}
	void SetVerticalStartHeight(float height);
	Mode GetMode() const;
	void SetCaveRailPath(const CaveRailPath* caveRailPath) { caveRailPath_ = caveRailPath; }
	const Vector3& GetRailPosition() const { return railPos_; }
	Vector3 GetPathWorldOffset() const { return { 0.0f, verticalPathOffset_, 0.0f }; }
	Matrix4x4 GetRailFrameWorldMatrix() const;

	WorldTransform* GetBattleWorldTransform() { return &battleWorldTransform_; }
	const WorldTransform* GetBattleWorldTransform() const { return &battleWorldTransform_; }
	void SetBattleSpaceParent(WorldTransform* parent);
	void RecenterBattleSpace(Vector3& playerLocalPosition, Vector3& enemyLocalPosition);

private:
	static constexpr float kDirectionEpsilon = 0.001f;
	static constexpr float kDurationEpsilon = 0.0001f;

	friend class LoopRailCameraStrategy;
	friend class VerticalDescentRailCameraStrategy;

	Vector3 CalculateEyePosition() const;

	std::unique_ptr<IRailCameraMovementStrategy> movementStrategy_;

	std::vector<Vector3> controlPoints_;

	Vector3 railPos_ = {0.0f, 0.0f, 0.0f};
	Vector3 target_ = {0.0f, 0.0f, 0.0f};
	Vector3 railRight_ = { 1.0f, 0.0f, 0.0f };
	Vector3 railUp_ = { 0.0f, 0.0f, 1.0f };
	Vector3 railForward_ = { 0.0f, -1.0f, 0.0f };
	const CaveRailPath* caveRailPath_ = nullptr;

	std::vector<SplineSample> lengthTable_; // 距離逆引き用テーブル
	float totalLength_ = 0.0f;              // レール全体の総延長（長さ）

	float currentDistance_ = 0.0f;          // カメラが実際に進んだ表示上の距離
	float travelledDistance_ = 0.0f;        // 敵フェーズ進行用。ループしても巻き戻さない累積距離
	float verticalStartHeight_ = 0.0f;       // 垂直降下を開始するワールドY
	float verticalPathOffset_ = 0.0f;        // JSONレールを開始高度へ合わせるワールドY補正
	float moveSpeed_ = 5.0f;                // 移動速度 (1秒間に進むメートル数)
	float stageProgressSpeed_ = 1.0f;        // 垂直降下中の敵出現進行速度
	bool isMovementEnabled_ = true;
	bool isCameraFollowEnabled_ = true;
	bool isCameraCoasting_ = false;
	Vector3 cameraCoastPosition_{};
	float cameraCoastTimer_ = 0.0f;
	float cameraCoastDuration_ = 1.0f;
	float cameraCoastEndSpeedRate_ = 0.0f;
	bool isLoop_ = true;                    // 終端到達後に先頭へ戻って周回するか

	float targetRange_ = 0.5f;
	
	Vector3 offset_ = { 1.0f, 1.0f, 0.0f };

	WorldTransform battleWorldTransform_;
};

