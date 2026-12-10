#include "Logger.h"
#include <Windows.h>
#include <string>

namespace Dict
{

namespace Logger
{
	void Log(const std::string& message)
	{
		OutputDebugStringA(message.c_str());
	}
}

} // namespace Dict
