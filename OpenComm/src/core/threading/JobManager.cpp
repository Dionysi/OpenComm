#include "JobManager.h"

#if defined(_WIN32)
#include <sysinfoapi.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <unistd.h>
#endif

#include "core/error/FatalError.h"

// Constraint maximum number of jobs to 128.
#define MAX_JOBS 128

namespace core
{
	bool JobManager::s_Initialized = false;
	uint32 JobManager::s_NumWorkerThreads = 0;
	WorkerThread* JobManager::s_ThreadPool = NULL;
	uint32 JobManager::s_JobsRemaining = 0;
	Job** JobManager::s_JobPool = NULL;
#if defined(_WIN32)
	HANDLE* JobManager::s_ThreadFinishedEvents = NULL;
	CRITICAL_SECTION JobManager::s_CriticalSection;
#endif

	void JobManager::StartUp()
	{
		// Ignore multiple Initialize() calls.
		if (s_Initialized) return;

		// Retrieve the number of logical processors.
#if defined(_WIN32)
		SYSTEM_INFO sysInfo; GetSystemInfo(&sysInfo);
		s_NumWorkerThreads = sysInfo.dwNumberOfProcessors;
#elif defined(__APPLE__) || defined(__linux__)
		s_NumWorkerThreads = sysconf(_SC_NPROCESSORS_ONLN);
#endif

		// Initialize the worker threads.
		s_ThreadPool = new WorkerThread[s_NumWorkerThreads];

		// Initialize the thread events.
#if defined(_WIN32)
		s_ThreadFinishedEvents = new HANDLE[s_NumWorkerThreads];
		for (int32 i = 0; i < s_NumWorkerThreads; i++)
		{
			s_ThreadFinishedEvents[i] = CreateEventA(NULL, false, false, NULL);
		}
		InitializeCriticalSection(&s_CriticalSection);
#elif defined(__APPLE__) || defined(__linux__)
#endif

		// Initialize the worker threads.
		for (int32 i = 0; i < s_NumWorkerThreads; i++)
		{
			s_ThreadPool[i].Initialize(i);
		}
		s_JobPool = new Job * [MAX_JOBS];
		s_JobsRemaining = 0;

		s_Initialized = true;
	}

	void JobManager::ShutDown()
	{
		if (!s_Initialized) return;

		delete[] s_ThreadPool;
		delete[] s_JobPool;

#if defined(_WIN32)
		for (int i = 0; i < s_NumWorkerThreads; i++)
		{
			CloseHandle(s_ThreadFinishedEvents[i]);
		}
#endif
		delete[] s_ThreadFinishedEvents;

#if defined(_WIN32)
		DeleteCriticalSection(&s_CriticalSection);
#elif defined(__APPLE__) || defined(__linux__)
#endif

		s_Initialized = false;
	}

	void JobManager::QueueJob(Job* job)
	{
		if (s_JobsRemaining == MAX_JOBS)
		{
			ERROR("Maximum number of jobs exceeded.");
		}
		s_JobPool[s_JobsRemaining++] = job;
	}

	Job* JobManager::NextJob()
	{
		Job* job = nullptr;

#if defined(_WIN32)
		EnterCriticalSection(&s_CriticalSection);
#elif defined(__APPLE__) || defined(__linux__)
#endif
		if (s_JobsRemaining > 0) job = s_JobPool[--s_JobsRemaining];
#if defined(_WIN32)
		LeaveCriticalSection(&s_CriticalSection);
#elif defined(__APPLE__) || defined(__linux__)
#endif
		return job;
	}

	void JobManager::ThreadDone(uint32 threadID)
	{
		// Signal the job manager that the worker thread finished processing jobs.
		SetEvent(s_ThreadFinishedEvents[threadID]);
	}

	void JobManager::ExecuteJobs()
	{
#if defined(_WIN32)
		// Signal each worker thread to start processing jobs.
		for (int i = 0; i < s_NumWorkerThreads; i++)
		{
			SetEvent(s_ThreadPool[i].m_StartEvent);
		}

		// Wait for each job to finish.
		WaitForMultipleObjects(s_NumWorkerThreads, s_ThreadFinishedEvents, true, INFINITE);
#elif defined(__APPLE__) || defined(__linux__)
#endif
	}

	uint32 JobManager::nbworkerthreads()
	{
		return s_NumWorkerThreads;
	}


}; // End of namespace core.