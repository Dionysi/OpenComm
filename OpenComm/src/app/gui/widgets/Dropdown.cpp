#include "Dropdown.h"

namespace app
{
	namespace ImGuiEx
	{
		

		bool Dropdown(std::vector<string> options, string current, int32 selected)
		{
			return true;
		}

		bool Dropdown(std::vector<string> options, int32& selected)
		{
			return Dropdown(options, options[selected], selected);
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.


