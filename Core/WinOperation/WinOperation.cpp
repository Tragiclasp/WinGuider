#include "../Header/WinOperation.h"

namespace WinGuider::Core::Test {
    int WinOperationTest(int &argc, char *argv[]) {
        try {
            
            WinOperation::BasicCmdArg basicArg = WinOperation::OpenControl();
            basicArg = WinOperation::ClickContainer(basicArg, L"系统和安全");
            basicArg = WinOperation::ClickContainer(basicArg, L"电源选项");
            basicArg = WinOperation::ClickContainer(basicArg, L"选择关闭笔记本计算机盖的功能");
            
            WinOperation::BasicCmdArg basicArg = WinOperation::OpenSettings();
            std::wstring uiTree = WinOperation::GetUITree(basicArg.pAutomation, basicArg.pWindow);
            WinOperation::PrintJSON(uiTree);
            // 释放资源
            if (basicArg.pAutomation) basicArg.pAutomation->Release();
            if (basicArg.pWindow) basicArg.pWindow->Release();
            if (basicArg.pContainer) basicArg.pContainer->Release();
        } catch (WinOperationException &e) {
            std::cerr << "WinOperationException caught: " << e.what() << " (type " << e.type << ")" << std::endl;
            return e.type;
        } catch (std::exception &e) {
            std::cerr << "Standard exception caught: " << e.what() << std::endl;
            return -1;
        }
        return 0;
    }
}

#ifndef QT_WIDGETS_LIB

int main(int argc, char *argv[]) {
    return WinGuider::Core::Test::WinOperationTest(argc, argv);
}

