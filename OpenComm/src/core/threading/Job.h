#pragma once

namespace core
{
	class Job
	{

	public:
		/*
		* Override with thread functionality.
		*/
		virtual void Execute() = 0;

	}; // End of class Job.

}; // End of namespace core.
