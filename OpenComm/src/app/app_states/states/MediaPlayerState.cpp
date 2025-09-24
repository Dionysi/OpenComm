#include "MediaPlayerState.h"
#include "app/gui/media/VideoPlayerGui.h"
#include "app/utilities/PTSFormatUtils.h"
#include "app/utilities/IteratorUtils.h"
#include "core/threading/JobManager.h"

#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "core/debug/Log.h"
#include "OpenComm.h"
#include <algorithm>

#include <fmod/fmod.h>

namespace app
{
#ifdef VIDEO_PLAYER_MULTI_THREADED
	class VideoPlayerDecodeJob : public core::Job
	{

	public:

		uint64 pts = 0;
		VideoPlayer* player;

		VideoPlayerDecodeJob(VideoPlayer* player, uint64 pts)
			: player(player), pts(pts)
		{

		}

		void Execute() override
		{
			player->UpdateMultiThreaded(pts);
		}
	};
#endif


	MediaPlayerState::MediaPlayerState()
	{

		AddMenuItem
		(
			m_ViewGroupLabel,
			{
				"\xef\x80\x91 Toggle Video",
				&s_MenuItemEnabled,
				nullptr,
				[&]()
				{
					m_DisplayVideoPlayer = !m_DisplayVideoPlayer;
				},
				core::KeyCombo
				{
					{
						core::Key::LeftControl,
						core::KeyState::Down
					},
					{
						core::Key::LeftShift,
						core::KeyState::Down
					},
					{
						core::Key::V,
						core::KeyState::Pressed
					}
				}
			}
		);

		// Setup the media controls state.
		m_MediaControlsParams.paused = m_Paused;
		m_MediaControlsParams.pts = (int64)m_fPresentationTime;
		m_MediaControlsParams.minPts = 0;
		m_MediaControlsParams.maxPts = 0;
		m_MediaControlsParams.controlsDisabled = true;
		m_MediaControlsParams.OnPlayPause = [&]() { m_Paused ? Play() : Pause(); };
		m_MediaControlsParams.OnPreviousFrame = [&]() { SeekPreviousFrame(); };
		m_MediaControlsParams.OnNextFrame = [&]() { SeekNextFrame(); };
		m_MediaControlsParams.OnScrubberDrag = [&](int64 pts) { m_fPresentationTime = (float64)pts; };
		m_MediaControlsParams.OnScrubbingEnd = [&](int64 pts) { Seek(pts); };
	}


	void MediaPlayerState::OnEnable(void* usrPtr)
	{
		AppState::OnEnable(nullptr);
		Pause();
	}

	void MediaPlayerState::OnDisable(void* usrPtr)
	{

	}


	bool MediaPlayerState::HandleInput(float64 dt)
	{
		// Call base input for handling menu item shortcuts.
		AppState::HandleInput(dt);

		if (m_MediaPlayers.size() == 0) return false;

		core::InputHandler& input = OpenComm::GetWindow().GetInputHandler();

		// Play/Pause
		if (input.KeyPressed(core::Key::Space))
		{
			m_Paused ? Play() : Pause();
		}

		return false;
	}

	void MediaPlayerState::Tick(float64 dt)
	{
		if (!m_Paused)
		{
			// Increment the presentation time (convert to ms).
			m_fPresentationTime += dt * 1000.0;

			for (MediaPlayer& player : MapUniquePtrRange<uint32, MediaPlayer>{ &m_MediaPlayers })
			{
				player.Update((int64)m_fPresentationTime);
			}
		}
	}

	void MediaPlayerState::Draw(float64 dt)
	{
		if (m_Paused) return;

		// Perform multi-threaded video update.
#ifdef VIDEO_PLAYER_MULTI_THREADED

		// Multi-threaded update of video players.
		std::vector<VideoPlayerDecodeJob> jobs;

		uint64 pts = (uint64)m_fPresentationTime;
		for (auto& kv : m_MediaPlayers)
		{

			VideoPlayer* player = dynamic_cast<VideoPlayer*>(kv.second.get());

			if (player)
			{
				jobs.push_back(VideoPlayerDecodeJob(player, pts));
			}
			else
			{
				kv.second->Update(pts);
			}
		}

		// Execute update jobs.
		if (jobs.size() > 0)
		{

			for (uint64 i = 0; i < jobs.size(); i++)
			{
				core::JobManager::QueueJob(&jobs[i]);
			}

			core::JobManager::ExecuteJobs();
		}
#endif

	}

