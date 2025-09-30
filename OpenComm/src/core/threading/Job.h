#pragma once

namespace core
{
	struct Job
	{
		/*
		* Override with thread functionality.
		*/
		virtual void Execute() = 0;

	}; // End of struct Job.

}; // End of namespace core.
