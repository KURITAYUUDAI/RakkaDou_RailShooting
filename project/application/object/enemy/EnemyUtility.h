#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

using EnemyID = std::uint32_t;

enum class EnemyType
{
	Boss,
	Small,
};

enum class SmallEnemyRole
{
	Basic,
	Turret,
	Charger,
	Approacher,
	Elite,
	Count,
};

enum class SmallEnemyState
{
	Entering,
	SpawnWait,
	Ranged,
	Charging,
	Rushing,
	Approaching,
	NearCombat,
	Escaping,
	Count,
};

struct SmallEnemyRoleInfo
{
	SmallEnemyRole role;
	std::string_view jsonName;
	const char* displayName;
};

inline constexpr std::array<SmallEnemyRoleInfo,
	static_cast<std::size_t>(SmallEnemyRole::Count)> kSmallEnemyRoleInfos = {{
	{ SmallEnemyRole::Basic, "basic", "Basic" },
	{ SmallEnemyRole::Turret, "turret", "Turret" },
	{ SmallEnemyRole::Charger, "charger", "Charger" },
	{ SmallEnemyRole::Approacher, "approacher", "Approacher" },
	{ SmallEnemyRole::Elite, "elite", "Elite" },
}};

inline constexpr std::array<const char*,
	static_cast<std::size_t>(SmallEnemyState::Count)> kSmallEnemyStateNames = {{
	"Entering",
	"SpawnWait",
	"Ranged",
	"Charging",
	"Rushing",
	"Approaching",
	"NearCombat",
	"Escaping",
}};

inline constexpr std::size_t ToIndex(SmallEnemyRole role)
{
	return static_cast<std::size_t>(role);
}

inline constexpr std::size_t ToIndex(SmallEnemyState state)
{
	return static_cast<std::size_t>(state);
}

inline const char* ToString(SmallEnemyRole role)
{
	const std::size_t index = ToIndex(role);
	if (index >= kSmallEnemyRoleInfos.size())
	{
		return "Unknown";
	}
	return kSmallEnemyRoleInfos[index].displayName;
}

inline const char* ToString(SmallEnemyState state)
{
	const std::size_t index = ToIndex(state);
	if (index >= kSmallEnemyStateNames.size())
	{
		return "Unknown";
	}
	return kSmallEnemyStateNames[index];
}

inline std::optional<SmallEnemyRole> ParseSmallEnemyRole(std::string_view value)
{
	for (const SmallEnemyRoleInfo& info : kSmallEnemyRoleInfos)
	{
		if (info.jsonName == value)
		{
			return info.role;
		}
	}
	return std::nullopt;
}

enum class EnemyBattlePhase
{
	MoveToRanged,
	Ranged,
	Approach,
	CloseWait,
	CloseAttack,
	Recovery,
	Count,
};

inline constexpr std::size_t ToIndex(EnemyBattlePhase phase)
{
	return static_cast<std::size_t>(phase);
}
