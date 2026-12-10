#define NOMINMAX
#include "EnemyStageConfig.h"

#include "JSONUtility.h"
#include "Logger.h"
#include "ResourcePath.h"
#include "json.hpp"

#include <algorithm>
#include <array>
#include <fstream>

namespace
{
	using json = nlohmann::json;
	constexpr size_t kSmallEnemyRoleCount =
		static_cast<size_t>(SmallEnemyRole::Count);
	using SmallEnemyRoleConfigs = std::array<EnemyCreateConfig, kSmallEnemyRoleCount>;

	struct SmallEnemySpawnPreset
	{
		float railRatio;
		SmallEnemyRole role;
		Dict::Vector2 position;
	};

	// Common small-enemy tuning
	const EnemyCreateConfig kSmallEnemyCommonConfig = []
	{
		EnemyCreateConfig config;
		config.type = EnemyType::Small;
		config.scale = { 1.0f, 1.0f, 1.0f };
		config.position = { 0.0f, 0.0f, 12.0f };
		config.colliderRadius = 1.25f;
		config.spawnFogMargin = 20.0f;
		config.spawnApproachSpeed = 100.0f;
		config.spawnSettleDuration = 0.5f;
		config.forwardSpeed = 2.0f;
		config.escapeHorizontalSpeed = 10.0f;
		config.despawnHorizontalX = 12.0f;
		config.fadeNearDistance = 2.0f;
		config.fadeFarDistance = 7.0f;
		config.minimumAlpha = 0.15f;
		config.shotInterval = 3.0f;
		config.burstShotInterval = 0.2f;
		config.bulletSpeed = 0.0f;
		config.chargeDuration = 1.5f;
		config.chargeSpeed = 20.0f;
		config.rushDuration = 0.75f;
		config.maxRushDistance = 30.0f;
		config.approachDelay = 4.0f;
		config.approachDuration = 1.5f;
		config.approachStepDistance = 10.0f;
		config.nearDuration = 4.0f;
		config.escapeSpeed = 12.0f;
		config.farLineZ = 12.0f;
		config.nearLineZ = -2.0f;
		config.despawnLineZ = -15.0f;
		config.contactDamage = 1;
		return config;
	}();

	// Role-specific small-enemy tuning
	const std::array<int, kSmallEnemyRoleCount> kRoleHitPoints =
		{ 5, 8, 10, 15, 30 };
	const std::array<Dict::Vector4, kSmallEnemyRoleCount> kRoleColors = {{
		{ 0.35f, 0.55f, 1.0f, 1.0f },
		{ 1.0f, 0.65f, 0.2f, 1.0f },
		{ 1.0f, 0.2f, 0.2f, 1.0f },
		{ 0.35f, 1.0f, 0.45f, 1.0f },
		{ 0.75f, 0.25f, 1.0f, 1.0f },
	}};
	const std::array<float, kSmallEnemyRoleCount> kRoleBulletSpeeds =
		{ 15.0f, 15.0f, 0.0f, 15.0f, 15.0f };
	const float kApproacherFarLineZ = 55.0f;
	const float kEliteNearDuration = 6.0f;
	const int kContactRoleDamage = 5;

	// Built-in stage fallback placement
	const float kDefaultSmallEnemyPhaseDistance = 64.6188f;
	const std::array<SmallEnemySpawnPreset, 12> kDefaultSpawnPresets = {{
		{ 0.00f, SmallEnemyRole::Basic,      { -4.0f,  0.0f } },
		{ 0.08f, SmallEnemyRole::Basic,      {  4.0f,  1.0f } },
		{ 0.16f, SmallEnemyRole::Turret,     { -5.0f,  0.0f } },
		{ 0.24f, SmallEnemyRole::Charger,    { -3.0f, -3.0f } },
		{ 0.32f, SmallEnemyRole::Basic,      {  0.0f,  2.0f } },
		{ 0.40f, SmallEnemyRole::Approacher, { -3.0f, -2.0f } },
		{ 0.48f, SmallEnemyRole::Basic,      {  4.0f, -1.0f } },
		{ 0.56f, SmallEnemyRole::Turret,     {  5.0f,  1.0f } },
		{ 0.64f, SmallEnemyRole::Elite,      {  0.0f,  0.0f } },
		{ 0.74f, SmallEnemyRole::Charger,    {  3.0f, -3.0f } },
		{ 0.84f, SmallEnemyRole::Approacher, {  3.0f, -2.0f } },
		{ 0.92f, SmallEnemyRole::Basic,      {  0.0f, -1.0f } },
	}};

	size_t GetRoleIndex(SmallEnemyRole role)
	{
		return static_cast<size_t>(role);
	}

	Dict::Vector3 ReadSmallEnemyPosition(const json& value, const Dict::Vector3& fallback)
	{
		if (!value.is_array())
		{
			return fallback;
		}
		if (value.size() == 2)
		{
			return { value[0].get<float>(), value[1].get<float>(), fallback.z };
		}
		return Dict::JSONUtility::ReadVector3Or(value, fallback);
	}

