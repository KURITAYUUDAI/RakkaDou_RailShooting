#pragma once
#include "MyMath.h"
#include "object3d.h"
#include "WorldTransform.h"
#include <memory>

#include "collision/CollisionObserver.h"
#include "collision/Collider.h"

class Bullet : public Dict::ICollisionObserver
{
public:
	Bullet();

	enum class ID
	{
		kPlayer,
		kEnemy,
	};

public:
	/// <summary>
	/// 弾を初期化する。parent指定時はpositionとvelocityを親のローカル座標として扱う。
	/// </summary>
	void Initialize(
		const Dict::Vector3& position, const Dict::Vector3& velocity, const ID& id,
		const std::string& modelName, const Dict::WorldTransform* parent = nullptr);

	/// <summary>
	/// 更新
	/// </summary>
	void Update(const float& deltaTime);

	/// <summary>
	/// 描画
	/// </summary>
	void Draw();

	void Finalize();

	/*void OnCollision(const Enemy* enemy);*/

	/*void OnCollision(const Player* player);*/

	void OnCollision(
		Dict::Collider* self, Dict::Collider* other, const Dict::CollisionContact& contact) override;

	// 敵弾を近接攻撃で相殺し、同一フレーム内の後続衝突も無効化する。
	bool TryParry();

public: // 外部入出力
	const Dict::Vector3& GetScale() { return transform_.scale; }
	const Dict::Vector3& GetRotation() { return transform_.rotate; }
	const Dict::Vector3& GetTranslation() { return transform_.translate; }
	const Dict::Vector3& GetVelocity() { return velocity_; }
	const int32_t& GetDeathTimer(){ return deathTimer_; }
	bool GetIsRemove() const { return isRemove_; }
	const ID& GetID() { return id_; }

	// ワールドポジション
	const Dict::Vector3 GetWorldPosition() const;
	// AABB
	Dict::AABB GetAABB();

	Dict::Collider* GetCollider() { return collider_.get(); }

	void SetRotation(const Dict::Vector3& rotation) { transform_.rotate = rotation; }
	void SetSize(const Dict::Vector3& size) { size_ = size; }
	void SetTranslation(const Dict::Vector3& translation) { transform_.translate = translation; }
	void SetVelocity(const Dict::Vector3& velocity) { velocity_ = velocity; }

	void SetPsoName(const std::string& psoName){ object3d_->SetPsoName(psoName); }

private:
	void UpdateObjectAndCollider();

	std::unique_ptr<Dict::Object3d> object3d_;
	std::unique_ptr<Dict::Collider> collider_;
	const Dict::WorldTransform* parent_ = nullptr;

	Dict::EulerTransform transform_;

	Dict::Vector3 size_{};

	float speed_ = 0.0f;

	Dict::Vector3 direction_;

	Dict::Vector3 velocity_;

	ID id_;

	// 寿命
	static constexpr int32_t kLifeTime = 60 * 5;

	// デスタイマー
	int32_t deathTimer_ = kLifeTime;
	// システム的な削除許可フラグ
	bool isRemove_ = false;

	bool isJustAvoid_ = false;
};

