#pragma once
#include "Injector.hpp"
#include "OS-ImGui/OS-ImGui.h"
#include <fstream>
#include <shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

//MEMORY
std::string _lastDllPath = "";
std::string _lastProcessName = "";


//VARS
BOOL _menuInited = false;

std::vector<PROCESSENTRY32> processentry32List;
int processentry32Selected = -1;

std::string _fullDllPath = "";


std::string _bottomMessageStatus = "";
INT32 _messageType = 0; //0 info, 1 good, 2 bad


//LOGIC

VOID UpdateProcessesList()
{
    processentry32List = ProcessMgr.GetProcessesList(false);
    if (!processentry32List.empty() && processentry32Selected < 0)
        processentry32Selected = 0;
}

std::string GetExeDir()
{
    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    PathRemoveFileSpecA(path);
    return std::string(path);
}

void SaveSettings()
{
    std::string filePath = GetExeDir() + "\\settings.ini";

    std::ofstream out(filePath, std::ios::trunc);
    if (!out) return;

    _lastDllPath = _fullDllPath;
    _lastProcessName = processentry32List[processentry32Selected].szExeFile;

    out << _lastDllPath << "\n";
    out << _lastProcessName << "\n";
}


void LoadSettings()
{
    std::string filePath = GetExeDir() + "\\settings.ini";

    std::ifstream in(filePath);
    if (!in.is_open()) return;

    std::getline(in, _lastDllPath);
    std::getline(in, _lastProcessName);

    // Restore DLL path
    if (!_lastDllPath.empty())
        _fullDllPath = _lastDllPath;

    // Try to match process
    UpdateProcessesList();
    for (int i = 0; i < (int)processentry32List.size(); i++)
    {
        if (_lastProcessName == processentry32List[i].szExeFile)
        {
            processentry32Selected = i;
            break;
        }
    }
}


VOID InjectDLL()
{
    SaveSettings();

    if (_fullDllPath.size() < 1)
    {
        _messageType = 2;
        _bottomMessageStatus = "Invalid DLL path";
        return;
    }

    if (InjectDLLSimple(processentry32List[processentry32Selected].szExeFile, _fullDllPath.c_str()))
    {
        _bottomMessageStatus = "SUCESS - INJECTED";
    }
	else
    {
        _bottomMessageStatus = "ERROR";
    }
}


//UI

std::string OpenFileDialog()
{
    char filename[MAX_PATH] = { 0 };

    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFilter = "Dynamic Link Libraries (*.dll)\0*.dll\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    ofn.lpstrDefExt = "dll"; 

    if (GetOpenFileNameA(&ofn))
    {
        return filename;
    }
    return {};
}