	SmallEnemyRole ReadSmallEnemyRole(const std::string& value, bool& recognized)
	{
		const std::optional<SmallEnemyRole> role = ParseSmallEnemyRole(value);
		recognized = role.has_value();
		return role.value_or(SmallEnemyRole::Basic);
	}

	void ApplyEnemyValues(const json& source, EnemyCreateConfig& config)
	{
		if (source.contains("scale"))
		{
			config.scale = Dict::JSONUtility::ReadVector3Or(source["scale"], config.scale);
		}
		if (source.contains("position"))
		{
			config.position = Dict::JSONUtility::ReadVector3Or(source["position"], config.position);
		}
		if (source.contains("color"))
		{
			config.color = Dict::JSONUtility::ReadVector4Or(source["color"], config.color);
		}

		config.hitPoint = std::max(source.value("hitPoint", config.hitPoint), 1);
		config.colliderRadius = std::max(source.value("colliderRadius", config.colliderRadius), 0.0f);
		config.spawnFogMargin = std::max(
			source.value("spawnFogMargin", config.spawnFogMargin), 0.0f);
		config.spawnApproachSpeed = std::max(
			source.value("spawnApproachSpeed", config.spawnApproachSpeed), 0.0f);
		config.spawnSettleDuration = std::max(
			source.value("spawnSettleDuration", config.spawnSettleDuration), 0.0f);
		config.forwardSpeed = std::max(
			source.value("forwardSpeed", config.forwardSpeed), 0.0f);
		config.escapeHorizontalSpeed = std::max(
			source.value("escapeHorizontalSpeed", config.escapeHorizontalSpeed), 0.0f);
		config.despawnHorizontalX = std::max(
			source.value("despawnHorizontalX", config.despawnHorizontalX), 0.0f);
		config.fadeNearDistance = std::max(source.value("fadeNearDistance", config.fadeNearDistance), 0.0f);
		config.fadeFarDistance = std::max(
			source.value("fadeFarDistance", config.fadeFarDistance), config.fadeNearDistance);
		config.minimumAlpha = std::clamp(
			source.value("minimumAlpha", config.minimumAlpha), 0.0f, 1.0f);
		config.shotInterval = std::max(source.value("shotInterval", config.shotInterval), 0.01f);
		config.burstShotInterval = std::max(
			source.value("burstShotInterval", config.burstShotInterval), 0.01f);
		config.bulletSpeed = std::max(source.value("bulletSpeed", config.bulletSpeed), 0.0f);
		config.chargeDuration = std::max(source.value("chargeDuration", config.chargeDuration), 0.0f);
		config.chargeSpeed = std::max(source.value("chargeSpeed", config.chargeSpeed), 0.0f);
		config.rushDuration = std::max(source.value("rushDuration", config.rushDuration), 0.01f);
		config.maxRushDistance = std::max(
			source.value("maxRushDistance", config.maxRushDistance), 0.0f);
		config.approachDelay = std::max(source.value("approachDelay", config.approachDelay), 0.0f);
		config.approachDuration = std::max(
			source.value("approachDuration", config.approachDuration), 0.01f);
		config.approachStepDistance = std::max(
			source.value("approachStepDistance", config.approachStepDistance), 0.01f);
		config.nearDuration = std::max(source.value("nearDuration", config.nearDuration), 0.0f);
		config.escapeSpeed = std::max(source.value("escapeSpeed", config.escapeSpeed), 0.0f);
		config.farLineZ = source.value("farLineZ", config.farLineZ);
		config.nearLineZ = source.value("nearLineZ", config.nearLineZ);
		config.despawnLineZ = source.value("despawnLineZ", config.despawnLineZ);
		config.contactDamage = std::max(source.value("contactDamage", config.contactDamage), 0);
	}

	SmallEnemyRoleConfigs CreateRoleDefaults()
	{
		SmallEnemyRoleConfigs roles;
		for (size_t i = 0; i < roles.size(); ++i)
		{
			roles[i] = kSmallEnemyCommonConfig;
			roles[i].role = static_cast<SmallEnemyRole>(i);
			roles[i].hitPoint = kRoleHitPoints[i];
			roles[i].color = kRoleColors[i];
			roles[i].bulletSpeed = kRoleBulletSpeeds[i];
		}

		auto& charger = roles[GetRoleIndex(SmallEnemyRole::Charger)];
		charger.contactDamage = kContactRoleDamage;

		auto& approacher = roles[GetRoleIndex(SmallEnemyRole::Approacher)];
		approacher.farLineZ = kApproacherFarLineZ;

		auto& elite = roles[GetRoleIndex(SmallEnemyRole::Elite)];
		elite.nearDuration = kEliteNearDuration;
		elite.contactDamage = kContactRoleDamage;

		return roles;
	}
}

