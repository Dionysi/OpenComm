#include "OpenComm.h"

#include "types.h"
#include "core/debug/Log.h"
#include "core/error/FatalError.h"
#include "core/error/Assert.h"
#include "core/profiling/HighResolutionTimer.h"

#ifdef _WIN32
// #define NOMINMAX globally defined as preprocessor.
#include <Windows.h>
#endif

#define IMGUI_USE_WCHAR32
#define IMGUI_ENABLE_FREETYPE
#include <ImGui/imgui_impl_glfw.h>
#include <ImGui/imgui_impl_opengl3.h>
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include "app/gui/GuiStyle.h"

// Compute.
#include "core/threading/JobManager.h"
#include "core/window/InputHandler.h"

#include "app/media/AudioPlayer.h"


// Curl http.
#include <curl/curl.h>


#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

using namespace core;


bool OpenComm::s_RecreateAudioOutputFlag = false;
std::unique_ptr<core::Window> OpenComm::s_Window;
ImGuiContext* OpenComm::s_ImGuiContext = nullptr;
std::unique_ptr<app::App> OpenComm::s_App;
ma_engine OpenComm::s_AudioEngine{};
ma_context OpenComm::s_AudioContext{};

// Initialize the config from disk.
app::Config OpenComm::s_Config = app::Config::LoadFromDisk();

/*
* Callback function called by OpenGL when there is new debug information available.
* Source: https://www.khronos.org/opengl/wiki/OpenGL_Error.
*/
void GLAPIENTRY GLDebugMessageCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
	GLsizei length, const GLchar* message, const void* userParam)
{

	if (type != GL_DEBUG_TYPE_ERROR)
	{
		return;
	}

	// Parse the callback severity. 
	string severityStr;
	switch (severity)
	{
	case GL_DEBUG_SEVERITY_HIGH:
		severityStr = "HIGH";
		break;
	case GL_DEBUG_SEVERITY_MEDIUM:
		severityStr = "MEDIUM";
		break;
	case GL_DEBUG_SEVERITY_LOW:
		severityStr = "LOW";
		break;
	case GL_DEBUG_SEVERITY_NOTIFICATION:
		severityStr = "NOTIFICATION";
		break;
	default:
		severityStr = "UNKNOWN";
		break;
	}

	// Output the message to the logger.
	core::Debug::Log("(OpenGL) [%s] %s ", severityStr.c_str(), message);

}

int32 main(int32 argc, char* argv[])
{
	OpenComm openComm;
	openComm.Run();

	return 0;
}

#ifdef _WIN32
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int32 nCmdShow)
{
	return main(__argc, __argv);
}
#endif

OpenComm::OpenComm()
{
	// Initialize the logger.
	core::Debug::Initialize();

	// Initialize graphics libraries.
	InitGL();
	InitImGui();
	s_Window->InitializeInputHandler();

	// Initialize compute.
	JobManager::StartUp();

	// Initialize libcurl.
	curl_global_init(CURL_GLOBAL_DEFAULT);

	InitAudio();
}

OpenComm::~OpenComm()
{
	// Destroy the ImGui context. 
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext(s_ImGuiContext);

	// Terminate GLFW back-end.
	glfwTerminate();

	// Terminate compute.
	JobManager::ShutDown();

	// Terminate curl.
	curl_global_cleanup();

	// Terminate audio engine.
	ma_engine_uninit(&s_AudioEngine);
	ma_context_uninit(&s_AudioContext);

	// Initialize the logger.
	core::Debug::Shutdown();
}

void OpenComm::Run()
{
	core::HighResolutionTimer timer;

#ifdef _WIN32
	// Sleep before the first frame for 16 ms.
	Sleep(16);
#endif
	s_App = std::make_unique<app::App>();
	s_App->InitializeStateMachine();

	while (!s_Window->ShouldClose())
	{
		// Time since last frame.
		float64 dt = (float)timer.ElapsedSeconds();

		//s_FmodSystem->update();

		// Cap frame time.
		if (dt * 1000.0f < m_TargetFrameTime)
		{
			// Calculate for how long the thread should sleep.
			float deltaMS = std::max(0.0, m_TargetFrameTime - (dt * 1000.0) - 10.0);
			// Put the thread to sleep and continue;
			Sleep((DWORD)deltaMS);
			continue;
		}

		timer.Restart();

		s_Window->Update();


		// Flag audio players when audio outputs need to be recreated.
		if (s_RecreateAudioOutputFlag)
		{
			app::AudioPlayer::s_RecreateOutputAudio = true;
			//s_FmodSystem->setDriver(0);
		}


		// Update app.
		s_App->HandleInput(dt);
		s_App->Tick(dt);
		s_App->Draw(dt);
		s_App->Gui(dt);


		// Clear audio output recreation flags.
		if (s_RecreateAudioOutputFlag && app::AudioPlayer::s_RecreateOutputAudio)
		{
			s_RecreateAudioOutputFlag = false;
			app::AudioPlayer::s_RecreateOutputAudio = false;
		}
	}
}


core::Window& OpenComm::Window()
{
	return *s_Window;
}

ma_engine& OpenComm::AudioEngine()
{
	return s_AudioEngine;
}

std::vector<string> OpenComm::EnumerateAudioDevices()
{
	ma_device_info* playbackInfos = nullptr;
	ma_uint32 playbackCount = 0;
	ma_device_info* captureInfos = nullptr;
	ma_uint32 captureCount = 0;

	ma_result result = ma_context_get_devices(
		&s_AudioContext,
		&playbackInfos, &playbackCount,
		&captureInfos, &captureCount
	);
	ASSERT_RELEASE(result == MA_SUCCESS);

	std::vector<string> devices;
	devices.reserve(playbackCount + 1);
	devices.push_back("Default");

	for (ma_uint32 i = 0; i < playbackCount; ++i)
	{
		devices.push_back(playbackInfos[i].name);
	}

	return devices;
}

