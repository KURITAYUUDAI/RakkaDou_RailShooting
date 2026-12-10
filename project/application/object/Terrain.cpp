#define NOMINMAX
#include "Terrain.h"
#include "DistanceFogManager.h"
#include "ModelManager.h"
#include "Model.h"
#include "ImGuiManager.h"
#include "cave/CaveRailPath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>

namespace
{
	constexpr float kTwoPi = Dict::pi * 2.0f;

	uint32_t HashValue(uint32_t value)
	{
		value ^= value >> 16;
		value *= 0x7feb352du;
		value ^= value >> 15;
		value *= 0x846ca68bu;
		value ^= value >> 16;
		return value;
	}

	float HashToUnit(uint32_t seed, uint32_t index, uint32_t channel)
	{
		const uint32_t hash = HashValue(seed ^ HashValue(index + channel * 0x9e3779b9u));
		return static_cast<float>(hash & 0x00ffffffu) /
			static_cast<float>(0x01000000u);
	}

	Dict::Matrix4x4 MakeRailFrameMatrix(const RailFrame& frame, const Dict::Vector3& offset)
	{
		Dict::Matrix4x4 matrix = Dict::MakeIdentity4x4();
		matrix.m[0][0] = frame.normal.x;
		matrix.m[0][1] = frame.normal.y;
		matrix.m[0][2] = frame.normal.z;
		matrix.m[1][0] = frame.binormal.x;
		matrix.m[1][1] = frame.binormal.y;
		matrix.m[1][2] = frame.binormal.z;
		matrix.m[2][0] = frame.tangent.x;
		matrix.m[2][1] = frame.tangent.y;
		matrix.m[2][2] = frame.tangent.z;
		matrix.m[3][0] = frame.position.x + offset.x;
		matrix.m[3][1] = frame.position.y + offset.y;
		matrix.m[3][2] = frame.position.z + offset.z;
		return matrix;
	}

	Dict::Matrix4x4 MakeCrystalMatrix(
		const RailFrame& frame,
		const Dict::Vector3& offset,
		float angle,
		float wallRadius,
		float scale,
		float roll)
	{
		const Dict::Vector3 radial = Dict::Normalize(
			frame.normal * std::cos(angle) + frame.binormal * std::sin(angle));
		const Dict::Vector3 inward = -radial;
		const Dict::Vector3 circumferential = Dict::Normalize(Dict::Cross(frame.tangent, inward));
		const Dict::Vector3 localX = Dict::Normalize(
			frame.tangent * std::cos(roll) + circumferential * std::sin(roll));
		const Dict::Vector3 localZ = Dict::Normalize(Dict::Cross(localX, inward));
		const Dict::Vector3 position = frame.position + offset + radial * wallRadius;

		Dict::Matrix4x4 matrix = Dict::MakeIdentity4x4();
		matrix.m[0][0] = localX.x * scale;
		matrix.m[0][1] = localX.y * scale;
		matrix.m[0][2] = localX.z * scale;
		matrix.m[1][0] = inward.x * scale;
		matrix.m[1][1] = inward.y * scale;
		matrix.m[1][2] = inward.z * scale;
		matrix.m[2][0] = localZ.x * scale;
		matrix.m[2][1] = localZ.y * scale;
		matrix.m[2][2] = localZ.z * scale;
		matrix.m[3][0] = position.x;
		matrix.m[3][1] = position.y;
		matrix.m[3][2] = position.z;
		return matrix;
	}
}

class ITerrainModeStrategy
{
public:
	virtual ~ITerrainModeStrategy() = default;

	virtual void Initialize(Terrain& terrain) = 0;
	virtual void Update(
		Terrain& terrain,
		float deltaTime,
		const Dict::Vector3& referencePosition,
		float railDistance,
		const Dict::Vector3& pathWorldOffset,
		const Dict::Matrix4x4& railFrameWorldMatrix) = 0;
	virtual void Draw(Terrain& terrain) = 0;
	virtual void DrawDebugUI(Terrain& terrain) = 0;
	virtual void SetEntryMode(Terrain&, bool) {}
};

