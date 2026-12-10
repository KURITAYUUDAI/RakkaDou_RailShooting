#pragma once

#include "MyMath.h"

#include <memory>

namespace Dict { class Camera; }
namespace Dict { class CameraManager; }
class CaveRailPath;
namespace Dict { class Object3d; }
namespace Dict { class ParticleManager; }
class RailCameraController;
class SkyBox;
class Terrain;

struct CaveGameplayEnvironmentDependencies
{
	Dict::Camera& camera;
	Dict::CameraManager& cameraManager;
	RailCameraController& railCamera;
	CaveRailPath& railPath;
	Dict::ParticleManager& particleManager;
};

struct CaveGameplayEnvironmentConfig
{
	CaveGameplayEnvironmentConfig();

	Dict::Vector3 entranceScale{};
	Dict::Vector3 entrancePosition{};
	Dict::Vector3 groundScale{};
	Dict::Vector3 groundPosition{};

	float normalRailSpeed = 0.0f;
	float fogBaseStart = 0.0f;
	float fogBaseEnd = 0.0f;
	float fogEndPlaneScale = 0.0f;
	float fogEndPlaneOffset = 0.0f;

	float windMinRadius = 0.0f;
	float windMaxRadius = 0.0f;
	float windMinDepth = 0.0f;
	float windMaxDepth = 0.0f;
	float windMinLength = 0.0f;
	float windMaxLength = 0.0f;
	float windMaxEmitRate = 0.0f;
	float windAlpha = 0.0f;
};

class CaveGameplayEnvironment
{
public:
	CaveGameplayEnvironment(
		CaveGameplayEnvironmentDependencies dependencies,
		CaveGameplayEnvironmentConfig config = {});
	~CaveGameplayEnvironment();

	void Initialize();
	void Finalize();

	void UpdateWorld(float deltaTime, bool updateEntryField);
	void UpdateFog(float playerHeight);
	void UpdateWindLines(
		float deltaTime,
		const Dict::Vector3& playerWorldPosition,
		float currentSpeed,
		bool active);

	void Draw(bool drawEntryField, bool drawTerrain = true);

	void SetEntryMode(bool enabled);
	Terrain& GetTerrain();
	SkyBox& GetSkyBox();
	uint32_t GetEnvironmentTextureIndex() const;

private:
	void InitializeWindLines();
	void InitializeEntryField();
	void UpdateFogEndPlane();

private:
	static constexpr const char* kWindLineGroup = "stage_entry_wind_line";

	CaveGameplayEnvironmentDependencies dependencies_;
	CaveGameplayEnvironmentConfig config_;
	bool initialized_ = false;
	float windEmitAccumulator_ = 0.0f;

	std::unique_ptr<SkyBox> skyBox_;
	std::unique_ptr<Terrain> terrain_;
	std::unique_ptr<Dict::Object3d> entrance_;
	std::unique_ptr<Dict::Object3d> ground_;
	std::unique_ptr<Dict::Object3d> fogEndPlane_;
};
