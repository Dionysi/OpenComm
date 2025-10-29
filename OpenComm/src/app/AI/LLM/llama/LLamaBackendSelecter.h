#pragma once
#include "types.h"
#include <vector>
#include <nlohmann/json.hpp>

using nlohmann::json;


namespace app
{

	enum LLamaBackend
	{
		CPU,
		CUDA,
		VULKAN
	};

	NLOHMANN_JSON_SERIALIZE_ENUM(LLamaBackend,
		{
			{LLamaBackend::CPU, "CPU"},
			{LLamaBackend::CUDA,  "CUDA"},
			{LLamaBackend::VULKAN,  "Vulkan"},
		});

	inline string LLamaBackendToString(LLamaBackend backend)
	{
		return json(backend).get<string>();
	};

	inline LLamaBackend StringToLLamaBackend(const string& s)
	{
		return json(s).get<LLamaBackend>();
	}


	class LLamaBackendSelecter
	{

	public:

		/*
		* Retrieve the path to the backend dynamic libraries.
		*/
		static std::wstring GetBackendPath(LLamaBackend backend);

		/*
		* Select the optimal backend for the LLaMa LLM.
		*/
		static std::vector<LLamaBackend> AvailableBackends();


	private:

		/*
		* Checks for available cuda backend through nvcuda.dll
		*/
		static bool ProbeCuda();
		/*
		* Checks for available Vulkan backend through vulkan-1.dll
		*/
		static bool ProbeVulkan();



	}; // End of class LLamaBackendSelecter.


}; // End of namespace app.