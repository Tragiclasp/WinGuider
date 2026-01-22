#ifndef BASIC_FUNC_H
#define BASIC_FUNC_H

#include "framework.h"
#include "exceptions.h"

namespace WinGuider::Core::WinOperation {
    IUIAutomationElement* SearchForWindowByName(const wchar_t* windowName, IUIAutomation* pAutomation); // 搜索指定名称的窗口
    IUIAutomation*        GetAutomationPtr(); // 获取 IUIAutomation 指针
    // 在指定容器中查找指定名称的元素
    IUIAutomationElement* FindElementByName(
        IUIAutomation* pAutomation, 
        IUIAutomationElement* pContainer, 
        const wchar_t*        name
    );
    // 在指定容器中查找指定类型的控件
    void*                 FindControlByType(IUIAutomation* pAutomation, IUIAutomationElement* pContainer, int controlType);
    void*                 GetControlByType(IUIAutomationElement* pElement, int controlType);
    IUIAutomationElement* ScrollForElement(
        IUIAutomationElementArray* pElements, 
        IUIAutomationElementArray* pScrolls, 
        int                        numElements, 
        int                        numScrolls, 
        int crtScroll
    );
}

#endif // BASIC_FUNC_H