#pragma once
#include "core/window/Window.h"
#include <ImGui/imgui.h>
#include "app/App.h"
#include "app/config/Config.h"

#include <miniaudio/miniaudio.h>


/*
* Serves as an entry point for the Engine and Editor.
* Initializes all modules and runs the main-loop for both the application and for the Engine.
*/
class OpenComm
{

public:

	/*
	* Initializes the application and all its modules accordingly.
	*/
	OpenComm();
	/*
	* Properly releases any resources that were allocated by the application
	* and optionally stores any unsaed resources to disk.
	*/
	~OpenComm();

	/*
	* Starts the application's main loop.
	*/
	void Run();

	/*
	* Retrieve the application window.
	*/
	static core::Window& Window();
	/*
	* Retrieve the audio engine. 
	*/
	static ma_engine& AudioEngine();

	/*
	* Enumerate the available audio playback devices.
	*/
	static std::vector<string> EnumerateAudioDevices();
	/*
	* Set global audio playback device.
	*/
	static void SetAudioPlaybackDevice(string deviceName);

	/*
	* Retrieve the currently active state machine.
	*/
	static app::AppStateMachine& StateMachine();
	/*
	* Retrieve the global configuration properties.
	*/
	static app::Config& Config();

private:

	/*
	* Application window. Single window only.
	*/
	static std::unique_ptr<core::Window> s_Window;
	/*
	* Stores the context for the ImGUI gui graphics library.
	*/
	static ImGuiContext* s_ImGuiContext;
	/*
	* Application.
	*/
	static std::unique_ptr<app::App> s_App;
	/*
	* Global app configuration settings.
	*/
	static app::Config s_Config;

	/*
	* Miniaudio engine.
	*/
	static ma_engine s_AudioEngine;
	/*
	* Audio context used to create the audio engine.
	*/
	static ma_context s_AudioContext;

	/*
	* Target frame time in seconds, initially set at 60 fps.
	*/
	float64 m_TargetFrameTime = 1.0 / 60.0; 

	static bool s_RecreateAudioOutputFlag;

	/*
	* Initialize the glfw with glew for OpenGL.
	*/
	void InitGL();
	/*
	* Initializes the ImGui context.
	*/
	void InitImGui();
	
	/*
	* Initialize the audio playback engine.
	*/
	void InitAudio();

	/*
	* Set the audio playback device for the audio engine.
	* Recreates the ma_engine and signals all objects to
	* recreate any items depending on the ma_engine.
	*/
	static void SetAudioPlaybackDevice(ma_device_id* id);

	/*
	* Enable OpenGL's debug information and output it to the debug log.
	*/
	void EnableGlDebugInfo();
	/*
	* Disable the OpenGL debug information callbacks.
	*/
	void DisablelGLDebugInfo();


}; // End of class Nucleus.