class GameplayTerrainStrategy final : public ITerrainModeStrategy
{
public:
	void Initialize(Terrain& terrain) override
	{
		Dict::ModelManager::GetInstance()->LoadModel("", "terrain.obj");

		terrain.object3d_ = std::make_unique<Dict::Object3d>();
		terrain.object3d_->Initialize();
		terrain.object3d_->SetModel("terrain.obj");

		terrain.transform_.scale = { 1.0f, 1.0f, 1.0f };
		terrain.transform_.rotate = { 0.0f, 0.0f, 0.0f };
		terrain.transform_.translate = { 0.0f, -5.0f, 0.0f };
	}

	void Update(
		Terrain& terrain, float, const Dict::Vector3&, float,
		const Dict::Vector3&, const Dict::Matrix4x4&) override
	{
		terrain.object3d_->SetTransform(terrain.transform_);
		terrain.object3d_->Update();
	}

	void Draw(Terrain& terrain) override
	{
		terrain.object3d_->Draw();
	}

	void DrawDebugUI(Terrain&) override {}
};

class TitleCaveTerrainStrategy final : public ITerrainModeStrategy
{
public:
	void Initialize(Terrain& terrain) override
	{
		terrain.InitializeLegacyCave(false);
	}

	void Update(
		Terrain& terrain, float deltaTime, const Dict::Vector3&, float,
		const Dict::Vector3&, const Dict::Matrix4x4&) override
	{
		for (size_t i = 0; i < terrain.caveObjects_.size(); ++i)
		{
			terrain.caveTransforms_[i].translate.y += terrain.caveSpeed_ * deltaTime;
			while (terrain.caveTransforms_[i].translate.y >=
				Terrain::kCaveSegmentLength_)
			{
				terrain.caveTransforms_[i].translate.y -=
					Terrain::kCaveRecycleDistance_;
			}
			terrain.caveObjects_[i]->SetTransform(terrain.caveTransforms_[i]);
			terrain.caveObjects_[i]->Update();
		}
	}

	void Draw(Terrain& terrain) override
	{
		terrain.DrawCaveObjects(false);
	}

	void DrawDebugUI(Terrain& terrain) override
	{
#ifdef _DEBUG
		ImGui::DragFloat("CaveSpeed", &terrain.caveSpeed_, 0.1f);
		terrain.DrawCaveDebugUI(false);
#endif
	}
};

class GameplayCaveTerrainStrategy final : public ITerrainModeStrategy
{
public:
	void Initialize(Terrain& terrain) override
	{
		if (terrain.caveRailPath_)
		{
			terrain.InitializeGameplayCave();
			return;
		}
		terrain.InitializeLegacyCave(true);
	}

	void Update(
		Terrain& terrain,
		float deltaTime,
		const Dict::Vector3& referencePosition,
		float railDistance,
		const Dict::Vector3& pathWorldOffset,
		const Dict::Matrix4x4& railFrameWorldMatrix) override
	{
		if (terrain.caveRailPath_)
		{
			terrain.UpdateGameplayCave(
				deltaTime, referencePosition, railDistance,
				pathWorldOffset, railFrameWorldMatrix);
			return;
		}
		terrain.UpdateLegacyGameplayCave(deltaTime, referencePosition);
	}

	void Draw(Terrain& terrain) override
	{
		terrain.DrawCaveObjects(true);
		if (!terrain.caveRailPath_)
		{
			return;
		}

		for (size_t i = 0; i < terrain.crystalObjects_.size(); ++i)
		{
			if (terrain.crystalVisibility_[i])
			{
				terrain.crystalObjects_[i]->Draw();
			}
		}
	}

