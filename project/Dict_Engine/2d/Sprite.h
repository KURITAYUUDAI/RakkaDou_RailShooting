#pragma once
#include "myMath.h"
#include "DirectXBase.h"
#include "SpriteManager.h"
#include "WorldTransform.h"
#include "PSOManager.h"

namespace Dict
{

class Sprite
{
public:

	struct VertexData
	{
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

	struct Material
	{
		Vector4 color;
		int32_t enableLighting;
		float padding[3];
		Matrix4x4 uvTransform;
	};

	struct TransformationMatrix
	{
		Matrix4x4 WVP;
		Matrix4x4 World;
	};

public:

	void Initialize(const std::string& textureFilePath);

	void Update();

	void Draw();

	void Finalize();

	// テクスチャサイズをイメージに合わせる
	void AdjustTextureSize();

public:		// 外部入出力

	// セッター
	void SetPsoName(const std::string& psoName){ psoName_ = psoName; }
	void SetBlendMode(const PSOManager::BlendMode& blendMode){ blendMode_ = blendMode; }
	void SetFillMode(const PSOManager::FillMode& fillMode){ fillMode_ = fillMode; }

	void SetAnchorPoint(const Vector2& anchorPoint){ anchorPoint_ = anchorPoint; }

	void SetPosition(const Vector2& position){ position_ = position; }
	void SetRotation(const float& rotation){ rotation_ = rotation; }
	void SetSize(const Vector2& size){ size_ = size; }
	void SetColor(const Vector4& color){ materialData_->color = color; }

	void SetTextureLeftTop(const Vector2& textureLeftTop){ textureLeftTop_ = textureLeftTop; }
	void SetTextureSize(const Vector2& textureSize){ textureSize_ = textureSize; }
	void SetFlipX(const bool& isFlipX){ isFlipX_ = isFlipX; }
	void SetFlipY(const bool& isFlipY){ isFlipY_ = isFlipY; }

	void SetUVScale(const Vector3& scale){ uvTransform_.scale = scale; }
	void SetUVRotate(const Vector3& rotate){ uvTransform_.rotate = rotate; }
	void SetUVTranslate(const Vector3& translate){ uvTransform_.translate = translate; }

	void SetTexture(const std::string& textureFilePath);

	// ゲッター
	const std::string& GetPsoName() const { return psoName_; }
	const PSOManager::BlendMode& GetBlendMode() const { return blendMode_; }
	const PSOManager::FillMode& GetFillMode() const { return fillMode_; }
	
	const Vector2& GetAnchorPoint(){ return anchorPoint_; }

	const Vector2 GetPosition(){ return position_; }
	const float GetRotation(){ return rotation_; }
	const Vector2 GetSize(){ return size_; }
	const Vector4& GetColor() const { return materialData_->color; }

	const Vector2& GetTextureLeftTop(){ return textureLeftTop_; }
	const Vector2& GetTextureSize(){ return textureSize_; }
	const bool& GetIsFlipX(){ return isFlipX_; }
	const bool& GetIsFlipY(){ return isFlipY_; }

	EulerTransform GetUVTransform() { return uvTransform_; }

	


private:	// 静的関数

	// VertexResourceをIndex方式で作成
	void CreateVertexResource();

	// MaterialResourceを作成
	void CreateMaterialResource();

private:	// 静的変数

	SpriteManager* spriteManager_ = nullptr;

	// バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_ = nullptr;

	// バッファリソース内のデータを指すポインタ
	VertexData* vertexData_ = nullptr;
	uint32_t* indexData_ = nullptr;

	// バッファリソースの使い道を補足するバッファビュー
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};


	// マテリアル用バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_ = nullptr;

	// バッファリソース内のデータを指すポインタ
	Material* materialData_ = nullptr;

	std::string psoName_;
	PSOManager::BlendMode blendMode_ = PSOManager::BlendMode::Normal;
	PSOManager::FillMode fillMode_ = PSOManager::FillMode::kSolid;

	// アンカーポイント
	Vector2 anchorPoint_ = {0.0f, 0.0f};

	// 位置
	Vector2 position_ = { 0.0f, 0.0f };
	// 回転
	float rotation_ = 0.0f;
	// サイズ
	Vector2 size_ = { 100.0f, 100.0f };

	// トランスフォーム
	WorldTransform worldTransform_;
	// WVP行列
	Matrix4x4 worldViewProjectionMatrix_ = {};

	// テクスチャ左上座標
	Vector2 textureLeftTop_ = { 0.0f, 0.0f };
	// テクスチャ切りだしサイズ
	Vector2 textureSize_ = { 0.0f, 0.0f };

	// 左右フリップ
	bool isFlipX_ = false;
	// 上下フリップ
	bool isFlipY_ = false;

	// UVトランスフォーム
	EulerTransform uvTransform_ = { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} };
	// UVトランスフォーム行列
	Matrix4x4 uvTransformMatrix_ = {};

	
	// テクスチャファイルパス
	std::string textureFilePath_ = "";
};

} // namespace Dict
