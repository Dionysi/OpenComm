#pragma once
#include "types.h"
#include <ImGui/imgui.h>
#include <functional>
#include "core/window/InputHandler.h"

namespace app
{

	/*
	* Represents the data required for displaying a menu item.
	*/
	struct MenuItem
	{

	public:
		/*
		* Name of the menu item.
		*/
		string label;
		/*
		* Indicates if user interaction is enabled.
		*/
		bool* enabled;
		/*
		* Indicates if the menu item is currently selected.
		*/
		bool* selected;

		/*
		* Callback function for when the menu item is being clicked.
		*/
		std::function<void()> onClick;
		/*
		* Optional a key-combination used to trigger the callback function.
		* TODO, Optional: Change to std::optional<core::KeyCombo> to check for
		* shortcut set, rather than checking for more than 0 keystrokes.
		*/
		core::KeyCombo shortcut;

		/*
		* Sub menu items that open when the user hovers the menu item.
		*/
		std::vector<MenuItem> subMenu;

		bool operator==(const MenuItem& a)
		{
			return 
				label == a.label;
		}

	private:
		/*
		* Converts a key to string.
		* TODO: add to utility function later.
		*/
		const std::string KeyToString(core::Key key)
		{
			switch (key)
			{
				// Printable characters
			case core::Key::Space:         return "Space";
			case core::Key::Aposthrophe:   return "'";
			case core::Key::Comma:         return ",";
			case core::Key::Minus:         return "-";
			case core::Key::Period:        return ".";
			case core::Key::Slash:         return "/";
			case core::Key::Zero:          return "0";
			case core::Key::One:           return "1";
			case core::Key::Two:           return "2";
			case core::Key::Three:         return "3";
			case core::Key::Four:          return "4";
			case core::Key::Five:          return "5";
			case core::Key::Six:           return "6";
			case core::Key::Seven:         return "7";
			case core::Key::Eight:         return "8";
			case core::Key::Nine:          return "9";
			case core::Key::SemiColon:     return ";";
			case core::Key::Equal:         return "=";
			case core::Key::A:             return "A";
			case core::Key::B:             return "B";
			case core::Key::C:             return "C";
			case core::Key::D:             return "D";
			case core::Key::E:             return "E";
			case core::Key::F:             return "F";
			case core::Key::G:             return "G";
			case core::Key::H:             return "H";
			case core::Key::I:             return "I";
			case core::Key::J:             return "J";
			case core::Key::K:             return "K";
			case core::Key::L:             return "L";
			case core::Key::M:             return "M";
			case core::Key::N:             return "N";
			case core::Key::O:             return "O";
			case core::Key::P:             return "P";
			case core::Key::Q:             return "Q";
			case core::Key::R:             return "R";
			case core::Key::S:             return "S";
			case core::Key::T:             return "T";
			case core::Key::U:             return "U";
			case core::Key::V:             return "V";
			case core::Key::W:             return "W";
			case core::Key::X:             return "X";
			case core::Key::Y:             return "Y";
			case core::Key::Z:             return "Z";
			case core::Key::LeftBracket:   return "[";
			case core::Key::BackSlash:     return "\\";
			case core::Key::RightBracket:  return "]";
			case core::Key::GraveAccent:   return "`";

				// Function and navigation keys
			case core::Key::Escape:        return "Escape";
			case core::Key::Enter:         return "Enter";
			case core::Key::Tab:           return "Tab";
			case core::Key::BackSpace:     return "Backspace";
			case core::Key::Instert:       return "Insert";
			case core::Key::Delete:        return "Delete";
			case core::Key::Right:         return "Right";
			case core::Key::Left:          return "Left";
			case core::Key::Down:          return "Down";
			case core::Key::Up:            return "Up";
			case core::Key::PageUp:        return "PageUp";
			case core::Key::PageDown:      return "PageDown";
			case core::Key::Home:          return "Home";
			case core::Key::End:           return "End";
			case core::Key::CapsLock:      return "CapsLock";
			case core::Key::ScrollLock:    return "ScrollLock";
			case core::Key::NumLock:       return "NumLock";
			case core::Key::PrintScreen:   return "PrintScreen";
			case core::Key::KeyPause:      return "Pause";

				// Function keys
			case core::Key::F1:            return "F1";
			case core::Key::F2:            return "F2";
			case core::Key::F3:            return "F3";
			case core::Key::F4:            return "F4";
			case core::Key::F5:            return "F5";
			case core::Key::F6:            return "F6";
			case core::Key::F7:            return "F7";
			case core::Key::F8:            return "F8";
			case core::Key::F9:            return "F9";
			case core::Key::F10:           return "F10";
			case core::Key::F11:           return "F11";
			case core::Key::F12:           return "F12";
			case core::Key::F13:           return "F13";
			case core::Key::F14:           return "F14";
			case core::Key::F15:           return "F15";
			case core::Key::F16:           return "F16";
			case core::Key::F17:           return "F17";
			case core::Key::F18:           return "F18";
			case core::Key::F19:           return "F19";
			case core::Key::F20:           return "F20";
			case core::Key::F21:           return "F21";
			case core::Key::F22:           return "F22";
			case core::Key::F23:           return "F23";
			case core::Key::F24:           return "F24";
			case core::Key::F25:           return "F25";

				// Numpad
			case core::Key::KP0:           return "Num 0";
			case core::Key::KP1:           return "Num 1";
			case core::Key::KP2:           return "Num 2";
			case core::Key::KP3:           return "Num 3";
			case core::Key::KP4:           return "Num 4";
			case core::Key::KP5:           return "Num 5";
			case core::Key::KP6:           return "Num 6";
			case core::Key::KP7:           return "Num 7";
			case core::Key::KP8:           return "Num 8";
			case core::Key::KP9:           return "Num 9";
			case core::Key::KPDeicmal:     return "Num .";
			case core::Key::KPDivice:      return "Num /";
			case core::Key::KPMultiply:    return "Num *";
			case core::Key::KPSubtract:    return "Num -";
			case core::Key::KPAdd:         return "Num +";
			case core::Key::KPEnter:       return "Num Enter";
			case core::Key::KPEqual:       return "Num =";

				// Modifiers
			case core::Key::LeftShift:     return "Shft";
			case core::Key::LeftControl:   return "Ctrl";
			case core::Key::LeftAlt:       return "Alt";
			case core::Key::LeftSuper:     return "Super";
			case core::Key::RightShift:    return "Right Shift";
			case core::Key::RightControl:  return "Right Ctrl";
			case core::Key::RightAlt:      return "Right Alt";
			case core::Key::Rightsuper:    return "Right Super";
			case core::Key::KeyMenu:       return "Menu";

				// Extended
			case core::Key::World1:        return "World 1";
			case core::Key::World2:        return "World 2";

			default:                 return "Unknown";
			}
		}

	public:
		/*
		* Convert the shortcut to their respective string.
		*/
		const string ShortcutToString()
		{
			// No shortcut, empty string.
			if (shortcut.keyStrokes.size() == 0) return string("");

			string shortcutString = KeyToString(shortcut.keyStrokes[0].key);

			for (uint64 i = 1; i < shortcut.keyStrokes.size(); i++)
			{
				shortcutString += " + " + KeyToString(shortcut.keyStrokes[i].key);
			}

			return shortcutString;
		}

	}; // End of struct MenuItem.

	struct MenuItemGroup
	{
		/*
		* Name of the menu item group.
		*/
		string label;
		/*
		* Priority of the group to display on the menu bar. 
		* Higher priority is further to the left.
		*/
		uint32 priority = 0;
		/*
		* List of menu items corresponding to the menu item
		* group.
		*/
		std::vector<MenuItem> menuItems;
	};

}; // End of namespace app.