#endif

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::OpenSettings() {
    IUIAutomation* pAutomation = nullptr;
    try {
        pAutomation = GetAutomationPtr();
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }

    // 打开显示设置页面
    ShellExecuteA(NULL, "open", "ms-settings:home", NULL, NULL, SW_SHOWNORMAL);

    // 等待“设置”窗口出现（循环查找，最多10秒）
    IUIAutomationElement* pSettingsWindow = nullptr;
    bool found = false;
    for (int i = 0; i < 20; ++i) {  // 每0.5秒查一次
        try {
            pSettingsWindow = SearchForWindowByName(L"设置", pAutomation);
        } catch (WinOperationException &e) {
            pAutomation->Release();
            CoUninitialize();
            throw; // 重新抛出异常
        }

        if (pSettingsWindow) {
            found = true;
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    if (!found) {
        pAutomation->Release();
        CoUninitialize();
        throw WinOperationException(L"Settings window not found. Please check the language or manually open the settings window to confirm the title.", 
            SETTINGS_WINDOW_NOT_FOUND);
    }
    return (BasicCmdArg){pAutomation, pSettingsWindow, nullptr};
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::ExecuteCommand(BasicCmdArg basicArg, std::vector<std::wstring> command) {
    if (command.empty()) return (BasicCmdArg){nullptr, nullptr, nullptr};
    std::wstring func = command[0];
    try {
        if (func == L"opensettings") return OpenSettings();
        if (func == L"setcontainer" && command.size() >= 2) return SetContainer(basicArg, command[1].c_str());
        if (func == L"clickcontainer" && command.size() >= 2) return ClickContainer(basicArg, command[1].c_str());
        if (func == L"settogglestate" && command.size() >= 2) return SetToggleState(basicArg, command[1].c_str());
        if (func == L"setexpcolstate" && command.size() >= 2) return SetExpColState(basicArg, command[1].c_str());
        if (func == L"opencontrol") return OpenControl();
        if (func == L"setrangevalue" && command.size() >= 2) return SetRangeValue(basicArg, command[1].c_str());
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    return (BasicCmdArg){nullptr, nullptr, nullptr};
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetContainer(BasicCmdArg basicArg, const wchar_t* containerName) {
    IUIAutomationElement* pContainer = nullptr;
    for (int i = 0; i < 20; i++) {
        try {
            pContainer = FindElementByName(basicArg.pAutomation, basicArg.pWindow, containerName);
        } catch (WinOperationException &e) {
            throw; // 重新抛出异常
        }
        if (pContainer) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    return (BasicCmdArg){basicArg.pAutomation, basicArg.pWindow, pContainer};
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::ClickContainer(BasicCmdArg basicArg, const wchar_t* containerName) {
    try { // 设置容器
        basicArg = SetContainer(basicArg, containerName);
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    if (!basicArg.pContainer) {
        throw WinOperationException(L"ClickContainer: Container not found.", CONTAINER_NOT_FOUND);
    }
    // 获取窗口句柄并置前
    HWND hwnd = nullptr;
    basicArg.pWindow->get_CurrentNativeWindowHandle((UIA_HWND*)&hwnd);
    SetForegroundWindow(hwnd);
    Sleep(500);
    // 获取控件位置
    RECT rect;
    HRESULT hr = basicArg.pContainer->get_CurrentBoundingRectangle(&rect);
    if (FAILED(hr)) throw WinOperationException(L"ClickContainer: Failed to get bounding rectangle.", FAILED_TO_GET_RECT);
    // 模拟点击
    SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
    INPUT input[2] = {0};
    input[0].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].type = INPUT_MOUSE;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(2, input, sizeof(INPUT));
    return basicArg;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetToggleState(BasicCmdArg basicArg, const wchar_t* state) {
    IUIAutomationTogglePattern* pToggle = nullptr;
    try {
        pToggle = (IUIAutomationTogglePattern*)FindControlByType(basicArg.pAutomation, basicArg.pContainer, UIA_TogglePatternId);
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    if (!pToggle) throw WinOperationException(L"SetToggleState: TogglePattern control not found.", TOGGLE_NOT_FOUND);

    if (wcscmp(state, L"on") == 0) {
        ToggleState currentState;
        HRESULT hr = pToggle->get_CurrentToggleState(&currentState);
        if (FAILED(hr)) {
            pToggle->Release();
            throw WinOperationException(L"SetToggleState: Failed to get current toggle state.", FAILED_TO_GET_TOGGLE_STATE);
        }
        if (currentState != ToggleState_On) pToggle->Toggle();
    } else if (wcscmp(state, L"off") == 0) {
        ToggleState currentState;
        HRESULT hr = pToggle->get_CurrentToggleState(&currentState);
        if (FAILED(hr)) {
            pToggle->Release();
            throw WinOperationException(L"SetToggleState: Failed to get current toggle state.", FAILED_TO_GET_TOGGLE_STATE);
        }
        if (currentState != ToggleState_Off) pToggle->Toggle();
    } else {
        pToggle->Release();
        throw WinOperationException(L"SetToggleState: Invalid toggle state parameter.", INVALID_TOGGLE_STATE);
    }
    pToggle->Release();
    return basicArg;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetExpColState(BasicCmdArg basicArg, const wchar_t* state) {
    IUIAutomationExpandCollapsePattern* pExpandCollapse = nullptr;
    try {
        pExpandCollapse = (IUIAutomationExpandCollapsePattern*)FindControlByType(basicArg.pAutomation, basicArg.pContainer, UIA_ExpandCollapsePatternId);
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    if (!pExpandCollapse) throw WinOperationException(L"SetExpColState: ExpandCollapsePattern control not found.", EXPCOLL_NOT_FOUND);

    if (wcscmp(state, L"exp") == 0) {
        ExpandCollapseState currentState;
        HRESULT hr = pExpandCollapse->get_CurrentExpandCollapseState(&currentState);
        if (FAILED(hr)) {
            pExpandCollapse->Release();
            throw WinOperationException(L"SetExpColState: Failed to get current expand/collapse state.", FAILED_TO_GET_EXPCOL_STATE);
        }
        if (currentState != ExpandCollapseState_Expanded) pExpandCollapse->Expand();
    } else if (wcscmp(state, L"col") == 0) {
        ExpandCollapseState currentState;
        HRESULT hr = pExpandCollapse->get_CurrentExpandCollapseState(&currentState);
        if (FAILED(hr)) {
            pExpandCollapse->Release();
            throw WinOperationException(L"SetExpColState: Failed to get current expand/collapse state.", FAILED_TO_GET_EXPCOL_STATE);
        }
        if (currentState != ExpandCollapseState_Collapsed) pExpandCollapse->Collapse();
    } else {
        pExpandCollapse->Release();
        throw WinOperationException(L"SetExpColState: Invalid expand/collapse state parameter.", INVALID_EXPCOL_STATE);
    }
    pExpandCollapse->Release();
    return basicArg;
}

RECT WinGuider::Core::WinOperation::GetContainerRect(BasicCmdArg basicArg) {
    RECT rect;
    HRESULT hr = basicArg.pContainer->get_CurrentBoundingRectangle(&rect);
    if (FAILED(hr)) throw WinOperationException(L"GetContainerRect: Failed to get bounding rectangle.", FAILED_TO_GET_RECT);
    return rect;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetRangeValue(BasicCmdArg basicArg, const wchar_t* value) {
    try {
        IUIAutomationRangeValuePattern* pRangeValue = (IUIAutomationRangeValuePattern*)FindControlByType(basicArg.pAutomation, basicArg.pContainer, UIA_RangeValuePatternId);
        if (!pRangeValue) throw WinOperationException(L"SetRangeValue: RangeValuePattern control not found.", RANGEVALUE_NOT_FOUND);

        double val = wcstod(value, nullptr);
        HRESULT hr = pRangeValue->SetValue(val);
        if (FAILED(hr)) {
            pRangeValue->Release();
            throw WinOperationException(L"SetRangeValue: Failed to set range value.", FAILED_TO_SET_RANGEVALUE);
        }
        pRangeValue->Release();
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    return basicArg;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::OpenControl() {
    IUIAutomation* pAutomation = nullptr;
    try {
        pAutomation = GetAutomationPtr();
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }

    // 打开控制面板
    ShellExecuteA(NULL, "open", "control", NULL, NULL, SW_SHOWNORMAL);

    // 等待“控制面板”窗口出现（循环查找，最多10秒）
    IUIAutomationElement* pControlPanelWindow = nullptr;
    bool found = false;
    for (int i = 0; i < 20; ++i) {  // 每0.5秒查一次
        try {
            pControlPanelWindow = SearchForWindowByName(L"控制面板", pAutomation);
        } catch (WinOperationException &e) {
            pAutomation->Release();
            CoUninitialize();
            throw; // 重新抛出异常
        }

        if (pControlPanelWindow) {
            found = true;
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    if (!found) {
        pAutomation->Release();
        CoUninitialize();
        throw WinOperationException(L"Control Panel window not found. Please check the language or manually open the control panel window to confirm the title.", 
            CONTROL_WINDOW_NOT_FOUND);
    }
    return (BasicCmdArg){pAutomation, pControlPanelWindow, nullptr};
}