void OpenComm::SetAudioPlaybackDevice(string deviceName)
{
	ma_device_info* playbackInfos = nullptr;
	ma_uint32 playbackCount = 0;
	ma_device_info* captureInfos = nullptr;
	ma_uint32 captureCount = 0;

	ma_result result = ma_context_get_devices(
		&s_AudioContext,
		&playbackInfos, &playbackCount,
		&captureInfos, &captureCount
	);
	ASSERT_RELEASE(result == MA_SUCCESS);
	ASSERT_RELEASE(playbackCount > 0);


	std::vector<string> devices;
	devices.reserve(playbackCount + 1);
	devices.push_back("Default");

	for (ma_uint32 i = 0; i < playbackCount; ++i)
	{
		// Check if same device.
		if (string(playbackInfos[i].name) != deviceName) continue;

		// Recreate the engine.
		SetAudioPlaybackDevice(&playbackInfos[i].id);
		return;
	}

	// Set default.
	SetAudioPlaybackDevice(nullptr);
}

void OpenComm::SetAudioPlaybackDevice(ma_device_id* id)
{
	// Terminate audio engine.
	ma_engine_uninit(&s_AudioEngine);

	ma_engine_config engineConfig = ma_engine_config_init();
	engineConfig.pContext = &s_AudioContext;

	// Set explicit playback device if provided.
	engineConfig.pPlaybackDeviceID = id;


	ma_result result = ma_engine_init(&engineConfig, &s_AudioEngine);
	ASSERT_RELEASE(result == MA_SUCCESS);

	s_RecreateAudioOutputFlag = true;
}


app::AppStateMachine& OpenComm::StateMachine()
{
	return s_App->StateMachine();
}

app::Config& OpenComm::Config()
{
	return s_Config;
}


void OpenComm::InitGL()
{
	// Initialize OpenGL.
	glewExperimental = true;
	if (!glfwInit())
	{
		ERROR("Failed call \"glfwInit()\".");
	}

	// Initialize the Window, creating the OpenGL context.
	s_Window = std::make_unique<core::Window>(1024, 1024, "Nucleus");

	// Start maximized.
	s_Window->Maximize();
}

void OpenComm::InitImGui()
{
	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	s_ImGuiContext = ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();

	GLFWwindow* windowHandle = s_Window->GetHandle();

	// Setup Platform/Renderer bindings
	ImGui_ImplGlfw_InitForOpenGL(windowHandle, true);
	ImGui_ImplOpenGL3_Init("#version 330");
	// Setup Dear ImGui style
	ImGui::StyleColorsDark();
	
	io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
	io.ConfigDebugHighlightIdConflicts = false;

	// Enable the docking space for the tool.
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	// Set the global font-scale based on GLFW's dpi.
	float xscale, yscale;
	glfwGetWindowContentScale(windowHandle, &xscale, &yscale);
	
	
	// Should not be required anymore as of version 1.92 according to the changelog.
	// However, the fonts are not properly scaled without this. As such we keep the
	// line in for now.
	io.FontGlobalScale = std::max(xscale, yscale); 


	// Set the global content scale values.
	s_Window->m_ContentScaleX = xscale, s_Window->m_ContentScaleY = yscale;
	// Update the imgui rounding values.
	ImGui::GetStyle().WindowRounding = 9.0f * std::max(xscale, yscale);
	ImGui::GetStyle().FrameRounding = 3.0f * std::max(xscale, yscale);

	// 13.0f is the size of the default font. Change to the font size you use.
	float baseFontSize = 13.0f;
	// FontAwesome fonts need to have their sizes reduced by 2.0f/3.0f in order to align correctly
	float iconFontSize = baseFontSize * 2.0f / 3.0f;

	ImFontConfig fontConfig;
	io.Fonts->AddFontDefault(&fontConfig);

	// merge in icons from Font Awesome and Emojis.
	static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
	fontConfig.MergeMode = true;
	fontConfig.PixelSnapH = true;
	fontConfig.GlyphMinAdvanceX = iconFontSize;
	io.Fonts->AddFontFromFileTTF(FONT_ICON_FILE_NAME_FAS, iconFontSize, &fontConfig, icons_ranges);

	fontConfig.MergeMode = true;

	app::ImGuiEx::SetStyleColors(s_Config.guiStyle);
}

void OpenComm::InitAudio()
{
	// Initialize audio engine config (backends, etc.).
	ma_context_config config = ma_context_config_init();
	ma_result result = ma_context_init(0, 0, &config, &s_AudioContext);

	// Success required.
	ASSERT_RELEASE(result == MA_SUCCESS);

	// Initialize audio from config device name.
	SetAudioPlaybackDevice(s_Config.audioDeviceName);
	
	//// Initialize the audio engine with the configuration.
	//ma_engine_config engineConfig = ma_engine_config_init();
	//engineConfig.pContext = &s_AudioContext;	
	//result = ma_engine_init(&engineConfig, &s_AudioEngine);

	//ASSERT_RELEASE(result == MA_SUCCESS);
}


void OpenComm::EnableGlDebugInfo()
{
	glEnable(GL_DEBUG_OUTPUT);
	glDebugMessageCallback(GLDebugMessageCallback, NULL);
}

void OpenComm::DisablelGLDebugInfo()
{
	glDisable(GL_DEBUG_OUTPUT);
	glDebugMessageCallback(nullptr, NULL);
}


