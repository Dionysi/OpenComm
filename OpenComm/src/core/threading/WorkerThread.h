#pragma once
#include "types.h"

#if defined (_WIN32)
#include <Windows.h>
#endif

// Forward declare the JobManager class to be able to befriend this.
namespace core
{
	class JobManager;

	class WorkerThread
	{

	public:
		/*
		* Destroy the created worker thread.
		*/
		~WorkerThread();

		/*
		* Create a worker thread and pin to logical core.
		* @param[in] logicalCoreID			Logical core index to which the thread is pinned.
		*/
		void Initialize(uint32 logicalCoreID);
		/*
		* Activates the worker thread.
		*/
		void Run();

	private:
		/*
		* Provides access to the private members of a WorkerThread to the JobManager.
		*/
		friend class JobManager;

		/*
		* Logical core ID on which the WorkerThread is running.
		*/
		uint32 m_LogicalCoreID;

#ifdef _WIN32
		/*
		* Handle to the Windows thread object.
		*/
		HANDLE m_ThreadHandle;
		/*
		* Windows event used for signaling the start of the worker thread.
		*/
		HANDLE m_StartEvent;
#endif
	};


}; // End of namespace core.