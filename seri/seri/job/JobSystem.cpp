#include "Seripch.h"

#include "seri/job/JobSystem.h"
#include "seri/logging/Logger.h"

#include <atomic>
#include <latch>

namespace seri
{
	void JobSystem::Init()
	{
		JobSystem& instance = GetInstance();

		if (!instance._workers.empty())
		{
			return;
		}

		int workerCount = std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1);

		instance._workers.reserve(workerCount);
		for (int i = 0; i < workerCount; i++)
		{
			instance._workers.emplace_back([&instance, i](std::stop_token stopToken) { instance.Work(stopToken, i); });
		}

		LIB_LOGGER(info, job) << "job system started with " << workerCount << " workers";
	}

	void JobSystem::Shutdown()
	{
		GetInstance()._workers.clear();
	}

	void JobSystem::Submit(std::function<void()> job)
	{
		JobSystem& instance = GetInstance();

		if (instance._workers.empty())
		{
			job();
			return;
		}

		{
			std::lock_guard<std::mutex> lock(instance._mutex);
			instance._jobs.push_back(std::move(job));
		}

		instance._condition.notify_one();
	}

	void JobSystem::ParallelFor(int count, const std::function<void(int)>& fn)
	{
		SERI_PROFILER_ZONE_SCOPED;

		if (count <= 0)
		{
			return;
		}

		std::shared_ptr<std::atomic<int>> next = std::make_shared<std::atomic<int>>(0);
		std::shared_ptr<std::latch> latch = std::make_shared<std::latch>(count);

		auto run = [next, latch, count, &fn]()
			{
				SERI_PROFILER_ZONE_SCOPED;

				while (true)
				{
					int index = next->fetch_add(1);
					if (index >= count)
					{
						return;
					}

					try
					{
						fn(index);
					}
					catch (const std::exception& e)
					{
						LIB_LOGGER(error, job) << "parallel for index " << index << " failed: " << e.what();
					}

					latch->count_down();
				}
			};

		int helperCount = std::min(GetWorkerCount(), count - 1);
		for (int i = 0; i < helperCount; i++)
		{
			Submit(run);
		}

		run();
		latch->wait();
	}

	void JobSystem::Work(std::stop_token stopToken, int index)
	{
		std::string name = "seri worker " + std::to_string(index);
		SERI_PROFILER_THREAD_NAME(name.c_str());

		while (true)
		{
			std::function<void()> job;

			{
				std::unique_lock<std::mutex> lock(_mutex);

				if (!_condition.wait(lock, stopToken, [this]() { return !_jobs.empty(); }))
				{
					return;
				}

				job = std::move(_jobs.front());
				_jobs.pop_front();
			}

			try
			{
				job();
			}
			catch (const std::exception& e)
			{
				LIB_LOGGER(error, job) << "job failed: " << e.what();
			}
		}
	}
	
	int JobSystem::GetWorkerCount()
	{
		return static_cast<int>(GetInstance()._workers.size());
	}
}