	void DrawDebugUI(Terrain& terrain) override
	{
#ifdef _DEBUG
		ImGui::DragFloat("CaveSpeed", &terrain.caveSpeed_, 0.1f);
		ImGui::Checkbox(
			"GameplayCaveScrolling", &terrain.isGameplayCaveScrolling_);
		if (terrain.caveRailPath_)
		{
			ImGui::Text(
				"ViewerDistance: %.2f", terrain.gameplayCaveViewerDistance_);
			ImGui::Text("FieldSegments: %zu", terrain.caveObjects_.size());
			ImGui::Text("CrystalPool: %zu", terrain.crystalObjects_.size());
		}
		terrain.DrawCaveDebugUI(true);
#endif
	}

	void SetEntryMode(Terrain& terrain, bool enabled) override
	{
		if (terrain.isGameplayCaveEntryMode_ == enabled)
		{
			return;
		}

		terrain.isGameplayCaveEntryMode_ = enabled;
		if (terrain.caveRailPath_ || !enabled)
		{
			return;
		}

		for (size_t i = 0; i < terrain.caveTransforms_.size(); ++i)
		{
			terrain.caveTransforms_[i].translate = {
				0.0f,
				-Terrain::kCaveSegmentLength_ * (static_cast<float>(i) + 0.5f),
				0.0f,
			};
		}
	}
};

namespace
{
	std::unique_ptr<ITerrainModeStrategy> CreateTerrainModeStrategy(
		Terrain::Mode mode)
	{
		switch (mode)
		{
		case Terrain::Mode::Gameplay:
			return std::make_unique<GameplayTerrainStrategy>();
		case Terrain::Mode::TitleCave:
			return std::make_unique<TitleCaveTerrainStrategy>();
		case Terrain::Mode::GameplayCave:
			return std::make_unique<GameplayCaveTerrainStrategy>();
		}
		return std::make_unique<GameplayTerrainStrategy>();
	}
}

Terrain::Terrain() = default;
Terrain::~Terrain() = default;

void Terrain::Initialize(Mode mode, const CaveRailPath* caveRailPath)
{
	caveRailPath_ = caveRailPath;
	isGameplayCaveScrolling_ = false;
	isGameplayCaveEntryMode_ = false;
	modeStrategy_ = CreateTerrainModeStrategy(mode);
	modeStrategy_->Initialize(*this);
}

void Terrain::Update(float deltaTime)
{
	Update(deltaTime, { 0.0f, 0.0f, 0.0f });
}

void Terrain::Update(float deltaTime, const Dict::Vector3& referencePosition)

{
	Update(deltaTime, referencePosition, 0.0f, {}, Dict::MakeIdentity4x4());
}

void Terrain::Update(
	float deltaTime,
	const Dict::Vector3& referencePosition,
	float railDistance,
	const Dict::Vector3& pathWorldOffset,
	const Dict::Matrix4x4& railFrameWorldMatrix)
{
	modeStrategy_->Update(
		*this, deltaTime, referencePosition, railDistance,
		pathWorldOffset, railFrameWorldMatrix);

#ifdef _DEBUG
	ImGui::Begin("TerrainSetting");
	bool isDraw = isDraw_;
	if (ImGui::Checkbox("DrawTerrain", &isDraw))
	{
		isDraw_ = isDraw;
	}
	modeStrategy_->DrawDebugUI(*this);
	ImGui::End();
#endif
}

void Terrain::InitializeLegacyCave(bool centeredAroundOrigin)
{
	Dict::ModelManager::GetInstance()->LoadModel("Field", "OutField.obj");
	caveObjects_.reserve(kCaveObjectCount_);
	caveTransforms_.reserve(kCaveObjectCount_);
	caveVisibility_.reserve(kCaveObjectCount_);

	for (size_t i = 0; i < kCaveObjectCount_; ++i)
	{
		auto object = std::make_unique<Dict::Object3d>();
		object->Initialize();
		object->SetModel("OutField.obj");

		Dict::EulerTransform transform{};
		transform.scale = { 1.0f, 1.0f, 1.0f };
		transform.rotate = { 0.0f, 0.0f, 0.0f };
		if (centeredAroundOrigin)
		{
			const float centeredIndex =
				static_cast<float>(kCaveObjectCount_ / 2) - 1.0f -
				static_cast<float>(i);
			transform.translate =
				{ 0.0f, centeredIndex * kCaveSegmentLength_, 0.0f };
		}
		else
		{
			transform.translate =
				{ 0.0f, -kCaveSegmentLength_ * static_cast<float>(i), 0.0f };
		}

		caveObjects_.push_back(std::move(object));
		caveTransforms_.push_back(transform);
		caveVisibility_.push_back(true);
	}
}

