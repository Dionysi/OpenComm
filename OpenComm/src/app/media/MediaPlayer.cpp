#include "MediaPlayer.h"
#include "core/debug/Log.h"

namespace app
{

	bool MediaPlayer::GetPaused()
	{
		return m_Paused;
	}

	bool MediaPlayer::GetMuted()
	{
		return m_Muted;
	}

	float32 MediaPlayer::GetVolume()
	{
		return m_Volume;
	}

}; // End of namespace app.