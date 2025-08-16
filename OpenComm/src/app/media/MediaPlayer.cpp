#include "MediaPlayer.h"
#include "core/debug/Log.h"

namespace app
{

	uint32 MediaPlayer::s_NextMediaPlayerID = 0;


	MediaPlayer::MediaPlayer()
		// Assign the unique media player id.
		: m_UniquePlayerID(s_NextMediaPlayerID++)
	{

	}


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


	MediaMetaData MediaPlayer::GetMetaData()
	{
		return m_MetaData;
	}

	uint32 MediaPlayer::GetID()
	{
		return m_UniquePlayerID;
	}


	void MediaPlayer::SetPlaybackOffset(uint64 offset)
	{
		m_MetaData.playbackOffset = offset;
	}

}; // End of namespace app.