#include "MediaPlayer.h"
#include "core/debug/Log.h"
#include "AudioPlayer.h"
#include "VideoPlayer.h"

namespace app
{

	uint32 MediaPlayer::s_NextMediaPlayerID = 0;

	std::unique_ptr<MediaPlayer> MediaPlayer::Create(string path)
	{
		AudioData audioData{ 0, 0, std::vector<int16>() };
		FrameDecodingData frameDecodingData{};
		VideoPlayerData videoPlayerData{};

		// Contains audio stream.
		if (AudioPlayer::DecodeAudio(path, audioData))
		{
			// Contains video stream.
			if (VideoPlayer::SetupVideoDecoder(path, frameDecodingData, videoPlayerData))
			{
				return VideoPlayer::Create(frameDecodingData, videoPlayerData, audioData);

			}

			return AudioPlayer::Create(audioData);
		}

		// Does not contain any audio.
		return nullptr;
	}

	MediaPlayer::MediaPlayer()
		// Assign the unique media player id.
		: m_UniquePlayerID(s_NextMediaPlayerID++)
	{

	}


	const bool MediaPlayer::paused()
	{
		return m_Paused;
	}

	const bool MediaPlayer::muted()
	{
		return m_Muted;
	}

	const float32 MediaPlayer::GetVolume()
	{
		return m_Volume;
	}


	const MediaMetaData MediaPlayer::GetMetaData()
	{
		return m_MetaData;
	}

	const uint32 MediaPlayer::GetID()
	{
		return m_UniquePlayerID;
	}


	void MediaPlayer::SetPlaybackOffset(uint64 offset)
	{
		m_MetaData.playbackOffset = offset;
	}

}; // End of namespace app.