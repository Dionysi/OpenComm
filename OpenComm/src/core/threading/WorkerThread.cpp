#include "WorkerThread.h"
#include "core/error/FatalError.h"

#include "JobManager.h"

namespace core
{

#if defined (_WIN32)
	/*
	* Used to start the main-loop for a worker thread.
	* This function is to be passed to the CreateThread(...)
	* function as the LPTHREAD_START_ROUTINE.
	*/
	DWORD WorkerThreadProc(LPVOID lpParameter)
	{
		WorkerThread* thread = (WorkerThread*)lpParameter;
		thread->Run();
		return 0;
	}
#endif

	WorkerThread::~WorkerThread()
	{
#if defined (_WIN32)
		if (m_ThreadHandle)
			CloseHandle(m_ThreadHandle);
#endif
	}

	void WorkerThread::Initialize(uint32 logicalCoreID)
	{
		m_LogicalCoreID = logicalCoreID;

#if defined(_WIN32)
		m_StartEvent = CreateEventA(NULL, FALSE, FALSE, NULL);
		if (m_StartEvent == NULL)
		{
			ERROR("Failed to create start event.\n");
		}
		m_ThreadHandle = CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)&WorkerThreadProc, (LPVOID)this, 0, 0);
		if (m_ThreadHandle == NULL)
		{
			ERROR("Failed to create worker thread.\n");
		}
		SetThreadAffinityMask(m_ThreadHandle, (DWORD_PTR)(1) << logicalCoreID);
#endif
	}

	void WorkerThread::Run()
	{
		while (true)
		{
#if defined(_WIN32)
			// Wait for the start-signal.
			WaitForSingleObject(m_StartEvent, INFINITE);
#endif

			// Keep executing jobs until we run out.
			Job* job = JobManager::NextJob();
			while (job)
			{
				job->Execute();
				job = JobManager::NextJob();
			}

			// Signal for the thread that it is done.
			JobManager::ThreadDone(m_LogicalCoreID);
		}
	}


}; // End of namespace core.