	void MediaPlayerState::Gui(float64 dt)
	{
		AppState::Gui(dt);

		if (m_MediaPlayers.size() == 0) return;

		m_MediaControlsParams.pts = (int64)m_fPresentationTime;

		// Display the video players.
		VideoPlayerGui();

		// Render the media controls.
		ImGuiEx::MediaControlsGui(OpenComm::GetWindow().GetInputHandler(),
			OpenComm::GetWindow().m_ContentScaleY, m_MediaControlsParams);
	}


	void MediaPlayerState::AddMediaPlayer(std::unique_ptr<MediaPlayer> mediaPlayer)
	{

		// Retrieve the ID from the media player.
		uint32 id = mediaPlayer->id();

		// Setup display data.
		m_MediaPlayerDisplayData[id] = { true };
		m_RecreateVideoGuiLayout = true;

		// Add to media players.
		m_MediaPlayers[id] = std::move(mediaPlayer);

		// Seek to current PTS.
		m_Paused ? m_MediaPlayers[id]->Pause() : m_MediaPlayers[id]->Play();
		m_MediaPlayers[id]->Seek((int64)m_fPresentationTime);

		// Rebuild the video player layout.
		m_RecreateVideoGuiLayout = true;

		ResetMediaPlayerGuiParams();
	}

	std::unique_ptr<MediaPlayer> MediaPlayerState::RemoveMediaPlayer(uint32 playerID)
	{
		// Check if media player exists.
		if (m_MediaPlayers.find(playerID) == m_MediaPlayers.end())
		{
			return nullptr;
		}

		// Fetch and remove MediaPlayer from map.
		std::unique_ptr<MediaPlayer> player = std::move(m_MediaPlayers[playerID]);
		m_MediaPlayers.erase(playerID);

		// Call callback functions.
		for (auto& keyval : m_OnMediaPlayerRemovedCallbacks)
		{
			keyval.second(playerID);
		}


		// Rebuild the video player layout.
		m_RecreateVideoGuiLayout = true;

		ResetMediaPlayerGuiParams();

		// Return the removed player.
		return std::move(player);
	}

	bool MediaPlayerState::MediaPlayerExists(uint32 playerID)
	{
		return m_MediaPlayers.find(playerID) != m_MediaPlayers.end();
	}


	void MediaPlayerState::EnableVideoPlayerGui(uint32 playerID)
	{
		m_MediaPlayerDisplayData[playerID].displayVideo = true;
		m_RecreateVideoGuiLayout = true;
	}

	void MediaPlayerState::DisableVideoPlayerGui(uint32 playerID)
	{
		m_MediaPlayerDisplayData[playerID].displayVideo = false;
		m_RecreateVideoGuiLayout = true;
	}


	int64 MediaPlayerState::pts()
	{
		return (int64)m_fPresentationTime;
	}

	void MediaPlayerState::SetPtsNoSeek(int64 pts)
	{
		Pause();
		m_fPresentationTime = (float64)pts;
	}


	void MediaPlayerState::MuteAll()
	{
		for (MediaPlayer& player : MediaPlayers())
		{
			player.Mute();
		}
	}

	void MediaPlayerState::UnMuteAll()
	{
		for (MediaPlayer& player : MediaPlayers())
		{
			player.UnMute();
		}
	}


	void MediaPlayerState::MutePlayer(uint32 playerID)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return;

