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
    std::wstring          GetUITree(IUIAutomation* pAutomation, IUIAutomationElement* pWindow); // 获取窗口当前页面的 UI 树
    std::vector<IUIAutomationElement*> GetChildElements(IUIAutomation* pAutomation, IUIAutomationElement* pElement); // 获取子元素列表
    std::wstring                       ToJSONString(const wchar_t* str); // 将 wchar_t* 转换为 JSON 字符串
    void                               DfsUITree(IUIAutomation* pAutomation, IUIAutomationElement* pElement, std::wstring& json); // 深度优先遍历 UI 树
    void                               PrintJSON(const std::wstring json); // 打印 JSON 字符串
}

#endif // BASIC_FUNC_H