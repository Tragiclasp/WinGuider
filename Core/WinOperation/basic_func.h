#ifndef BASIC_FUNC_H
#define BASIC_FUNC_H

#include "framework.h"
#include "exceptions.h"

namespace WinGuider::Core::WinOperation {
    struct UITree {
        IUIAutomationElement* element; // 当前结点元素
        std::vector<UITree*>  children; // 子结点列表
        int                   numElements; // 当前结点及其子孙元素总数
        UITree*               parent; // 父结点指针
        std::wstring          name; // 当前结点元素名称
    };
}

namespace WinGuider::Core::WinOperation {
    IUIAutomationElement* SearchForWindowByName(const wchar_t* windowName,
												IUIAutomation* pAutomation); // 搜索指定名称的窗口
    IUIAutomation*        GetAutomationPtr(); // 获取 IUIAutomation 指针
    // 在指定容器中查找指定名称的元素
    IUIAutomationElement* FindElementByName(
        IUIAutomation* pAutomation,
        IUIAutomationElement* pContainer,
        const wchar_t*        name
		);
    // 在指定容器中查找指定类型的控件
    void*                 FindControlByType(IUIAutomation* pAutomation,
											IUIAutomationElement* pContainer, int controlType);
    void*                 GetControlByType(IUIAutomationElement* pElement, int controlType);
    IUIAutomationElement* ScrollForElement(
        IUIAutomationElementArray* pElements,
        IUIAutomationElementArray* pScrolls,
        int                        numElements,
        int                        numScrolls, 
        int                        crtScroll
		);
	// 获取窗口当前页面的 UI 树
    std::wstring          GetUITreeJSON(IUIAutomation* pAutomation, IUIAutomationElement* pWindow);
	// 获取子元素列表
    std::vector<IUIAutomationElement*> GetChildElements(IUIAutomation* pAutomation,
														IUIAutomationElement* pElement);
	// 将 wchar_t* 转换为 JSON 字符串
    std::wstring                       ToJSONString(const wchar_t* str);
	// 深度优先遍历 UI 树（仅限一个页面内），构建为 JSON 字符串
    void                               DfsUITreeJSON(IUIAutomation* pAutomation,
													 IUIAutomationElement* pElement,
													 std::wstring&         json);
    void                               PrintJSON(const std::wstring json); // 打印 JSON 字符串
    // 打印部分 JSON 字符串
    void                               PrintSubJSON(const std::wstring json, int& indent,
                                                    bool& inString);
	// 获取所有子孙元素（仅存储为列表）
    std::vector<IUIAutomationElement*> GetAllDescendants(IUIAutomation* pAutomation,
														 IUIAutomationElement* pElement);
    std::wstring                       GetElementName(IUIAutomationElement* pElement); // 获取元素名称
    // 将 JSON 写入文件
    void                               WriteJSONToFile(const std::wstring json, 
													   const std::string  filename);
    // 点击指定区域
    void                               ClickRect(IUIAutomationElement* pWindow, RECT rect);
    UITree*                            GetUITree(IUIAutomation* pAutomation, 
												 IUIAutomationElement* pElement);
    // 获取从根节点到目标节点的路径
    std::vector<UITree*>               GetNodeRoute(UITree* root, UITree* target);
    std::wstring                       UITreeToJSON(UITree* node); // 将 UITree 转换为 JSON 字符串
    // 搜索指定名称的元素并返回其矩形区域
    RECT                               SearchForRect(UITree* root, const wchar_t* targetName);
    std::vector<IUIAutomationElement*> SearchForElementsByName(UITree* root, 
                                                               const wchar_t* targetName);
}

#endif // BASIC_FUNC_H
