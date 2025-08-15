#pragma once
#include "types.h"

namespace app
{

	class InteractionBarrier
	{

	private:

		/*
		* Stores the pointer that was passed when the object was claimed.
		* Whenever this pointer is NULL, it indicates that the right to
		* interaction can be claimed.
		*/
		void* m_ClaimPtr = nullptr;

	public:

		/*
		* Try to claim the interaction barrier.
		* @param[in] ptr		Pointer to the object that claims the right to interaction.
		* @returns				True if successfully claimed, false if already occupied.
		*/
		bool TryClaim(void* ptr);
		/*
		* Releases the claim on the interaction barrier.
		* @param[in] ptr			Pointer of the object that previously claimed the right to interaction.
		* @returns					True if successfully released. False otherwise.
		*/
		bool Release(void* ptr);
		/*
		* Retrieve whether the interaction barrier has 
		* been claimed.
		* @param[in, optional] ptr			If not null, checks if the barrier is claimed by the passed pointer.
		*/
		bool IsClaimed(void* ptr = nullptr);

	}; // End of class InteractionBarrier.

}; // End of namespace app.