		player->Mute();
	}

	void MediaPlayerState::UnMutePlayer(uint32 playerID)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return;

		player->UnMute();
	}


	bool MediaPlayerState::muted(uint32 playerID, bool& muted)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		muted = player->muted();
		return true;
	}

	bool MediaPlayerState::allMuted()
	{
		for (const MediaPlayer& player : MediaPlayers())
		{
			if (!player.muted())
			{
				return false;
			}
		}

		return true;
	}


	void MediaPlayerState::Pause()
	{

		for (MediaPlayer& player : MediaPlayers())
		{
			player.Pause();
		}

		m_Paused =
			m_MediaControlsParams.paused = true;
	}

	void MediaPlayerState::Play()
	{
		for (MediaPlayer& player : MediaPlayers())
		{
			player.Play();
		}

		m_Paused =
			m_MediaControlsParams.paused = false;
	}

	bool MediaPlayerState::paused()
	{
		return m_Paused;
	}

	void MediaPlayerState::SetPlaybackOffset(uint32 playerID, int64 offset)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return;

		// Pause playback for all media players.
		Pause();

		// Set the playback offset.
		player->SetPlaybackOffset(offset);
		ResetMediaPlayerGuiParams();

		// Adjust the presentation time accordingly.
		float64 pts = std::clamp(m_fPresentationTime, (float64)m_MediaControlsParams.minPts, (float64)m_MediaControlsParams.maxPts);

		// Global pts changed, we may need to seek for all media players?
		if ((int64)m_fPresentationTime != pts)
		{
			m_fPresentationTime = (float64)pts;
		}

		player->Seek((int64)m_fPresentationTime);

	}


	bool MediaPlayerState::playbackOffset(uint32 playerID, int64& offset)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		offset = player->playbackOffset();

		return true;
	}

	bool MediaPlayerState::duration(uint32 playerID, int64& duration)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		duration = player->duration();

		return true;
	}


	void MediaPlayerState::SetPlayerVolume(uint32 playerID, float32 volume)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return;

		player->SetVolume(volume, m_MasterVolume);
	}

	bool MediaPlayerState::volume(uint32 playerID, float32& volume)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		volume = player->volume();

		return true;
	}


	void MediaPlayerState::SetMasterVolume(float32 volume)
	{
		m_MasterVolume = volume;

		// Adjust the volume for each of the media players.
		for (auto& player : MediaPlayers())
		{
			player.SetVolume(player.volume(), m_MasterVolume);
		}
	}

	float32 MediaPlayerState::masterVolume()
	{
		return m_MasterVolume;
	}


	void MediaPlayerState::Seek(int64 pts)
	{
		bool paused = m_Paused;
		if (!paused)
		{
			Pause();
		}

		for (MediaPlayer& player : MediaPlayers())
		{
			player.Seek(pts);
		}

		if (!paused)
		{
			Play();
		}

		m_fPresentationTime = (float64)pts;
	}

	void MediaPlayerState::SeekNextFrame()
	{
		Pause();

		int64 frameSkip = LowestFrameOffset();

		if (frameSkip == 0) return;

		Seek((int64)m_fPresentationTime + frameSkip);
	}

	void MediaPlayerState::SeekPreviousFrame()
	{
		Pause();

		int64 frameSkip = glm::min(LowestFrameOffset(), (int64)m_fPresentationTime);

		if (frameSkip == 0) return;

		Seek((int64)m_fPresentationTime - frameSkip);
	}


	void MediaPlayerState::AddOnMediaPlayerRemovedCallback(void* ptr, std::function<void(uint32)> callback)
	{
		m_OnMediaPlayerRemovedCallbacks[ptr] = callback;
	}

	void MediaPlayerState::RemoveOnMediaPlayerRemovedCallback(void* ptr)
	{
		m_OnMediaPlayerRemovedCallbacks.erase(ptr);
	}


	bool MediaPlayerState::IsVideoPlayer(uint32 playerID)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(player);

		return videoPlayer != nullptr;
	}

	bool MediaPlayerState::IsAudioPlayer(uint32 playerID)
	{
		MediaPlayer* player = GetMediaPlayer(playerID);

		if (!player) return false;

		AudioPlayer* audioPlayer = dynamic_cast<AudioPlayer*>(player);

		return audioPlayer != nullptr;
	}


	bool MediaPlayerState::GetAudioData(uint32 playerID, AudioData& audioData)
	{
		if (!IsAudioPlayer(playerID)) return false;

		AudioPlayer* player = dynamic_cast<AudioPlayer*>(GetMediaPlayer(playerID));

		audioData = player->GetAudioData();

		return true;
	}

	bool MediaPlayerState::GetVideoPlayerData(uint32 playerID, VideoPlayerData& videoData)
	{
		if (!IsVideoPlayer(playerID)) return false;

		VideoPlayer* player = dynamic_cast<VideoPlayer*>(GetMediaPlayer(playerID));

		videoData = player->videoPlayerData();

		return true;
	}


	std::vector<Thumbnail> MediaPlayerState::ExtractThumbnails(uint32 playerID, uint32 width, uint32 height, uint64 interval)
	{
		if (!IsVideoPlayer(playerID)) return {};

		VideoPlayer* player = dynamic_cast<VideoPlayer*>(GetMediaPlayer(playerID));


		return player->ExtractThumbnails(width, height, interval);
	}

	ConstMapKeyRange<uint32, std::unique_ptr<MediaPlayer>> MediaPlayerState::MediaPlayerIDs() const
	{
		return ConstMapKeyRange<uint32, std::unique_ptr<MediaPlayer>>{ &m_MediaPlayers };
	}

	MapUniquePtrRange<uint32, MediaPlayer> MediaPlayerState::MediaPlayers()
	{
		return MapUniquePtrRange<uint32, MediaPlayer>{ &m_MediaPlayers };
	}

	ConstMapUniquePtrRange<uint32, MediaPlayer> MediaPlayerState::MediaPlayers() const
	{
		return ConstMapUniquePtrRange<uint32, MediaPlayer>{ &m_MediaPlayers };
	}


	void MediaPlayerState::VideoPlayerGui()
	{

		if (!m_DisplayVideoPlayer) return;

		// Extract the video players from the media players.
		std::vector<VideoPlayer*> videoPlayers;

		for (auto& keyval : m_MediaPlayers)
		{
			VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(keyval.second.get());

			// MediaPlayer is not video player.
			if (!videoPlayer) continue;

			// Check if the video player should be displayed.
			if (!m_MediaPlayerDisplayData[keyval.second->id()].displayVideo) continue;

			// Add video player for GUI display.
			videoPlayers.push_back(videoPlayer);
		}

		// Display video's in GUI.
		if (ImGuiEx::CreateVideoDockWindow(videoPlayers.size(), m_RecreateVideoGuiLayout))
		{
			for (VideoPlayer*& player : videoPlayers)
			{
				if (ImGuiEx::BeginVideoPlayerFrameGui(player->videoPlayerData()))
				{


					ImGuiEx::EndVideoPlayerFrameGui();
				}
			}

			m_RecreateVideoGuiLayout = false;
		}
	}


	MediaPlayer* MediaPlayerState::GetMediaPlayer(uint32 playerID)
	{
		if (m_MediaPlayers.find(playerID) == m_MediaPlayers.end())
		{
			return nullptr;
		}

		return m_MediaPlayers[playerID].get();
	}


	int64 MediaPlayerState::LowestFrameOffset()
	{
		// Find lowest FPS video. 
		Rational fps{ INT32_MAX,  1 };
		bool videoPlayerFound = false;

		for (auto& keyval : m_MediaPlayers)
		{
			VideoPlayer* videoPlayer = dynamic_cast<VideoPlayer*>(keyval.second.get());

			// MediaPlayer is not video player.
			if (!videoPlayer) continue;

			const VideoPlayerData& playerData = videoPlayer->videoPlayerData();

			if ((float32(fps.num) / float32(fps.den)) >
				float32(playerData.frameRate.num) / float32(playerData.frameRate.den))
			{
				fps = playerData.frameRate;
			}
			videoPlayerFound = true;
		}

		if (!videoPlayerFound) return 0;

		// Convert fps to pts.
		return (float64)fps.num / (float64)fps.den + (float64)fps.num;
	}

	void MediaPlayerState::ResetMediaPlayerGuiParams()
	{
		// Reset to default state when we do not have any media players.
		if (m_MediaPlayers.size() == 0)
		{
			m_MediaControlsParams.minPts =
				m_MediaControlsParams.maxPts =
				m_MediaControlsParams.pts = 0;

			m_MediaControlsParams.controlsDisabled = true;

			return;
		}

		// Reset min and max.
		m_MediaControlsParams.minPts = INT64_MAX;
		m_MediaControlsParams.maxPts = INT64_MIN;

		// Find min, max pts.
		for (const MediaPlayer& player : MediaPlayers())
		{
			m_MediaControlsParams.minPts = std::min(m_MediaControlsParams.minPts, -player.playbackOffset());
			m_MediaControlsParams.maxPts = std::max(m_MediaControlsParams.maxPts, player.duration() - player.playbackOffset());
		}

		// Clamp pts.
		m_MediaControlsParams.pts = std::max(m_MediaControlsParams.pts, m_MediaControlsParams.minPts);
		m_MediaControlsParams.pts = std::min(m_MediaControlsParams.pts, m_MediaControlsParams.maxPts);


		// Enable controls.
		m_MediaControlsParams.controlsDisabled = false;
	}

}; // End of namespace app.