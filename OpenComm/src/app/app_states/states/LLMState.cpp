#include "LLMState.h"
#include "app/AI/LLM/LLama.h"
#include "core/debug/Log.h"
#include "app/gui/widgets/MultilineTextBox.h"

namespace app
{



	LLMState::LLMState(std::unique_ptr<LLama> llama)
		: m_LLama(std::move(llama))
	{

	}

	std::unique_ptr<LLMState> LLMState::Create()
	{
		//std::unique_ptr<LLama> llama = LLama::Create();

		//if (!llama) return nullptr;
		//return std::unique_ptr <LLMState>(new LLMState(std::move(llama)));

		return std::unique_ptr<LLMState>(new LLMState(nullptr));
	}

	void LLMState::OnEnable(void* usrPtr)
	{
	}

	void LLMState::OnDisable(void* usrPtr)
	{
	}

	bool LLMState::HandleInput(float64 dt)
	{
		return false;
	}

	void LLMState::Tick(float64 dt)
	{
	}

	void LLMState::Draw(float64 dt)
	{
	}

	void LLMState::Gui(float64 dt)
	{

	}

}; // End of namespace app.