void Terrain::UpdateLegacyGameplayCave(
	float deltaTime, const Dict::Vector3& referencePosition)
{
	auto* distanceFog = Dict::DistanceFogManager::GetInstance();
	const bool isFogEnabled = distanceFog->IsEnabled();
	const float fogEndDistance = distanceFog->GetEndDistance();

	for (size_t i = 0; i < caveObjects_.size(); ++i)
	{
		if (isGameplayCaveScrolling_)
		{
			caveTransforms_[i].translate.y += caveSpeed_ * deltaTime;
		}

		if (!isGameplayCaveEntryMode_)
		{
			while (caveTransforms_[i].translate.y - referencePosition.y >
				kCaveRecycleHalfDistance_)
			{
				caveTransforms_[i].translate.y -= kCaveRecycleDistance_;
			}
			while (caveTransforms_[i].translate.y - referencePosition.y <
				-kCaveRecycleHalfDistance_)
			{
				caveTransforms_[i].translate.y += kCaveRecycleDistance_;
			}
		}

		const Dict::Vector3 difference = caveTransforms_[i].translate - referencePosition;
		caveVisibility_[i] = !isFogEnabled ||
			Dict::Length(difference) - kOutFieldBoundingRadius_ <=
			fogEndDistance + kOutFieldVisibilityMargin_;

		caveObjects_[i]->SetTransform(caveTransforms_[i]);
		caveObjects_[i]->Update();
	}
}

void Terrain::DrawCaveObjects(bool useVisibility)
{
	for (size_t i = 0; i < caveObjects_.size(); ++i)
	{
		if (!useVisibility || caveVisibility_[i])
		{
			caveObjects_[i]->Draw();
		}
	}
}

void Terrain::DrawCaveDebugUI(bool showVisibility)
{
#ifdef _DEBUG
	for (size_t i = 0; i < caveTransforms_.size(); ++i)
	{
		ImGui::PushID(static_cast<int>(i));
		ImGui::DragFloat3(
			"CavePosition", &caveTransforms_[i].translate.x, 0.1f);
		if (showVisibility)
		{
			ImGui::Text(
				"Visible: %s", caveVisibility_[i] ? "true" : "false");
		}
		ImGui::PopID();
	}
#else
	(void)showVisibility;
#endif
}

void Terrain::InitializeGameplayCave()
{
	const CaveStageSettings& settings = caveRailPath_->GetSettings();
	Dict::ModelManager::GetInstance()->LoadModel("Field", "Field10m.obj");
	Dict::ModelManager::GetInstance()->LoadModel("Field", "Crystal.obj");
	BuildContinuousCaveModel();

	// 1周期がFog距離より十分長いため、前・現在・次の3周期だけを再利用する。
	constexpr size_t kCycleObjectCount = 3;
	caveObjects_.reserve(kCycleObjectCount);
	caveVisibility_.reserve(kCycleObjectCount);
	for (size_t i = 0; i < kCycleObjectCount; ++i)
	{
		auto object = std::make_unique<Dict::Object3d>();
		object->Initialize();
		object->SetModel("GameplayCaveTube");
		object->SetTexture("Field/Field.png");
		caveObjects_.push_back(std::move(object));
		caveVisibility_.push_back(true);
	}

	if (settings.crystal.enabled)
	{
		const float coverage = settings.field.spacing *
			static_cast<float>(settings.field.poolCount);
		const float minimumInterval = settings.crystal.spacingMode == CrystalSpacingMode::Fixed ?
			settings.crystal.fixedInterval : settings.crystal.randomMinInterval;
		const size_t crystalPoolCount = static_cast<size_t>(
			std::ceil(coverage / std::max(minimumInterval, 1.0f))) + 4;
		crystalObjects_.reserve(crystalPoolCount);
		crystalVisibility_.reserve(crystalPoolCount);
		for (size_t i = 0; i < crystalPoolCount; ++i)
		{
			auto object = std::make_unique<Dict::Object3d>();
			object->Initialize();
			object->SetModel("Crystal.obj");
			crystalObjects_.push_back(std::move(object));
			crystalVisibility_.push_back(false);
		}
	}

	gameplayCaveScrollAnchor_ = Dict::MakeIdentity4x4();
}

