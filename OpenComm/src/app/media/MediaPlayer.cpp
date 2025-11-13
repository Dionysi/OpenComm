#include "MediaPlayer.h"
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

		// Stores the media player.
		std::unique_ptr<MediaPlayer> mediaPlayer;

		// Contains audio stream.
		if (AudioPlayer::DecodeAudio(path, audioData))
		{
			// Contains video stream.
			if (VideoPlayer::SetupVideoDecoder(path, frameDecodingData, videoPlayerData))
			{
				mediaPlayer = VideoPlayer::Create(frameDecodingData, videoPlayerData, audioData);
			}
			else
			{
				mediaPlayer = AudioPlayer::Create(audioData);
			}
		}

		// Media did not contain any audio nor audio + video.
		if (!mediaPlayer) return nullptr;

		// Set the media player path.
		
		mediaPlayer->m_MediaPath = path;

		return std::move(mediaPlayer);
	}

	MediaPlayer::MediaPlayer()
		// Assign the unique media player id.
		: m_UniquePlayerID(s_NextMediaPlayerID++)
	{
	}


	void MediaPlayer::Update(int64 pts)
	{
		m_PrevPresentationTime = pts;
	}

	bool MediaPlayer::Seek(int64 pts)
	{
		m_PrevPresentationTime = pts;
		return true;
	}

	void MediaPlayer::Play()
	{
		m_Paused = false;
	}

	void MediaPlayer::Pause()
	{
		m_Paused = true;
	}


	void MediaPlayer::Mute()
	{
		m_Muted = true;
	}

	void MediaPlayer::UnMute()
	{
		m_Muted = false;
	}

	void MediaPlayer::SetVolume(float32 volume, float32 master)
	{
		m_Volume = volume;
		m_MasterVolume = master;
	}

	bool MediaPlayer::paused() const
	{
		return m_Paused;
	}

	bool MediaPlayer::muted() const
	{
		return m_Muted;
	}

	float32 MediaPlayer::volume() const
	{
		return m_Volume;
	}

	int64 MediaPlayer::duration() const
	{
		return m_Duration;
	}

	int64 MediaPlayer::playbackOffset() const
	{
		return m_PlaybackOffset;
	}

	string MediaPlayer::mediaPath() const
	{
		return m_MediaPath;
	}


	uint32 MediaPlayer::id() const
	{
		return m_UniquePlayerID;
	}


	void MediaPlayer::SetPlaybackOffset(int64 offset, bool seek)
	{
		m_PlaybackOffset = offset;
	}

}; // End of namespace app.