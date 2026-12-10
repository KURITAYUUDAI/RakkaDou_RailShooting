#include "JSONUtility.h"

namespace Dict
{

namespace JSONUtility
{
	bool TryReadVector3(const nlohmann::json& value, Vector3& output)
	{
		if (!value.is_array() || value.size() != 3 ||
			!value[0].is_number() || !value[1].is_number() ||
			!value[2].is_number())
		{
			return false;
		}

		output = {
			value[0].get<float>(),
			value[1].get<float>(),
			value[2].get<float>(),
		};
		return true;
	}

	bool TryReadVector4(const nlohmann::json& value, Vector4& output)
	{
		if (!value.is_array() || value.size() != 4 ||
			!value[0].is_number() || !value[1].is_number() ||
			!value[2].is_number() || !value[3].is_number())
		{
			return false;
		}

		output = {
			value[0].get<float>(),
			value[1].get<float>(),
			value[2].get<float>(),
			value[3].get<float>(),
		};
		return true;
	}

	Vector3 ReadVector3Or(
		const nlohmann::json& value, const Vector3& fallback)
	{
		Vector3 result{};
		return TryReadVector3(value, result) ? result : fallback;
	}

	Vector4 ReadVector4Or(
		const nlohmann::json& value, const Vector4& fallback)
	{
		Vector4 result{};
		return TryReadVector4(value, result) ? result : fallback;
	}
}

} // namespace Dict
