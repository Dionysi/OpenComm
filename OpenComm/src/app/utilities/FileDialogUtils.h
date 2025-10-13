#pragma once
#include "types.h"
#include <vector>

namespace app
{

	namespace FileDialogUtils
	{

		/*
		* Retrieve a list with supported media file type extensions.
		*/
		std::vector<string> GetSupportedMediaExtensions();

		/*
		* Opens a filedialog for selecting a single file from disk.
		* @param[out] path							Full path to the selected file.
		* @param[in] fileHint						Hint for the type of file to select.
		* @param[in] extensions						List of target file extensions. File name extensions should
		*											be passed in the format of "*.[ext]". For example "*.txt" or 
		*											"*.mp4". 
		* @returns									True if the user successfully selected a file, false otherwise.
		*/
		bool SelectSingleFileDialog(string& path, string fileHint, std::vector<string> fileExtensions);

		/*
		* Opens a file dialog for selecting a directory.
		* @param[out]				Directory path.
		* @returns					True if user selected a directory. False if user closed the file dialog without selecting a file.
		*/
		bool SelectDirectoryDialog(string& path);

		/*
		* Opens a filedialog for selecting a file for saving from disk. 
		* Prompts a warning if the file already exists.
		* @param[out] path							Full path to the selected file.
		* @param[in, optional] placeholder			Placeholder filename for the file to use as save file.
		* @param[in, optional] fileHint				Hint for the type of file to select.
		* @param[in, optional] extensions			List of target file extensions.
		* @returns									True if the user successfully selected a file, false otherwise.
		*/
		bool SelectSaveFileDialog(string& path, string placeholder, string fileHint, std::vector<string> fileExtensions);

		/*
		* Retrieve the path to the user's app data folder.
		*/
		string GetAppDataDir();

	}; // End of namespace FileDialogUtils

}; // End of namespace app.