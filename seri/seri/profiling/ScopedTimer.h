#pragma once

#include "seri/logging/Logger.h"

#include <chrono>
#include <string>
#include <source_location>

namespace seri::profiling
{
	class ScopedTimer
	{
	public:
		ScopedTimer(const char* module, std::string name, std::source_location location = std::source_location::current())
			:
			_module(module),
			_name(std::move(name)),
			_location(location),
			_begTime(std::chrono::steady_clock::now())
		{
		}

		~ScopedTimer()
		{
			double timeTakenMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - _begTime).count();

			LIB_LOGGER_AT(info, _module, _location.file_name(), static_cast<int>(_location.line()), _location.function_name()) << _name << " in " << timeTakenMs << " ms";
		}

		ScopedTimer(const ScopedTimer&) = delete;
		ScopedTimer& operator=(const ScopedTimer&) = delete;

	private:
		const char* _module;
		std::string _name;
		std::source_location _location;
		std::chrono::steady_clock::time_point _begTime;

	};
}
