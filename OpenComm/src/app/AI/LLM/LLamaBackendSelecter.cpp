#include "LLamaBackendSelecter.h"

#ifdef _WIN32
#include <Windows.h>
#endif

namespace app
{
	std::wstring LLamaBackendSelecter::GetBackendPath(LLamaBackend backend)
	{
		switch (backend)
		{

		case LLamaBackend::CUDA:
			return std::wstring(L"\\llama-cuda\\");

		case LLamaBackend::VULKAN:
			return std::wstring(L"\\llama-vulkan\\");

		case LLamaBackend::CPU:	// CPU is default backend.
		default:
			return std::wstring(L"\\llama-cpu\\");
		}
	}

	std::vector<LLamaBackend> LLamaBackendSelecter::AvailableBackends()
	{
		std::vector<LLamaBackend> backends{};

		// Check for CUDA backend first.
		if (ProbeCuda()) backends.push_back(LLamaBackend::CUDA);
		// Check for Vulkan backend second.
		if (ProbeVulkan()) backends.push_back(LLamaBackend::VULKAN);

		// Always add CPU backend last.
		backends.push_back(LLamaBackend::CPU);

		return backends;
	}

	bool LLamaBackendSelecter::ProbeCuda()
	{
#ifdef _WIN32
		// Try to load the cuda library.
		HMODULE h = LoadLibraryA("nvcuda.dll");
		if (!h)
		{
			return false;
		}

		using cuInit_t = int32(__stdcall*)(unsigned);
		using cuDeviceGetCount_t = int32(__stdcall*)(int32*);
		auto cuInit = reinterpret_cast<cuInit_t>(GetProcAddress(h, "cuInit"));
		auto cuDeviceGetCount = reinterpret_cast<cuDeviceGetCount_t>(GetProcAddress(h, "cuDeviceGetCount"));
		bool ok = cuInit && cuDeviceGetCount && (cuInit(0) == 0);
		if (ok)
		{
			int32 n = 0;
			ok = (cuDeviceGetCount(&n) == 0) && (n > 0);
		}
		FreeLibrary(h);
		return ok;
#else
		return false;
#endif
	}

	bool LLamaBackendSelecter::ProbeVulkan()
	{
#ifdef _WIN32
		HMODULE h = LoadLibraryA("vulkan-1.dll");
		if (!h)
		{
			return false;
		}
		using PFN_vkEnumerateInstanceVersion = uint32(__stdcall*)(uint32*);
		auto p = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(GetProcAddress(h, "vkEnumerateInstanceVersion"));
		uint32_t ver = 0;
		bool ok = p && (p(&ver) == 0);
		FreeLibrary(h);
		return ok;
#else
		return false;
#endif
	}

}; // End of namespace app.
