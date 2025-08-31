#include "CreateProjectOverlayGui.h"


#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include <iterator>

namespace app
{

	namespace ImGuiEx
	{

		void CreateProjectOverlayGui(CreateProjectOverlayParams& m_TextboxParams)
		{

            string popupName = string("Create Project");
            
            if (m_TextboxParams.openPopup)
            {
                m_TextboxParams.openPopup = false;

                m_TextboxParams._ProjectName.assign("");
                m_TextboxParams._ProjectName.resize(m_TextboxParams.maxNameLength + 1);

                ImGui::OpenPopup(popupName.c_str());
            }


            if (ImGui::BeginPopupModal(popupName.c_str(), nullptr,
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
            {
                // Focus on text field automatically.
                if (ImGui::IsWindowAppearing())
                {
                    ImGui::SetKeyboardFocusHere();
                }

                // Text input field.
                ImGui::Text("Project name");
                ImGui::SameLine();
                if (ImGui::InputText("##", m_TextboxParams._ProjectName.data(), m_TextboxParams.maxNameLength))
                {

                }

                
                ImGuiStyle style = ImGui::GetStyle();
                float32 buttonWidths = ImGui::CalcTextSize("Create").x + ImGui::CalcTextSize("Cancel").x +
                    style.FramePadding.x * 4.0f;

                float32 contentWidth = ImGui::GetContentRegionAvail().x;
                float32 buttonSpacing = (contentWidth - buttonWidths) / 3.0f;



                // Buttons.
                ImGui::Separator();
                ImGui::SetCursorPosX(buttonSpacing);
                if (ImGui::Button("Create")) 
                { 
                    ImGui::CloseCurrentPopup();

                    m_TextboxParams._ProjectName.resize(std::strlen(m_TextboxParams._ProjectName.c_str()));
                    m_TextboxParams.OnCreate(m_TextboxParams._ProjectName);
                }
                ImGui::SameLine(0.0f, buttonSpacing);
                if (ImGui::Button("Cancel")) 
                { 
                    ImGui::CloseCurrentPopup();
                    m_TextboxParams.OnCancel();
                }
                ImGui::EndPopup();
            }
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.