void Terrain::BuildContinuousCaveModel()
{
	auto* modelManager = Dict::ModelManager::GetInstance();
	if (modelManager->FindModel("GameplayCaveTube"))
	{
		return;
	}

	Dict::Model* sourceModel = modelManager->FindModel("Field10m.obj");
	if (!sourceModel || sourceModel->GetMeshCount() == 0)
	{
		return;
	}

	const Dict::MeshGeometry& source = sourceModel->GetMesh(0);
	const float repeatLength = caveRailPath_->GetRepeatLength();
	const size_t segmentCount = std::max<size_t>(
		1, static_cast<size_t>(std::ceil(repeatLength / 10.0f)));
	const float segmentSpan = repeatLength / static_cast<float>(segmentCount);
	const float caveStartDistance = caveRailPath_->GetTotalEntryLength();

	// Field10mには側面に加えてローカルY方向を向く前後の蓋が含まれている。
	// 元メッシュを区画ごとに丸ごと複製すると、境界で蓋が重なって強い鏡面反射を
	// 発生させるため、側面だけを抽出して境界リングを共有する連続チューブを作る。
	struct CaveLane
	{
		Dict::Vector3 positionSum{};
		Dict::Vector3 normalSum{};
		Dict::Vector4 colorSum{};
		Dict::Vector2 startUvSum{};
		Dict::Vector2 endUvSum{};
		uint32_t vertexCount = 0;
		uint32_t startUvCount = 0;
		uint32_t endUvCount = 0;
	};

	using CaveLaneKey = std::tuple<int64_t, int64_t, int64_t, int64_t, int64_t>;
	const auto quantize = [](float value)
	{
		return static_cast<int64_t>(std::llround(value * 10000.0f));
	};
	const auto makeLaneKey = [&quantize](const Dict::VertexData& vertex)
	{
		return CaveLaneKey{
			quantize(vertex.position.x),
			quantize(vertex.position.z),
			quantize(vertex.normal.x),
			quantize(vertex.normal.z),
			quantize(vertex.texcoord.x),
		};
	};

	std::map<CaveLaneKey, uint32_t> laneLookup;
	std::vector<CaveLane> lanes;
	std::vector<int32_t> sourceVertexLanes(source.vertices.size(), -1);
	std::vector<std::array<uint32_t, 3>> sideTriangles;
	sideTriangles.reserve(source.indices.size() / 3);

	for (size_t indexOffset = 0; indexOffset + 2 < source.indices.size(); indexOffset += 3)
	{
		const std::array<uint32_t, 3> triangle =
		{
			source.indices[indexOffset],
			source.indices[indexOffset + 1],
			source.indices[indexOffset + 2],
		};
		const bool isSideTriangle = std::all_of(
			triangle.begin(), triangle.end(),
			[&source](uint32_t vertexIndex)
			{
				return vertexIndex < source.vertices.size() &&
					std::abs(source.vertices[vertexIndex].normal.y) < 0.5f;
			});
		if (!isSideTriangle)
		{
			continue;
		}

		sideTriangles.push_back(triangle);
		for (uint32_t sourceVertexIndex : triangle)
		{
			if (sourceVertexLanes[sourceVertexIndex] >= 0)
			{
				continue;
			}

			const Dict::VertexData& sourceVertex = source.vertices[sourceVertexIndex];
			const CaveLaneKey key = makeLaneKey(sourceVertex);
			auto [laneIterator, inserted] = laneLookup.try_emplace(
				key, static_cast<uint32_t>(lanes.size()));
			if (inserted)
			{
				lanes.emplace_back();
			}

			const uint32_t laneIndex = laneIterator->second;
			sourceVertexLanes[sourceVertexIndex] = static_cast<int32_t>(laneIndex);
			CaveLane& lane = lanes[laneIndex];
			lane.positionSum += Dict::Vector3{
				sourceVertex.position.x, 0.0f, sourceVertex.position.z };
			lane.normalSum += sourceVertex.normal;
			lane.colorSum = lane.colorSum + sourceVertex.color;
			++lane.vertexCount;

			// ローカル+Yが区画の開始、-Yが区画の終了に対応する。
			if (sourceVertex.position.y >= 0.0f)
			{
				lane.startUvSum += sourceVertex.texcoord;
				++lane.startUvCount;
			}
			else
			{
				lane.endUvSum += sourceVertex.texcoord;
				++lane.endUvCount;
			}
		}
	}

	if (lanes.empty() || sideTriangles.empty())
	{
		return;
	}

	Dict::MeshGeometry continuous;
	// InsertMesh() が生成モデルへ用意するマテリアルは添字0の1件だけ。
	// OBJ側のmaterialIndex（Field10mでは1）を引き継ぐと描画時に範囲外参照になる。
	continuous.materialIndex = 0;
	continuous.vertices.reserve(lanes.size() * (segmentCount + 1));
	continuous.indices.reserve(sideTriangles.size() * 3 * segmentCount);

	for (size_t boundaryIndex = 0; boundaryIndex <= segmentCount; ++boundaryIndex)
	{
		const float railDistance = caveStartDistance +
			static_cast<float>(boundaryIndex) * segmentSpan;
		const RailFrame frame = caveRailPath_->GetFrame(railDistance);
		for (const CaveLane& lane : lanes)
		{
			const float vertexDivisor = static_cast<float>(std::max(lane.vertexCount, 1u));
			const Dict::Vector3 crossSectionPosition = lane.positionSum * (1.0f / vertexDivisor);
			const Dict::Vector3 sourceNormal = Dict::Normalize(lane.normalSum * (1.0f / vertexDivisor));
			const Dict::Vector2 startUv = lane.startUvCount > 0 ?
				lane.startUvSum * (1.0f / static_cast<float>(lane.startUvCount)) :
				lane.endUvSum * (1.0f / static_cast<float>(std::max(lane.endUvCount, 1u)));
			const Dict::Vector2 endUv = lane.endUvCount > 0 ?
				lane.endUvSum * (1.0f / static_cast<float>(lane.endUvCount)) : startUv;
			Dict::Vector2 uvStep = endUv - startUv;
			if (std::abs(uvStep.x) > 0.5f)
			{
				uvStep.x = std::copysign(std::round(std::abs(uvStep.x)), uvStep.x);
			}
			if (std::abs(uvStep.y) > 0.5f)
			{
				uvStep.y = std::copysign(std::round(std::abs(uvStep.y)), uvStep.y);
			}

			Dict::VertexData vertex{};
			const Dict::Vector3 position = frame.position +
				frame.normal * crossSectionPosition.x +
				frame.binormal * crossSectionPosition.z;
			vertex.position = { position.x, position.y, position.z, 1.0f };
			vertex.normal = Dict::Normalize(
				frame.normal * sourceNormal.x -
				frame.tangent * sourceNormal.y +
				frame.binormal * sourceNormal.z);
			vertex.texcoord = startUv + uvStep * static_cast<float>(boundaryIndex);
			vertex.color = lane.colorSum * (1.0f / vertexDivisor);
			continuous.vertices.push_back(vertex);
		}
	}

	for (size_t segmentIndex = 0; segmentIndex < segmentCount; ++segmentIndex)
	{
		const float segmentStartDistance = caveStartDistance +
			static_cast<float>(segmentIndex) * segmentSpan;
		const float segmentEndDistance = segmentStartDistance + segmentSpan;
		const float segmentCenterDistance =
			(segmentStartDistance + segmentEndDistance) * 0.5f;
		if (!caveRailPath_->IsUnderground(segmentCenterDistance))
		{
			continue;
		}

		for (const std::array<uint32_t, 3>& triangle : sideTriangles)
		{
			for (uint32_t sourceVertexIndex : triangle)
			{
				const int32_t laneIndex = sourceVertexLanes[sourceVertexIndex];
				if (laneIndex < 0)
				{
					continue;
				}
				const size_t boundaryIndex = source.vertices[sourceVertexIndex].position.y >= 0.0f ?
					segmentIndex : segmentIndex + 1;
				continuous.indices.push_back(static_cast<uint32_t>(
					boundaryIndex * lanes.size() + static_cast<size_t>(laneIndex)));
			}
		}
	}

	modelManager->InsertMesh("GameplayCaveTube", std::move(continuous));
}

