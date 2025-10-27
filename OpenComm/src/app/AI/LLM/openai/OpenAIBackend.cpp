#include "OpenAIBackend.h"

namespace app
{
    bool OpenAIBackend::InferenceActive()
    {
        return false;
    }

    void OpenAIBackend::Prompt(string prompt, std::function<void(string, void*)> callback, void* data)
    {

    }

}; // End of namespace app.