EnemyStageConfig EnemyStageConfig::CreateDefault()
{
	EnemyStageConfig config;
	config.smallEnemyPhaseDistance = kDefaultSmallEnemyPhaseDistance;
	config.smallEnemyContinuousRailFollowEnabled = false;
	const SmallEnemyRoleConfigs roles = CreateRoleDefaults();

	const auto add = [&config, &roles](
		float railRatio, SmallEnemyRole role, const Dict::Vector2& position)
		{
			SmallEnemySpawnConfig spawn;
			spawn.railRatio = railRatio;
			spawn.enemy = roles[GetRoleIndex(role)];
			spawn.enemy.position =
			{
				position.x,
				position.y,
				role == SmallEnemyRole::Charger ?
					spawn.enemy.nearLineZ : spawn.enemy.farLineZ
			};
			config.smallEnemies.push_back(spawn);
		};

	for (const SmallEnemySpawnPreset& preset : kDefaultSpawnPresets)
	{
		add(preset.railRatio, preset.role, preset.position);
	}

	config.boss = EnemyCreateConfig{};
	config.boss.type = EnemyType::Boss;
	return config;
}

bool EnemyStageConfig::Load(const std::string& relativePath)
{
	std::ifstream input(Dict::ResourcePath::MakeString(relativePath));
	if (!input.is_open())
	{
		Dict::Logger::Log("Enemy stage JSON was not found. Using built-in defaults.\n");
		return false;
	}

	try
	{
		json root;
		input >> root;

		EnemyStageConfig loaded = CreateDefault();
		loaded.smallEnemyPhaseDistance = std::max(
			root.value("smallEnemyPhaseDistance", loaded.smallEnemyPhaseDistance), 0.0f);
		loaded.smallEnemyContinuousRailFollowEnabled = root.value(
			"smallEnemyContinuousRailFollowEnabled",
			loaded.smallEnemyContinuousRailFollowEnabled);

		SmallEnemyRoleConfigs roleDefaults = CreateRoleDefaults();
		if (root.contains("smallEnemyDefaults"))
		{
			for (EnemyCreateConfig& roleConfig : roleDefaults)
			{
				ApplyEnemyValues(root["smallEnemyDefaults"], roleConfig);
			}
		}

		if (root.contains("smallEnemyRoleDefaults") &&
			root["smallEnemyRoleDefaults"].is_object())
		{
			for (auto iterator = root["smallEnemyRoleDefaults"].begin();
				iterator != root["smallEnemyRoleDefaults"].end(); ++iterator)
			{
				bool recognized = false;
				const SmallEnemyRole role = ReadSmallEnemyRole(iterator.key(), recognized);
				if (!recognized)
				{
					Dict::Logger::Log("Unknown small enemy role default: " +
						iterator.key() + ". Ignored.\n");
					continue;
				}
				ApplyEnemyValues(iterator.value(), roleDefaults[GetRoleIndex(role)]);
			}
		}

		if (root.contains("smallEnemies") && root["smallEnemies"].is_array())
		{
			loaded.smallEnemies.clear();
			for (const json& value : root["smallEnemies"])
			{
				const std::string roleName = value.value("role", "basic");
				bool recognized = false;
				const SmallEnemyRole role = ReadSmallEnemyRole(roleName, recognized);
				if (!recognized)
				{
					Dict::Logger::Log("Unknown small enemy role: " + roleName +
						". Falling back to basic.\n");
				}

				SmallEnemySpawnConfig spawn;
				spawn.railRatio = std::clamp(
					value.value("railRatio", 0.0f), 0.0f, 1.0f);
				spawn.enemy = roleDefaults[GetRoleIndex(role)];
				spawn.enemy.type = EnemyType::Small;
				spawn.enemy.role = role;
				ApplyEnemyValues(value, spawn.enemy);
				if (value.contains("position"))
				{
					spawn.enemy.position = ReadSmallEnemyPosition(
						value["position"], spawn.enemy.position);
				}
				spawn.enemy.position.z = role == SmallEnemyRole::Charger ?
					spawn.enemy.nearLineZ : spawn.enemy.farLineZ;
				loaded.smallEnemies.push_back(spawn);
			}
		}

		if (root.contains("boss"))
		{
			ApplyEnemyValues(root["boss"], loaded.boss);
		}
		loaded.boss.type = EnemyType::Boss;

		std::sort(loaded.smallEnemies.begin(), loaded.smallEnemies.end(),
			[](const SmallEnemySpawnConfig& lhs, const SmallEnemySpawnConfig& rhs)
			{
				return lhs.railRatio < rhs.railRatio;
			});

		*this = std::move(loaded);
		return true;
	}
	catch (const std::exception& exception)
	{
		Dict::Logger::Log(std::string("Failed to load enemy stage JSON: ") +
			exception.what() + "\nUsing built-in defaults.\n");
		return false;
	}
}
