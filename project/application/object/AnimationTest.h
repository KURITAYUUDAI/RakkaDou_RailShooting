#pragma once
#include "object3d.h"
#include "MyMath.h"
#include "Model.h"
#include <memory>

#include <vector>
#include "../tool/effect/DissolveManager.h"

#include "Animation/AnimatedObject3d.h"


class AnimationTest
{
public:

	struct SkinningInformation
	{
		uint32_t numVertices;
	};

public:
	void Initialize();
	void Update(float deltaTime);
	void Draw();
	void Finalize();

public: // 外部入出力

	// セッター
	void SetPsoName(const std::string& psoName){ psoName_ = psoName; }
	void SetBlendMode(const Dict::PSOManager::BlendMode& blendMode){ blendMode_ = blendMode; }
	void SetFillMode(const Dict::PSOManager::FillMode& fillMode){ fillMode_ = fillMode; }
	
	void SetScale(const Dict::Vector3& scale){ transform_.scale = scale; }
	void SetRotate(const Dict::Vector3& rotate){ transform_.rotate = rotate; }
	void SetTranslate(const Dict::Vector3& translate){ transform_.translate = translate; }

	void SetEnvironmentTextureIndex(const uint32_t& index) { environmentTextureIndex_ = index; }

	void SetThreshold(const float threshold) { dissolveParams_.threshold = threshold; }
	void SetEdgeColor(const Dict::Vector4& edgeColor) { dissolveParams_.edgeColor = edgeColor; }

	// ゲッター
	const std::string& GetPsoName() const { return psoName_; }
	const Dict::PSOManager::BlendMode& GetBlendMode() const { return blendMode_; }
	const Dict::PSOManager::FillMode& GetFillMode() const { return fillMode_; }

	const Dict::Vector3& GetScale() const { return transform_.scale; }
	const Dict::Vector3& GetRotate() const { return transform_.rotate; }
	const Dict::Vector3& GetTranslate() const { return transform_.translate; }

	const float& GetThreshold() { return dissolveParams_.threshold; }
	const Dict::Vector4& GetEdgeColor() { return dissolveParams_.edgeColor; }


private:

	std::string psoName_ = "Environment";
	Dict::PSOManager::BlendMode blendMode_ = Dict::PSOManager::BlendMode::Normal;
	Dict::PSOManager::FillMode fillMode_ = Dict::PSOManager::FillMode::kSolid;

	std::string computePsoName_ = "Skinning";

	std::shared_ptr<const Dict::AnimatedModelAsset> animatedModelAsset_;
	std::unique_ptr<Dict::AnimatedObject3d> animatedObject3d_;

	uint32_t environmentTextureIndex_ = 0;

	Dict::DissolveParams dissolveParams_;

	//AnimationSet animationSet_;
	//AnimationPlayer animationPlayer_;

	//SkeletonAsset skeletonAsset_;
	//SkeletonPose skeletonPose_;

	//std::vector<std::optional<MeshSkinBinding>> skinBindings_;
	//std::vector<std::unique_ptr<MeshSkin>> meshSkins_;

	Dict::EulerTransform transform_;
};

