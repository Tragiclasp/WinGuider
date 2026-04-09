#ifndef WINGUIDER_WINOPERATION_H
#define WINGUIDER_WINOPERATION_H

#include "../WinOperation/basic_func.h"

namespace WinGuider::Core::WinOperation {
    struct BasicCmdArg { // 用于传递基本命令参数
        IUIAutomation* pAutomation;
        IUIAutomationElement* pWindow;
        IUIAutomationElement* pContainer;
    };
}

namespace WinGuider::Core::WinOperation {
    BasicCmdArg ExecuteCommand(BasicCmdArg basicArg, std::vector<std::wstring> command);
    BasicCmdArg OpenSettings();
    BasicCmdArg SetContainer(BasicCmdArg basicArg, const wchar_t* containerName);
    BasicCmdArg ClickContainer(BasicCmdArg basicArg, const wchar_t* containerName);
    BasicCmdArg SetToggleState(BasicCmdArg basicArg, const wchar_t* state);
    BasicCmdArg SetExpColState(BasicCmdArg basicArg, const wchar_t* state);
    RECT        GetContainerRect(BasicCmdArg basicArg);
    BasicCmdArg SetRangeValue(BasicCmdArg basicArg, const wchar_t* value);
    BasicCmdArg OpenControl();
    // 获取完整 UI 树的 JSON 表示（包含所有页面）
    void        GetCompleteUITreeJSON(IUIAutomation* pAutomation, IUIAutomationElement* pWindow,
									  std::wstring& json, std::vector<std::wstring>& route,
									  std::vector<std::wstring>& containerClicked, int& indent,
                                      bool& inString);
    bool        DfsToClick(IUIAutomation* pAutomation, IUIAutomationElement* pWindow, 
                           std::vector<std::wstring>& containerClicked, UITree* crtNode,
                           std::vector<IUIAutomationElement*>& elementsToClick);
    UITree*     BfsForUITree(IUIAutomation* pAutomation, IUIAutomationElement* pWindow);
}

#endif //WINGUIDER_WINOPERATION_H
