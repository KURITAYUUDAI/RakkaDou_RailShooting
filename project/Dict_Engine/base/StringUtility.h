#pragma once
#include <string>

namespace Dict
{

namespace StringUtility
{
	std::wstring ConvertString(const std::string& str);

	std::string ConvertString(const std::wstring& str);
}

} // namespace Dict
