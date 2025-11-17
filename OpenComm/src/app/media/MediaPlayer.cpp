#include "MediaPlayer.h"
#include "core/debug/Log.h"

namespace app
{
	uint32 MediaPlayer::s_NextMediaPlayerID = 0;


	// Initialization functions.

	std::unique_ptr<MediaPlayer> MediaPlayer::Create(string path)
	{
		// Try to create an audio player. 
		std::unique_ptr<AudioPlayer> audioPlayer = AudioPlayer::Create(path);

		// Try to create a video decoder. 
		std::unique_ptr<VideoDecoder> videoDecoder = VideoDecoder::Create(path);

		// On faillure of both return nullptr.
		if (!audioPlayer && !videoDecoder) return nullptr;

		// Create MediaPlayer.
		return std::unique_ptr<MediaPlayer>(new MediaPlayer(path, std::move(audioPlayer), std::move(videoDecoder)));
	}


	// Media functions.

	void MediaPlayer::Update(int64 pts)
	{
		m_LastUpdatePts = pts;

		int64 presentationTime = pts + m_PlaybackOffset;

		if (HasAudio()) m_AudioPlayer->Update(presentationTime);
		if (HasVideo()) m_VideoDecoder->Update(presentationTime);
	}

	bool MediaPlayer::Seek(int64 pts)
	{
		int64 presentationTime = pts + m_PlaybackOffset;

		bool success = true;

		if (HasAudio()) success = success && m_AudioPlayer->Seek(presentationTime);
		if (HasVideo()) success = success && m_VideoDecoder->Seek(presentationTime);

		return success;
	}


	void MediaPlayer::Play()
	{
		if (!m_Paused) return;

		m_Paused = false;

		if (HasAudio()) m_AudioPlayer->Play();
	}

	void MediaPlayer::Pause()
	{
		if (m_Paused) return;

		m_Paused = true;

		if (HasAudio()) m_AudioPlayer->Pause();
	}


	void MediaPlayer::Mute()
	{
		if (HasAudio())
		{
			m_AudioPlayer->Mute();
		}
	}

	void MediaPlayer::UnMute()
	{
		if (HasAudio())
		{
			m_AudioPlayer->UnMute();
		}
	}

	void MediaPlayer::SetVolume(float32 volume)
	{
		if (HasAudio()) m_AudioPlayer->SetVolume(volume);
	}


	bool MediaPlayer::GetPaused() const
	{
		return m_Paused;
	}

	bool MediaPlayer::GetMuted() const
	{
		if (HasAudio()) return m_AudioPlayer->GetMuted();

		return false;
	}

	float32 MediaPlayer::GetVolume() const
	{
		if (HasAudio()) m_AudioPlayer->GetVolume();

		return 0.0f;
	}


	void MediaPlayer::SetPlaybackOffset(int64 offset, bool seek)
	{
		m_PlaybackOffset = offset;

		if (!seek) return;

		Seek(m_LastUpdatePts);
	}


	// Media player properties.

	int64 MediaPlayer::GetDuration() const
	{
		int64 duration = 0;

		if (HasAudio()) duration = m_AudioPlayer->GetAudioDuration();
		if (HasVideo()) duration = std::max(duration, m_VideoDecoder->GetVideoDuration());

		return duration;
	}

	int64 MediaPlayer::GetPlaybackOffset() const
	{
		return m_PlaybackOffset;
	}

	string MediaPlayer::GetMediaPath() const
	{
		return m_MediaPath;
	}

	bool MediaPlayer::HasAudio() const
	{
		return m_AudioPlayer != nullptr;
	}

	bool MediaPlayer::HasVideo() const
	{
		return m_VideoDecoder != nullptr;
	}

	uint32 MediaPlayer::GetID() const
	{
		return m_UniquePlayerID;
	}


	const AudioData MediaPlayer::GetAudioData() const
	{
		if (HasAudio()) return m_AudioPlayer->GetAudioData();

		return AudioData{};
	}

	const FrameDisplayData MediaPlayer::GetFrameDisplayData() const
	{
		if (HasVideo()) return m_VideoDecoder->GetFrameDisplayData();

		return FrameDisplayData{};
	}


	// Private constructor.

	MediaPlayer::MediaPlayer(string path, std::unique_ptr<AudioPlayer> audioPlayer, std::unique_ptr<VideoDecoder> videoDecoder)
		: m_MediaPath(path), m_AudioPlayer(std::move(audioPlayer)), m_VideoDecoder(std::move(videoDecoder)), m_UniquePlayerID(s_NextMediaPlayerID++)
	{

	}


}; // End of namespace app.