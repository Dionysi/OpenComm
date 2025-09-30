#pragma once
#include "types.h"
#include "WorkerThread.h"
#include "Job.h"

#if defined(_WIN32)
#include <Windows.h>
#endif

namespace core
{

	class JobManager
	{

	private:
		/*
		* Indicates whether the job manager was previously initialized.
		*/
		static bool s_Initialized;
		/*
		* The number of active worker threads. One per logical core.
		*/
		static uint32 s_NumWorkerThreads;
		/*
		* Buffer for the worker threads.
		*/
		static WorkerThread* s_ThreadPool;
		/*
		* Number of jobs remaining in the job pool.
		*/
		static uint32 s_JobsRemaining;
		/*
		* Pool of queued jobs, ready to be executed.
		*/
		static Job** s_JobPool;

#if defined(_WIN32)
		/*
		* One event handle per worker thread used to signal that a thread finished processing.
		*/
		static HANDLE* s_ThreadFinishedEvents;
		/*
		* Lock used for jobs to fetch the next job.
		*/
		static CRITICAL_SECTION s_CriticalSection;
#endif

	public:

		/*
		* Retrieve the number of logical processor (CPU) cores and
		* initialize worker threads for each logical core.
		*/
		static void StartUp();
		/*
		* Shuts down the worker threads and deallocates any previously allocated recourses.
		*/
		static void ShutDown();

		/*
		* Add a job to the job queue. Note that the user must destroy the
		* job objects themselves after execution.
		* @param[in] job		Pointer to managed job object.
		*/
		static void QueueJob(Job* job);

		/*
		* Retrieve the next job in the job pool.
		* @returns		Next job in the job pool. Returns NULL if no
		*/
		static Job* NextJob();
		/*
		* A WorkerThread can call this function with their logical core id to signal the JobManager that the thread is done.
		* @param[in] threadID			Logical thread ID of the calling WorkerThread.
		*/
		static void ThreadDone(uint32 threadID);

		/*
		* Execute all previously queued jobs and block until finished.
		*/
		static void ExecuteJobs();

		/*
		* Retrieve the total number of worker threads.
		*/
		static uint32 nbworkerthreads();

	}; // End of class JobManager.

}; // End of namespace core.