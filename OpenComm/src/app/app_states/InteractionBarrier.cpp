#include "InteractionBarrier.h"

namespace app
{
	bool InteractionBarrier::TryClaim(void* ptr)
	{
		// Check if barrier was previously claimed.
		if (m_ClaimPtr)
		{
			return false;
		}

		// Nullptr was passed.
		if (!ptr)
		{
			return false;
		}

		// Claim the right to interaction.
		m_ClaimPtr = ptr;

		return true;
	}

	bool InteractionBarrier::Release(void* ptr)
	{
		// If barrier was not previously claimed, return success.
		if (!m_ClaimPtr)
		{
			return true;
		}

		// Check if the object that previously claimed the right to interaction tries to release.
		if (m_ClaimPtr == ptr)
		{
			m_ClaimPtr = nullptr;
			return true;
		}

		// A different object tries to release the interaction barrier.
		return false;
	}

	bool InteractionBarrier::IsClaimed(void* ptr)
	{
		// Check if claimed by object.
		if (ptr != nullptr)
		{
			return m_ClaimPtr = ptr;
		}

		return m_ClaimPtr != nullptr;
	}
}; // End of namespace app.


