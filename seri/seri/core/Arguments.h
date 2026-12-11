#pragma once

#include "seri/core/Singleton.h"
#include "seri/logging/Logger.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace seri
{
	class Arguments : public seri::Singleton<Arguments>
	{
	public:
		static void Init(int argc, char* argv[])
		{
			auto& arguments = GetInstance()._arguments;
			arguments.clear();

			for (int i = 1; i < argc; i++)
			{
				std::string_view arg = argv[i];
				if (!arg.starts_with("-") || arg.size() == 1)
				{
					continue;
				}

				bool hasValue = i + 1 < argc && !std::string_view{ argv[i + 1] }.starts_with("-");
				arguments.emplace_back(arg.substr(1), hasValue ? argv[++i] : "");
			}

			LIB_LOGGER(info, arguments) << "count: " << arguments.size();
			for (const auto& [key, value] : arguments)
			{
				LIB_LOGGER(info, arguments) << " " << key << "=" << value;
			}
		}

		static bool Has(std::string_view name)
		{
			return Find(name) != nullptr;
		}

		static std::string_view Get(std::string_view name)
		{
			const std::string* value = Find(name);
			return value ? std::string_view{ *value } : std::string_view{};
		}

	protected:
		friend struct seri::Singleton<Arguments>;

		Arguments() = default;
		~Arguments() = default;

	private:
		static const std::string* Find(std::string_view name)
		{
			auto& arguments = GetInstance()._arguments;
			auto it = std::find_if(arguments.begin(), arguments.end(), [name](const auto& argument) { return argument.first == name; });
			return it == arguments.end() ? nullptr : &it->second;
		}

		std::vector<std::pair<std::string, std::string>> _arguments{};

	};
}
