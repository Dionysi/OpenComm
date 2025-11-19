#include "Config.h"
#include "app/utilities/FileDialogUtils.h"
#include "core/debug/Log.h"
#include "version.h"

#include <fstream>
#include <filesystem>
#include <sys/stat.h>
#include <ctime>
	
using json = nlohmann::json;

#define FILE_NAME "config_" OCM_VERSION_STR_NSTOP ".json"

namespace app
{
	Config::Config()
	{
		// Set current version.
		version = OCM_VERSION_STR;

		// Default style values.
		guiStyle = ImGuiEx::GuiStyleValues();

		// Resize python home string to a capacity of 512 characters.
		pythonHome.resize(512, '\0');
	}

	string FileName()
	{
		return string("config_" OCM_VERSION_STR_NSTOP ".json");
	}


	string Config::GetCurrentDateTime()
	{
		time_t now = time(0);
		struct tm datetime;
		localtime_s(&datetime, &now);

		char buffer[128];
		uint64 nbc = strftime(buffer, sizeof(buffer), "%d-%b-%Y_%H-%M-%S", &datetime);

		return string(buffer, nbc);
	}

	string Config::GetDefaultSavePath()
	{
		// Retrieve path to the directory.
		string dir = FileDialogUtils::GetAppDataDir();
		dir += dir.empty() ? string("\\" APP_NAME) : string("\\" APP_NAME);
		// Check if the path exists, otherwise we create the folder.
		if (!std::filesystem::exists(dir))
		{
			std::filesystem::create_directories(dir);
		}

		return dir;
	}

	void Config::CreateDefault()
	{
		string dir = GetDefaultSavePath();

		// Check if config file exists. 
		string path = dir + string("\\" FILE_NAME);

		// Open config file for reading.
		std::ifstream f(path, std::ios::in);

		// File does not exist. Create empty config file and return.
		if (!f)
		{
			Config cnfg{};

			f.close();

			// Create empty file and write config to disk.
			std::ofstream o(path, std::ios::out | std::ios::trunc);
			o << json(cnfg).dump(4);
			o.close();
		}
	}

	Config Config::LoadFromDisk()
	{
		// Retrieve path to the directory.
		string dir = FileDialogUtils::GetAppDataDir();
		dir += dir.empty() ? string("\\" APP_NAME) : string("\\" APP_NAME);
		// Check if the path exists, otherwise we create the folder.
		if (!std::filesystem::exists(dir))
		{
			std::filesystem::create_directories(dir);
		}

		// Check if config file exists. 
		string path = dir + string("\\" FILE_NAME);

		// Open config file for reading.
		std::ifstream f(path, std::ios::in);

		// File does not exist. Create empty config file and return.
		if (!f)
		{
			Config cnfg{};

			f.close();

			// Create empty file and write config to disk.
			std::ofstream o(path, std::ios::out | std::ios::trunc);
			o << json(cnfg).dump(4);
			o.close();

			// Return default config.
			return cnfg;
		}

		// Parse data from file.
		json j = json::parse(f);

		// Convert to config and return.
		Config cnfg = j.template get<Config>();

		// TODO: if there is a version mismatch, handle accordingly.

		// Set version to current project version.
		cnfg.version = OCM_VERSION_STR;

		return cnfg;
	}

	bool Config::SaveToDisk()
	{
		// Retrieve path to the directory.
		string path = FileDialogUtils::GetAppDataDir() + string("\\" APP_NAME "\\" FILE_NAME);

		// Open config file for reading.
		std::ofstream f(path, std::ios::trunc);


		if (!f) return false;

		f << json(*this).dump(4);
		f.close();
		return true;
	}


}; // End of namespace app.		