void Terrain::UpdateGameplayCave(
	float deltaTime,
	const Dict::Vector3& referencePosition,
	float railDistance,
	const Dict::Vector3& pathWorldOffset,
	const Dict::Matrix4x4& railFrameWorldMatrix)
{
	const CaveStageSettings& settings = caveRailPath_->GetSettings();
	gameplayCavePathOffsetY_ = pathWorldOffset.y;
	if (isGameplayCaveScrolling_)
	{
		if (!isGameplayCaveScrollAnchorInitialized_)
		{
			gameplayCaveViewerDistance_ = railDistance;
			gameplayCaveScrollAnchor_ = railFrameWorldMatrix;
			isGameplayCaveScrollAnchorInitialized_ = true;
		}
		gameplayCaveViewerDistance_ += caveSpeed_ * deltaTime;
	}
	else
	{
		gameplayCaveViewerDistance_ = railDistance;
		gameplayCaveScrollAnchor_ = railFrameWorldMatrix;
		isGameplayCaveScrollAnchorInitialized_ = false;
	}

	auto* distanceFog = Dict::DistanceFogManager::GetInstance();
	const bool isFogEnabled = distanceFog->IsEnabled();
	const float fogEndDistance = distanceFog->GetEndDistance();
	const Dict::Vector3 pathOffset = { 0.0f, gameplayCavePathOffsetY_, 0.0f };
	const float caveStartDistance = caveRailPath_->GetTotalEntryLength();
	const float repeatLength = caveRailPath_->GetRepeatLength();
	const int64_t viewerCycle = repeatLength > 0.0f ?
		std::max<int64_t>(0, static_cast<int64_t>(std::floor(
			std::max(0.0f, gameplayCaveViewerDistance_ - caveStartDistance) /
			repeatLength))) : 0;
	const int64_t firstCycle = std::max<int64_t>(0, viewerCycle - 1);
	for (size_t i = 0; i < caveObjects_.size(); ++i)
	{
		const int64_t cycleIndex = firstCycle + static_cast<int64_t>(i);
		const Dict::Vector3 cycleTranslation = pathOffset +
			caveRailPath_->GetSettings().repeatOffset * static_cast<float>(cycleIndex);
		const Dict::Matrix4x4 sourceWorld = Dict::MakeTranslateMatrix(cycleTranslation);
		const Dict::Matrix4x4 displayWorld = MakeDisplayMatrix(sourceWorld, gameplayCaveViewerDistance_);
		caveVisibility_[i] = true;
		caveObjects_[i]->Update(&displayWorld, nullptr, false);
	}

	const float forwardCoverage = settings.field.spacing *
		static_cast<float>(settings.field.poolCount);
	EnsureCrystalPlacements(gameplayCaveViewerDistance_ + forwardCoverage);
	const float crystalStartDistance = std::max(
		caveStartDistance + settings.crystal.entranceClearance,
		gameplayCaveViewerDistance_ - settings.field.behindDistance);
	auto placement = std::lower_bound(
		crystalPlacements_.begin(), crystalPlacements_.end(), crystalStartDistance,
		[](const CrystalPlacement& value, float distance)
		{
			return value.distance < distance;
		});
	for (size_t i = 0; i < crystalObjects_.size(); ++i)
	{
		while (placement != crystalPlacements_.end() &&
			!caveRailPath_->IsUnderground(placement->distance))
		{
			++placement;
		}

		if (placement == crystalPlacements_.end() ||
			placement->distance > gameplayCaveViewerDistance_ + forwardCoverage)
		{
			crystalVisibility_[i] = false;
			continue;
		}

		const RailFrame frame = caveRailPath_->GetFrame(placement->distance);
		const Dict::Matrix4x4 sourceWorld = MakeCrystalMatrix(
			frame, pathOffset, placement->angle, settings.crystal.wallRadius,
			placement->scale, placement->roll);
		const Dict::Matrix4x4 displayWorld = MakeDisplayMatrix(sourceWorld, gameplayCaveViewerDistance_);
		const Dict::Vector3 displayPosition =
			{ displayWorld.m[3][0], displayWorld.m[3][1], displayWorld.m[3][2] };
		crystalVisibility_[i] = !isFogEnabled ||
			Dict::Length(displayPosition - referencePosition) <= fogEndDistance + 15.0f;
		crystalObjects_[i]->Update(&displayWorld, nullptr, false);
		++placement;
	}
}

