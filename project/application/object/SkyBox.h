#pragma once
#include "DirectXBase.h"
#include "object3d.h"
#include "MyMath.h"
#include "Model.h"
#include "ModelUtility.h"
#include "MaterialInstance.h"

class SkyBox
{
public:
	/*struct TransformationMatrix
	{
		Matrix4x4 wvp;
		Matrix4x4 world;
	};*/

public:
	void Initialize();
	void Update();
	void Draw();
	void Finalize();

public:
	void SetCamera(Dict::Camera* camera){ camera_ = camera; }

	uint32_t GetEnvironmentTextureIndex() const;
private:

	// VertexResourceを作成
	void CreateVertexResource();

	// IndexResourceを作成
	void CreateIndexResource();

	Dict::ModelData CreateSkyBox();

private:
	std::string psoName_ = "SkyBox";
	Dict::PSOManager::BlendMode blendMode_ = Dict::PSOManager::BlendMode::Normal;
	Dict::PSOManager::FillMode fillMode_ = Dict::PSOManager::FillMode::kSolid;

	Dict::Camera* camera_;
	std::unique_ptr<Dict::ModelData> modelData_;
	std::unique_ptr<Dict::MaterialInstance> material_;

	Dict::WorldTransform worldTransform_;
};