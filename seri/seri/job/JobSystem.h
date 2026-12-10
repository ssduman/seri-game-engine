#pragma once

#include "seri/core/Singleton.h"

#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#include <functional>
#include <stop_token>
#include <condition_variable>

namespace seri
{
	class JobSystem : public seri::Singleton<JobSystem>
	{
	public:
		static void Init();

		static void Shutdown();

		static void Submit(std::function<void()> job);

		static void ParallelFor(int count, const std::function<void(int)>& fn);

		static int GetWorkerCount();

	protected:
		friend struct seri::Singleton<JobSystem>;

		JobSystem() = default;
		~JobSystem() = default;

	private:
		void Work(std::stop_token stopToken, int index);

		std::mutex _mutex{};
		std::condition_variable_any _condition{};
		std::deque<std::function<void()>> _jobs{};
		std::vector<std::jthread> _workers{};

	};
}
