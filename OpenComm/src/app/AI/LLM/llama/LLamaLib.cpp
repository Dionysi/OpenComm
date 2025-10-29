#include "LLamaLib.h"
#include "core/error/FatalError.h"
#include <core/debug/Log.h>
#include <core/error/Message.h>

namespace app
{
	FARPROC LLamaLib::sym(HMODULE m, const char* s)
	{
		if (FARPROC f = GetProcAddress(m, s))
		{
			return f;
		}

		ERROR("Missing sybol: %s", s);
	}

	void Probe(std::wstring dll)
	{
		HMODULE m = LoadLibraryW(dll.c_str());
		if (!m)
		{
			DWORD error = GetLastError();
			LPWSTR buf = nullptr;
			FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
				FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, (LPWSTR)&buf, 0, nullptr);
			std::wstring s = buf ? buf : L"";
			if (buf) LocalFree(buf);

			core::DisplayMessage("Missing dll", "%ls\n%ls", dll.c_str(), s.c_str());
		}
	}

	LLamaLib::LLamaLib(LLamaBackend backend)
	{

		// Point dll search to backend folder.
		// TODO: select back-end via global project settings.
		TCHAR buffer[MAX_PATH] = { 0 };
		GetModuleFileName(NULL, buffer, MAX_PATH);
		std::wstring::size_type pos = std::wstring(buffer).find_last_of(L"\\/");
		std::wstring workingDir = std::wstring(buffer).substr(0, pos);
		std::wstring fPathToDll = workingDir + LLamaBackendSelecter::GetBackendPath(backend);

		// Handle CUDA differently, by loading dependencies first.
		if (backend == LLamaBackend::CUDA)
		{
			SetupCudaRuntimeResolution(fPathToDll);
		}
		// Simply add the back-end path to the dll search path.
		else
		{
			EnableSafeDllSearchAndAdd(fPathToDll);
		}

		// Convert path to wide string.
		module = LoadLibraryW((fPathToDll + L"\\llama.dll").c_str());

		if (!module)
		{
			DWORD error;
			std::wstring s = GetWindowsErrorMessage(error);
			ERROR("LoadLibrary llama.dll failed with code %llu\n%ls%s", error, s.c_str(), fPathToDll.c_str());
		}

		p_backend_init = reinterpret_cast<decltype(p_backend_init)>(sym(module, "llama_backend_init"));
		p_backend_free = reinterpret_cast<decltype(p_backend_free)>(sym(module, "llama_backend_free"));
		p_model_default_params = reinterpret_cast<decltype(p_model_default_params)>(sym(module, "llama_model_default_params"));
		p_load_model_from_file = reinterpret_cast<decltype(p_load_model_from_file)>(sym(module, "llama_load_model_from_file"));
		p_free_model = reinterpret_cast<decltype(p_free_model)>(sym(module, "llama_free_model"));
		p_context_default_params = reinterpret_cast<decltype(p_context_default_params)>(sym(module, "llama_context_default_params"));
		p_new_context_with_model = reinterpret_cast<decltype(p_new_context_with_model)>(sym(module, "llama_new_context_with_model"));
		p_free = reinterpret_cast<decltype(p_free)>(sym(module, "llama_free"));
		p_tokenize = reinterpret_cast<decltype(p_tokenize)>(sym(module, "llama_tokenize"));
		p_decode = reinterpret_cast<decltype(p_decode)>(sym(module, "llama_decode"));
		p_get_logits = reinterpret_cast<decltype(p_get_logits)>(sym(module, "llama_get_logits"));
		p_model_get_vocab = reinterpret_cast<decltype(p_model_get_vocab)>(sym(module, "llama_model_get_vocab"));
		p_vocab_n_tokens = reinterpret_cast<decltype(p_vocab_n_tokens)> (sym(module, "llama_vocab_n_tokens"));
		p_token_to_piece = reinterpret_cast<decltype(p_token_to_piece)> (sym(module, "llama_token_to_piece"));
		p_token_eos = reinterpret_cast<decltype(p_token_eos)> (sym(module, "llama_token_eos"));
		p_log_set = reinterpret_cast<decltype(p_log_set)> (sym(module, "llama_log_set"));
		p_token_is_eog = reinterpret_cast<decltype(p_token_is_eog)> (sym(module, "llama_token_is_eog"));
		p_token_is_control = reinterpret_cast<decltype(p_token_is_control)> (sym(module, "llama_token_is_control"));
		p_detokenize = reinterpret_cast<decltype(p_detokenize)> (sym(module, "llama_detokenize"));

		p_batch_get_one = reinterpret_cast<decltype(p_batch_get_one)> (sym(module, "llama_batch_get_one"));
		p_sampler_sample = reinterpret_cast<decltype(p_sampler_sample)> (sym(module, "llama_sampler_sample"));
		p_vocab_is_eog = reinterpret_cast<decltype(p_vocab_is_eog)> (sym(module, "llama_vocab_is_eog"));
		p_sampler_init_greedy = reinterpret_cast<decltype(p_sampler_init_greedy)> (sym(module, "llama_sampler_init_greedy"));


		p_n_ctx = reinterpret_cast<decltype(p_n_ctx)> (sym(module, "llama_n_ctx"));
		p_get_memory = reinterpret_cast<decltype(p_get_memory)> (sym(module, "llama_get_memory"));
		p_memory_seq_rm = reinterpret_cast<decltype(p_memory_seq_rm)> (sym(module, "llama_memory_seq_rm"));
		p_set_n_threads = reinterpret_cast<decltype(p_set_n_threads)> (sym(module, "llama_set_n_threads"));

		p_memory_seq_pos_min = reinterpret_cast<decltype(p_memory_seq_pos_min)> (sym(module, "llama_memory_seq_pos_min"));
		p_memory_seq_pos_max = reinterpret_cast<decltype(p_memory_seq_pos_max)> (sym(module, "llama_memory_seq_pos_max"));
	}

	LLamaLib::~LLamaLib()
	{
		if (module)
		{
			p_backend_free();
			FreeLibrary(module);
		}
	}


	std::wstring LLamaLib::GetWindowsErrorMessage(DWORD& error)
	{
		error = GetLastError();
		LPWSTR buf = nullptr;
		FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
			FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, (LPWSTR)&buf, 0, nullptr);
		std::wstring s = buf ? buf : L"";
		if (buf) LocalFree(buf);
		return s;
	}

	std::wstring LLamaLib::Join(const std::wstring& a, const std::wstring& b)
	{
		if (a.empty()) return b;
		if (a.back() == L'\\' || a.back() == L'/') return a + b;
		return a + L'\\' + b;
	}


	std::wstring LLamaLib::GetEnvW(std::wstring name)
	{
		DWORD n = GetEnvironmentVariableW(name.c_str(), nullptr, 0);
		if (!n) return std::wstring();

		std::wstring v(n, L'\0');
		GetEnvironmentVariableW(name.c_str(), v.data(), n);

		if (!v.empty() && v.back() == L'\0') v.pop_back();
		return v;
	}

	std::wstring LLamaLib::QueryCudaDirFromRegistry()
	{
		HKEY hRoot;
		if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
			LR"(SOFTWARE\NVIDIA Corporation\GPU Computing Toolkit\CUDA)", 0, KEY_READ, &hRoot) != ERROR_SUCCESS)
		{
			return std::wstring();
		}
		// Enumerate versions and pick the highest
		wchar_t name[256]; DWORD idx = 0; DWORD len = 256;
		std::wstring bestVer, bestPath;

		while (RegEnumKeyExW(hRoot, idx++, name, &(len = 256), nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS)
		{
			HKEY hVer;
			if (RegOpenKeyExW(hRoot, name, 0, KEY_READ, &hVer) == ERROR_SUCCESS)
			{
				wchar_t buf[MAX_PATH]; DWORD sz = sizeof(buf);
				if (RegQueryValueExW(hVer, L"InstallDir", nullptr, nullptr, (LPBYTE)buf, &sz) == ERROR_SUCCESS)
				{
					std::wstring ver(name);
					if (ver > bestVer)
					{
						bestVer = ver;
						bestPath = buf;
					}
				}
				RegCloseKey(hVer);
			}
		}
		RegCloseKey(hRoot);
		return bestPath;
	}

	std::wstring LLamaLib::QueryCudaDirFromPath()
	{
		std::wstring p = GetEnvW(L"CUDA_PATH");
		if (!p.empty())
		{
			return Join(p, L"bin");
		}
		return std::wstring();
	}

	std::wstring LLamaLib::QueryCudaDir()
	{
		// Search in registry first.
		std::wstring dir = QueryCudaDirFromRegistry();
		if (!dir.empty())
		{
			return Join(dir, std::wstring(L"bin"));
		}

		// Search in path second.
		dir = QueryCudaDirFromPath();
		if (!dir.empty())
		{
			return dir;
		}

		return std::wstring();
	}

	void LLamaLib::MustLoad(std::wstring lib)
	{
		HMODULE h = LoadLibraryW(lib.c_str());
		if (!h)
		{
			DWORD error;
			std::wstring msg = GetWindowsErrorMessage(error);
			ERROR("Failed to load library with code [%llu]: %ls\n%ls", error, lib.c_str(), msg.c_str());
		}
	}

	void LLamaLib::SetupCudaRuntimeResolution(const std::wstring& cudaBackendDir)
	{
		// Ensure System32 is searched (for nvcuda.dll)
		EnableSafeDllSearchAndAdd(cudaBackendDir);
		MustLoad(L"nvcuda.dll");

		// Add CUDA bin to the search path.
		std::wstring bin = QueryCudaDir();
		if (!bin.empty())
		{
			EnableSafeDllSearchAndAdd(bin);
		}

		// Preload CUDA runtime DLLs (resolved via added path)

		MustLoad(L"cudart64_12.dll");
		MustLoad(L"cublas64_12.dll");
		MustLoad(L"cublasLt64_12.dll");
	}

	void LLamaLib::EnableSafeDllSearchAndAdd(const std::wstring& dir)
	{
		auto k = GetModuleHandleW(L"KERNEL32.DLL");
		auto SetDef = (decltype(&SetDefaultDllDirectories))GetProcAddress(k, "SetDefaultDllDirectories");
		auto AddDir = (decltype(&AddDllDirectory))GetProcAddress(k, "AddDllDirectory");
		if (SetDef) 
		{
			SetDef(LOAD_LIBRARY_SEARCH_SYSTEM32 |
				LOAD_LIBRARY_SEARCH_APPLICATION_DIR |
				LOAD_LIBRARY_SEARCH_USER_DIRS |
				LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
		}
		if (AddDir && !dir.empty())
		{
			AddDir(dir.c_str());
		}
	}

}; // End of namespace app.