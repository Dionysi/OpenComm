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


	bool MediaPlayer::paused() const
	{
		return m_Paused;
	}

	bool MediaPlayer::muted() const
	{
		return m_Muted;
	}

	float32 MediaPlayer::GetVolume() const
	{
		return m_Volume;
	}


	MediaMetaData MediaPlayer::GetMetaData() const
	{
		return m_MetaData;
	}

	uint32 MediaPlayer::GetID() const
	{
		return m_UniquePlayerID;
	}


	void MediaPlayer::SetPlaybackOffset(uint64 offset)
	{
		m_MetaData.playbackOffset = offset;
	}

}; // End of namespace app.