VOID RenderProcessCombo()
{
    const char* preview = "(no processes)";
    static char previewBuf[300];

    if (!processentry32List.empty())
    {
        if (processentry32Selected < 0 ||
            processentry32Selected >= (int)processentry32List.size())
            processentry32Selected = 0;

        snprintf(previewBuf, sizeof(previewBuf),
            "%s [%lu]",
            processentry32List[processentry32Selected].szExeFile,
            processentry32List[processentry32Selected].th32ProcessID);

        preview = previewBuf;
    }

    if (ImGui::BeginCombo("##PROCESS", preview))
    {
        for (int n = 0; n < (int)processentry32List.size(); n++)
        {
            char display[300];
            snprintf(display, sizeof(display),
                "%s [%lu]",
                processentry32List[n].szExeFile,
                processentry32List[n].th32ProcessID);

            bool isSelected = (processentry32Selected == n);

            if (ImGui::Selectable(display, isSelected))
            {
                //Happens when selected
                processentry32Selected = n;
                //AttachToProcess(processentry32List[n]);
            }


            if (isSelected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}

VOID Render()
{

    if (!_menuInited)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);

        _menuInited = true;
    }

    ImGui::Begin("W | DLL INJECTOR", nullptr,
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse);
    {
        RenderProcessCombo();
        ImGui::SameLine();
        if (ImGui::Button("Refresh"))
        {
            UpdateProcessesList();
        }

        ImGui::Text("DLL PATH");
        ImGui::SameLine();

        ImGui::InputText("##dllPathEntry", _fullDllPath.data(), _fullDllPath.size(), ImGuiInputTextFlags_ReadOnly);

    	ImGui::SameLine();
        if (ImGui::Button("Choose File"))
        {
            _fullDllPath = OpenFileDialog();
        }

        if (ImGui::Button("INJECT"))
        {
            InjectDLL();
        }

        if (_bottomMessageStatus.size() > 0)
        {
            ImGui::TextColored(ImVec4(255, 0, 0, 1), _bottomMessageStatus.c_str());
        }


        
    //    ImGui::SameLine();
    //    ImGui::ColorButton("##status", ProcessMgr.ProcHandle != NULL ? ImVec4(0, 1, 0, 1) : ImVec4(1, 0, 0, 1),
    //        ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop, ImVec2(16, 16));

    //    static CHAR buf[512] = "";
    //    ImGui::InputText("MATRIX ADDRESS", buf, IM_ARRAYSIZE(buf));

    //    static VEC3 targetPos{ 0,0,0 };
    //    ImGui::SetNextItemWidth(56);
    //    ImGui::InputScalar("##X", ImGuiDataType_Float, &targetPos.x, NULL, NULL, "%.3f");

    //    ImGui::SameLine();
    //    ImGui::SetNextItemWidth(56);
    //    ImGui::InputScalar("##Y", ImGuiDataType_Float, &targetPos.y, NULL, NULL, "%.3f");

    //    ImGui::SameLine();
    //    ImGui::SetNextItemWidth(56);
    //    ImGui::InputScalar("##Z", ImGuiDataType_Float, &targetPos.z, NULL, NULL, "%.3f");


    //    static int r = 255;
    //    static int g = 0;
    //    static int b = 0;

    //    // inputs for RGB
    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("R", ImGuiDataType_S32, &r, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("G", ImGuiDataType_S32, &g, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("B", ImGuiDataType_S32, &b, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    // convert to ImVec4 (0–1 range)
    //    ImVec4 color = ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, 1.0f);

    //    // draw square preview
    //    ImGui::ColorButton("##rgbPreview", color,
    //        ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop,
    //        ImVec2(16, 16));

    //    ImGui::SameLine();
    //    ImGui::LabelText("", "COL. MAJOR");



    //    static int r2 = 0;
    //    static int g2 = 255;
    //    static int b2 = 0;
    //    //0AA216F4
    //    // inputs for RGB
    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("R2", ImGuiDataType_S32, &r2, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("G2", ImGuiDataType_S32, &g2, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    ImGui::SetNextItemWidth(44);
    //    ImGui::InputScalar("B2", ImGuiDataType_S32, &b2, NULL, NULL, "%d", ImGuiInputTextFlags_CharsDecimal);
    //    ImGui::SameLine();

    //    // convert to ImVec4 (0–1 range)
    //    ImVec4 color2 = ImVec4(r2 / 255.0f, g2 / 255.0f, b2 / 255.0f, 1.0f);

    //    // draw square preview
    //    ImGui::ColorButton("##rgbPreview", color2,
    //        ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop,
    //        ImVec2(16, 16));

    //    ImGui::SameLine();
    //    ImGui::LabelText("", "ROW MAJOR");


    //    if (ProcessMgr.ProcHandle != NULL)
    //    {
    //        uintptr_t addr = 0;
    //        if (buf[0] != '\0')
    //        {
    //            addr = strtoull(buf, nullptr, 16);

    //            FLOAT matrix[16];
    //            if (ProcessMgr.ReadMemory(addr, matrix))
    //            {

    //                Vec3 screen;
    //                if (WorldToScreen_ColumnMajor(Vec3(targetPos.x, targetPos.y, targetPos.z), screen, matrix, 1280, 960))
    //                {
    //                    Gui.Circle(Vec2(screen.x, screen.y), 15, ImColor(r, g, b), 6);
    //                }
    //            }
    //        }
    //    }

    //}
    //if (ProcessMgr.ProcHandle != NULL && ProcessMgr.ProcHandle != _targetedHandle)
    //{
    //    _targetedHandle = ProcessMgr.ProcHandle;
    //    //Gui.Quit();
    }
    ImGui::End();
}