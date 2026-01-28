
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
}

#endif //WINGUIDER_WINOPERATION_H