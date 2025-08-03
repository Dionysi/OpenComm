#include "DefaultAppState.h"


namespace app
{
	DefaultAppState::DefaultAppState(std::vector<MenuItemGroup> menuItems)
		: AppState(menuItems)
	{

	}

	void DefaultAppState::OnEnable(void* usrPtr)
	{

	}

	void DefaultAppState::OnDisable(void* usrPtr)
	{

	}

	bool DefaultAppState::HandleInput(float64 dt, core::Window& window)
	{
		return false;
	}

	void DefaultAppState::Tick(float64 dt, core::Window& window)
	{

	}

	void DefaultAppState::Draw(float64 dt, core::Window& window)
	{

	}

	void DefaultAppState::Gui(float64 dt, core::Window& window)
	{

	}

}; // End of namespace app.