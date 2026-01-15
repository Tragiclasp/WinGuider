#ifndef BASIC_FUNC_H
#define BASIC_FUNC_H

#include "framework.h"
#include "exceptions.h"

namespace WinGuider::Core::WinOperation {
    struct OpenSettingsResult { // OpenSettings 函数的返回结果结构体
        IUIAutomation* pAutomation_;
        IUIAutomationElement* pSettingsWindow_;
    };
}

namespace WinGuider::Core::WinOperation {
    OpenSettingsResult OpenSettings();
}

#endif // BASIC_FUNC_H