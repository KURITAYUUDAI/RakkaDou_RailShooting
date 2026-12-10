#pragma once

#include "json.hpp"
#include "MyMath.h"

namespace Dict
{

namespace JSONUtility
{
	bool TryReadVector3(const nlohmann::json& value, Vector3& output);
	bool TryReadVector4(const nlohmann::json& value, Vector4& output);

	Vector3 ReadVector3Or(
		const nlohmann::json& value, const Vector3& fallback);
	Vector4 ReadVector4Or(
		const nlohmann::json& value, const Vector4& fallback);
}

} // namespace Dict