void Terrain::EnsureCrystalPlacements(float requiredDistance)
{
	const CaveCrystalSettings& settings = caveRailPath_->GetSettings().crystal;
	if (!settings.enabled)
	{
		return;
	}

	const float firstDistance = caveRailPath_->GetTotalEntryLength() +
		settings.entranceClearance;
	while (crystalPlacements_.empty() || crystalPlacements_.back().distance < requiredDistance)
	{
		const uint32_t index = static_cast<uint32_t>(crystalPlacements_.size());
		const float intervalRate = HashToUnit(settings.seed, index, 0);
		const float interval = settings.spacingMode == CrystalSpacingMode::Fixed ?
			settings.fixedInterval :
			settings.randomMinInterval +
			(settings.randomMaxInterval - settings.randomMinInterval) * intervalRate;
		CrystalPlacement placement;
		placement.distance = crystalPlacements_.empty() ?
			firstDistance : crystalPlacements_.back().distance + interval;
		placement.angle = HashToUnit(settings.seed, index, 1) * kTwoPi;
		placement.scale = settings.scaleMin +
			(settings.scaleMax - settings.scaleMin) * HashToUnit(settings.seed, index, 2);
		placement.roll = HashToUnit(settings.seed, index, 3) * kTwoPi;
		crystalPlacements_.push_back(placement);
	}
}

