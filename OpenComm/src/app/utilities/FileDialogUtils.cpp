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

// Delimiters. 
constexpr const char* replace = "\\", * delimiter = "/";

namespace app
{

	namespace FileDialogUtils
	{


		std::vector<string> GetSupportedMediaExtensions()
		{
			std::set<string> exts; // use set to deduplicate

			// Iterate over input (demuxers)
			void* i = nullptr;
			const AVInputFormat* ifmt = nullptr;
			while ((ifmt = av_demuxer_iterate(&i))) 
			{
				if (ifmt->extensions) 
				{

					string all = ifmt->extensions; // comma separated
					uint64 pos = 0;

					while (pos < all.size()) 
					{
						uint64 comma = all.find(',', pos);

						if (comma == string::npos) comma = all.size();

						string ext = all.substr(pos, comma - pos);

						if (!ext.empty()) 
						{
							if (ext[0] != '.') ext = string("*.") + ext;
							else ext = string("*") + ext;
							exts.insert(ext);
						}
						pos = comma + 1;
					}
				}
			}

			return std::vector<string>(exts.begin(), exts.end());
		}

		bool SelectSingleFileDialog(string& path, string label, std::vector<string> extensionFilters)
		{
			// Initialize COM library for apartment-threaded operation.
			HRESULT sysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
			if (FAILED(sysHr)) return false;

			// Create an instance of the File Open Dialog COM object.
			IFileOpenDialog* fileDialog;
			sysHr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&fileDialog));
			if (FAILED(sysHr)) {
				CoUninitialize();
				return false;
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
			COMDLG_FILTERSPEC fileTypes[] = { { wFileLabel.c_str(), extensionFilter.c_str()}};
			fileDialog->SetFileTypes(1, fileTypes);

			// Show the file open dialog.
			sysHr = fileDialog->Show(NULL);
			if (FAILED(sysHr)) {
				fileDialog->Release();
				CoUninitialize();
				return false;
			}

			// Get the selected file item from the dialog.
			IShellItem* selectedFile;
			sysHr = fileDialog->GetResult(&selectedFile);
			if (FAILED(sysHr)) {
				fileDialog->Release();
				CoUninitialize();
				return false;
			}

			// Get the file path from the selected item.
			PWSTR filePath;
			sysHr = selectedFile->GetDisplayName(SIGDN_FILESYSPATH, &filePath);
			if (FAILED(sysHr)) {
				selectedFile->Release();
				fileDialog->Release();
				CoUninitialize();
				return false;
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

			return true;
		}

		bool SelectDirectoryDialog(string& path)
		{
			//  Create file dialog instance.
			HRESULT f_SysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
			if (FAILED(f_SysHr)) return false;

			// Create FileOpenDialog object
			IFileOpenDialog* f_FileSystem;
			f_SysHr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&f_FileSystem));
			if (FAILED(f_SysHr))
			{
				CoUninitialize();
				return false;
			}

			// Select folders only.
			f_FileSystem->SetOptions(FOS_PICKFOLDERS);

			//  Show open file dialog window. 
			f_SysHr = f_FileSystem->Show(NULL);
			if (FAILED(f_SysHr))
			{
				f_FileSystem->Release();
				CoUninitialize();
				return false;
			}

			// Retrieve file name from the selected item.
			IShellItem* f_Files;
			f_SysHr = f_FileSystem->GetResult(&f_Files);
			if (FAILED(f_SysHr))
			{
				f_FileSystem->Release();
				CoUninitialize();
				return false;
			}

			// Store and convert the file name.
			PWSTR f_Path;
			f_SysHr = f_Files->GetDisplayName(SIGDN_FILESYSPATH, &f_Path);
			if (FAILED(f_SysHr))
			{
				f_Files->Release();
				f_FileSystem->Release();
				CoUninitialize();
				return false;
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
			return true;
		}

		bool SelectSaveFileDialog(string& path, string placeholder, string label, std::vector<string> extensionFilters)
		{
			// Initialize COM library for apartment-threaded operation.
			HRESULT sysHr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
			if (FAILED(sysHr)) return false;

			// Create an instance of the File Save Dialog COM object.
			IFileSaveDialog* fileDialog;
			sysHr = CoCreateInstance(CLSID_FileSaveDialog, NULL, CLSCTX_ALL, IID_IFileSaveDialog, reinterpret_cast<void**>(&fileDialog));
			if (FAILED(sysHr)) {
				CoUninitialize();
				return false;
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
				return false;
			}

			// Get the selected file item from the dialog.
			IShellItem* selectedFile;
			sysHr = fileDialog->GetResult(&selectedFile);
			if (FAILED(sysHr)) 
			{
				fileDialog->Release();
				CoUninitialize();
				return false;
			}

			// Get the file path from the selected item.
			PWSTR filePath;
			sysHr = selectedFile->GetDisplayName(SIGDN_FILESYSPATH, &filePath);
			if (FAILED(sysHr)) {
				selectedFile->Release();
				fileDialog->Release();
				CoUninitialize();
				return false;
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

			return true;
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