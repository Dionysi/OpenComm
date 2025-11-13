#include "FileDialogUtils.h"

#include <fstream>
#include <shobjidl.h> 
#include <filesystem>

#include <locale>
#include <codecvt>

#include <set>
extern "C"
{
#include <libavformat/avformat.h>
}

#include <optional>
#include <unordered_map>
#include <thread>

// Delimiters. 
constexpr const char* replace = "\\", * delimiter = "/";

namespace app
{

	namespace FileDialogUtils
	{

		static void AddExt(std::set<string>& out, const string& raw)
		{
			if (raw.empty())
				return;

			string s = raw;
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });

			if (s[0] == '.')
				s = string("*") + s;
			if (s[0] != '.')
				s = string("*.") + s;

			out.insert(s);            // ".wav"
			// Optional Windows-friendly uppercase twin:
			string up = s;
			std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return (char)std::toupper(c); });
			out.insert(up);           // ".WAV"
		}

		static void AddCsvExts(std::set<string>& out, const char* csv)
		{
			if (!csv || !*csv)
				return;

			string all = csv; // comma-separated list without dots
			uint64 pos = 0;
			while (pos < (uint64)all.size())
			{
				uint64 comma = (uint64)all.find(',', (uint64)pos);
				if (comma == (uint64)std::string::npos)
					comma = (uint64)all.size();
				string ext = all.substr((uint64)pos, (uint64)(comma - pos));
				// trim whitespace
				while (!ext.empty() && std::isspace((unsigned char)ext.front())) ext.erase(ext.begin());
				while (!ext.empty() && std::isspace((unsigned char)ext.back()))  ext.pop_back();
				if (!ext.empty())
					AddExt(out, ext);
				pos = comma + 1;
			}
		}

		std::vector<string> GetSupportedMediaExtensions()
		{
			std::set<string> exts;

			// Optional, harmless if not using networked formats
			avformat_network_init();

			// Minimal mime→extension hints for formats that often omit `extensions`
			std::unordered_map<string, std::vector<string>> mimeToExt = {
				{ "audio/wav",        { "wav", "wave" } },
				{ "audio/x-wav",      { "wav", "wave" } },
				{ "audio/aiff",       { "aif", "aiff", "aifc" } },
				{ "audio/mpeg",       { "mp3" } },
				{ "audio/flac",       { "flac" } },
				{ "audio/ogg",        { "ogg", "oga" } },
				{ "video/ogg",        { "ogv" } },
				{ "application/ogg",  { "ogg" } }
			};

			// Demuxer short-name fallback list where short name is a canonical extension
			std::unordered_map<string, std::vector<string>> shortNameFallback = {
				{ "wav",   { "wav", "wave" } },
				{ "aiff",  { "aif", "aiff", "aifc" } },
				{ "flac",  { "flac" } },
				{ "mp3",   { "mp3" } },
				{ "ogg",   { "ogg", "oga", "ogv" } },
				{ "matroska,webm", { "mkv", "webm" } }, // combined short name
				{ "matroska", { "mkv" } },
				{ "webm",    { "webm" } }
			};

			void* it = nullptr;
			const AVInputFormat* ifmt = nullptr;
			while ((ifmt = av_demuxer_iterate(&it)))
			{
				// 1) Preferred: explicit extensions
				if (ifmt->extensions && ifmt->extensions[0] != '\0')
					AddCsvExts(exts, ifmt->extensions);

				// 2) Mime hint → extensions
				if (ifmt->mime_type && ifmt->mime_type[0] != '\0')
				{
					string mime = ifmt->mime_type;
					std::transform(mime.begin(), mime.end(), mime.begin(), [](unsigned char c) { return (char)std::tolower(c); });
					auto itMime = mimeToExt.find(mime);
					if (itMime != mimeToExt.end())
					{
						for (const auto& e : itMime->second)
							AddExt(exts, e);
					}
				}

				// 3) Short-name fallback (covers cases where `extensions` is empty)
				if (ifmt->name && ifmt->name[0] != '\0')
				{
					string shortName = ifmt->name;
					// Some inputs expose comma-joined aliases (e.g., "matroska,webm")
					auto itShort = shortNameFallback.find(shortName);
					if (itShort != shortNameFallback.end())
					{
						for (const auto& e : itShort->second)
							AddExt(exts, e);
					}
					else
					{
						// If short name itself is a plausible extension, use it as last resort
						// Keep this conservative: letters/digits only and length in [2..6]
						bool plausible = true;
						if (shortName.size() < 2 || shortName.size() > 6)
							plausible = false;
						for (char c : shortName)
							if (!std::isalnum((unsigned char)c))
								plausible = false;
						if (plausible)
							AddExt(exts, shortName);
					}
				}
			}

			return std::vector<string>(exts.begin(), exts.end());
		}


		bool SelectSingleFileDialogEx(string& path, string label, std::vector<string> extensionFilters)
		{

			bool result = false;

			std::thread t(
				[&]
				{
					// Initialize COM library for apartment-threaded operation.
					HRESULT sysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
					if (FAILED(sysHr))
						return;

					// Create an instance of the File Open Dialog COM object.
					IFileOpenDialog* fileDialog;
					sysHr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&fileDialog));
					if (FAILED(sysHr)) {
						CoUninitialize();
						return;
					}

					// Convert filename to WString.    
					std::wstring wFileLabel(label.begin(), label.end());

					// Prepare filename extensions.
					std::wstring extensionFilter;

					for (auto& extension : extensionFilters)
					{
						std::wstring targetExtension(extension.begin(), extension.end());
						extensionFilter += targetExtension + L";";
					}

					// Set file extension filter.
					COMDLG_FILTERSPEC fileTypes[] = { { wFileLabel.c_str(), extensionFilter.c_str()} };
					fileDialog->SetFileTypes(1, fileTypes);

					// Show the file open dialog.
					sysHr = fileDialog->Show(NULL);
					if (FAILED(sysHr)) {
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Get the selected file item from the dialog.
					IShellItem* selectedFile;
					sysHr = fileDialog->GetResult(&selectedFile);
					if (FAILED(sysHr)) {
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Get the file path from the selected item.
					PWSTR filePath;
					sysHr = selectedFile->GetDisplayName(SIGDN_FILESYSPATH, &filePath);
					if (FAILED(sysHr)) {
						selectedFile->Release();
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Convert the file path to a C++ string.
					std::wstring wPath(filePath);
					std::string cPath(wPath.begin(), wPath.end());
					path = cPath;

					// Clean up allocated memory and release COM objects.
					CoTaskMemFree(filePath);
					selectedFile->Release();
					fileDialog->Release();
					CoUninitialize();

					result = true;

				});
			t.join();

			return result;
		}

		bool SelectSingleFileDialog(string& path, string label, std::vector<string> extensionFilters)
		{
			return SelectSingleFileDialogEx(path, label, extensionFilters);
		}


		bool SelectDirectoryDialogEx(string& path)
		{
			bool result = false;

			std::thread t([&]
				{
					//  Create file dialog instance.
					HRESULT f_SysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
					if (FAILED(f_SysHr)) return;

					// Create FileOpenDialog object
					IFileOpenDialog* f_FileSystem;
					f_SysHr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&f_FileSystem));
					if (FAILED(f_SysHr))
					{
						CoUninitialize();
						return;
					}

					// Select folders only.
					f_FileSystem->SetOptions(FOS_PICKFOLDERS);

					//  Show open file dialog window. 
					f_SysHr = f_FileSystem->Show(NULL);
					if (FAILED(f_SysHr))
					{
						f_FileSystem->Release();
						CoUninitialize();
						return;
					}

					// Retrieve file name from the selected item.
					IShellItem* f_Files;
					f_SysHr = f_FileSystem->GetResult(&f_Files);
					if (FAILED(f_SysHr))
					{
						f_FileSystem->Release();
						CoUninitialize();
						return;
					}

					// Store and convert the file name.
					PWSTR f_Path;
					f_SysHr = f_Files->GetDisplayName(SIGDN_FILESYSPATH, &f_Path);
					if (FAILED(f_SysHr))
					{
						f_Files->Release();
						f_FileSystem->Release();
						CoUninitialize();
						return;
					}

					// Format and store the file path.
					std::wstring wpath(f_Path);
					std::string c(wpath.begin(), wpath.end());
					path = c;

					// Success, clean up.
					CoTaskMemFree(f_Path);
					f_Files->Release();
					f_FileSystem->Release();
					CoUninitialize();

					result = true;
				});
			t.join();

			return result;
		}

		bool SelectDirectoryDialog(string& path)
		{
			return SelectDirectoryDialogEx(path);
		}



		bool SelectSaveFileDialogEx(string& path, string placeholder, string label, std::vector<string> extensionFilters)
		{
			bool result = false;

			std::thread t([&]
				{
					// Initialize COM library for apartment-threaded operation.
					HRESULT sysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
					if (FAILED(sysHr)) return;

					// Create an instance of the File Save Dialog COM object.
					IFileSaveDialog* fileDialog;
					sysHr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL, IID_IFileSaveDialog, reinterpret_cast<void**>(&fileDialog));
					if (FAILED(sysHr)) {
						CoUninitialize();
						return;
					}

					// Convert filename to WString.    
					std::wstring wFileLabel(label.begin(), label.end());

					// Prepare filename extensions.
					std::wstring extensionFilter;

					for (auto& extension : extensionFilters)
					{
						std::wstring targetExtension(extension.begin(), extension.end());
						extensionFilter += targetExtension + L";";
					}

					// Set file extension filter.
					COMDLG_FILTERSPEC fileTypes[] = { { wFileLabel.c_str(), extensionFilter.c_str()} };
					fileDialog->SetFileTypes(1, fileTypes);

					// Prompt the user if the file already exists.
					fileDialog->SetOptions(FOS_OVERWRITEPROMPT);

					// Set the default filename for saving.
					std::wstring wDefaultFileName(placeholder.begin(), placeholder.end());
					fileDialog->SetFileName(wDefaultFileName.c_str());

					// Show the file save dialog.
					sysHr = fileDialog->Show(NULL);
					if (FAILED(sysHr)) {
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Get the selected file item from the dialog.
					IShellItem* selectedFile;
					sysHr = fileDialog->GetResult(&selectedFile);
					if (FAILED(sysHr))
					{
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Get the file path from the selected item.
					PWSTR filePath;
					sysHr = selectedFile->GetDisplayName(SIGDN_FILESYSPATH, &filePath);
					if (FAILED(sysHr)) {
						selectedFile->Release();
						fileDialog->Release();
						CoUninitialize();
						return;
					}

					// Convert the file path to a C++ string.
					std::wstring wPath(filePath);
					std::string cPath(wPath.begin(), wPath.end());
					path = cPath;

					// Clean up allocated memory and release COM objects.
					CoTaskMemFree(filePath);
					selectedFile->Release();
					fileDialog->Release();
					CoUninitialize();

					result = true;
				});
			t.join();

			return result;
		}

		bool SelectSaveFileDialog(string& path, string placeholder, string label, std::vector<string> extensionFilters)
		{
			return SelectSaveFileDialogEx(path, placeholder, label, extensionFilters);
		}


		// Helper function for GetAppDirData.
		static std::optional<string> GetEnvSafe(const char* name) {
#ifdef _WIN32
			size_t len = 0;
			if (getenv_s(&len, nullptr, 0, name) != 0 || len == 0) return std::nullopt;
			std::string buf(len, '\0');
			if (getenv_s(&len, buf.data(), len, name) != 0 || len == 0) return std::nullopt;
			if (!buf.empty() && buf.back() == '\0') buf.pop_back();
			return buf;
#else
			if (const char* p = std::getenv(name)) return std::string(p);
			return std::nullopt;
#endif
		}

		string GetAppDataDir()
		{
#ifdef _WIN32
			if (auto p = GetEnvSafe("LOCALAPPDATA")) return std::filesystem::path(*p).string();
			if (auto u = GetEnvSafe("USERPROFILE"))  return (std::filesystem::path(*u) / "AppData" / "Local").string();
			return {};
#else
			if (auto x = GetEnvSafe("XDG_CONFIG_HOME")) return std::filesystem::path(*x).string();
			if (auto h = GetEnvSafe("HOME"))            return (std::filesystem::path(*h) / ".config").string();
			return {};
#endif
		}


	}; // End of namespace FileDialogUtils

}; // End of namespace app.