Dict::Matrix4x4 Terrain::MakeDisplayMatrix(
	const Dict::Matrix4x4& sourceWorld, float viewerDistance) const
{
	if (!isGameplayCaveScrolling_ || !isGameplayCaveScrollAnchorInitialized_)
	{
		return sourceWorld;
	}
	const RailFrame viewerFrame = caveRailPath_->GetFrame(viewerDistance);
	const Dict::Matrix4x4 viewerWorld = MakeRailFrameMatrix(
		viewerFrame, { 0.0f, gameplayCavePathOffsetY_, 0.0f });
	return sourceWorld * Dict::Inverse(viewerWorld) * gameplayCaveScrollAnchor_;
}

void Terrain::SetGameplayCaveScrolling(bool enabled)
{
	if (isGameplayCaveScrolling_ == enabled)
	{
		return;
	}
	isGameplayCaveScrolling_ = enabled;
	isGameplayCaveScrollAnchorInitialized_ = false;
}

void Terrain::SetGameplayCaveEntryMode(bool enabled)
{
	modeStrategy_->SetEntryMode(*this, enabled);
}

void Terrain::Draw()
{
	if (isDraw_)
	{
		modeStrategy_->Draw(*this);
	}
}

void Terrain::Finalize()
{
	caveObjects_.clear();
	caveTransforms_.clear();
	caveVisibility_.clear();
	crystalObjects_.clear();
	crystalVisibility_.clear();
	crystalPlacements_.clear();
	object3d_.reset();
}
