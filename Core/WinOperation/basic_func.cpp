#include "basic_func.h"

IUIAutomation* WinGuider::Core::WinOperation::GetAutomationPtr() {
    IUIAutomation* pAutomation = nullptr;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        std::string exception_detail = "CoInitialize 失败: ";
        exception_detail.append(std::to_string(hr));
        throw WinOperationException(exception_detail.c_str(), COINITIALIZE_FAILED);
    }

    // 使用 CUIAutomation8（Windows 11 推荐）
    hr = CoCreateInstance(__uuidof(CUIAutomation8), NULL, CLSCTX_INPROC_SERVER,
        __uuidof(IUIAutomation), (void**)&pAutomation);
    if (FAILED(hr) || !pAutomation) {
        CoUninitialize();
        std::string exception_detail = "CoCreateInstance 失败: ";
        exception_detail.append(std::to_string(hr));
        throw WinOperationException(exception_detail.c_str(), COCREATEINSTANCE_FAILED);
    }
    return pAutomation;
}

WinGuider::Core::WinOperation::OpenSettingsResult WinGuider::Core::WinOperation::OpenSettings() {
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
        throw WinOperationException("Settings window not found. Please check the language or manually open the settings window to confirm the title.", SETTINGS_WINDOW_NOT_FOUND);
    }
    return { pAutomation, pSettingsWindow };
}

IUIAutomationElement* WinGuider::Core::WinOperation::SearchForWindowByName(
    const wchar_t* windowName, 
    IUIAutomation* pAutomation
) {
    IUIAutomationElement* pFoundWindow = nullptr;
    VARIANT varName;
    VariantInit(&varName);
    varName.vt = VT_BSTR;
    varName.bstrVal = SysAllocString(windowName);

    IUIAutomationCondition* pCondition = nullptr;
    if (pAutomation == NULL) {
        throw WinOperationException("SearchForWindowByName: IUIAutomation pointer is null.", PAUTOMATION_NULL);
    }
    pAutomation->CreatePropertyCondition(UIA_NamePropertyId, varName, &pCondition);

    IUIAutomationElement* pRoot = nullptr;
    pAutomation->GetRootElement(&pRoot);
    if (pRoot) {
        pRoot->FindFirst(TreeScope_Children, pCondition, &pFoundWindow);
        pRoot->Release();
    }

    VariantClear(&varName);
    if (pCondition) pCondition->Release();
    return pFoundWindow;
}

IUIAutomationElement* WinGuider::Core::WinOperation::FindElementByName(
    IUIAutomation* pAutomation, 
    IUIAutomationElement* pContainer, 
    const wchar_t* name
) {
    IUIAutomationElement* pFoundElement = nullptr;
    VARIANT varName;
    VariantInit(&varName);
    varName.vt = VT_BSTR;
    varName.bstrVal = SysAllocString(name);

    IUIAutomationCondition* pCondition = nullptr;
    if (pAutomation == NULL) {
        throw WinOperationException("FindElementByName: pAutomation is null.", PAUTOMATION_NULL);
    }
    pAutomation->CreatePropertyCondition(UIA_NamePropertyId, varName, &pCondition);

    if (pContainer) {
        pContainer->FindFirst(TreeScope_Descendants, pCondition, &pFoundElement);
    } else {
        throw WinOperationException("FindElementByName: pContainer is null.", PCONTAINER_NULL);
    }

    VariantClear(&varName);
    if (pCondition) pCondition->Release();
    return pFoundElement;
}

void* WinGuider::Core::WinOperation::FindControlByType(
    IUIAutomation* pAutomation, 
    IUIAutomationElement* pContainer, 
    int controlType
) {
    if (!pAutomation) throw WinOperationException("FindControlByType: pAutomation is null.", PAUTOMATION_NULL);
    if (!pContainer) throw WinOperationException("FindControlByType: pContainer is null.", PCONTAINER_NULL);

    IUIAutomationTreeWalker* pWalker = nullptr;
    HRESULT hr = pAutomation->get_RawViewWalker(&pWalker);
    if (FAILED(hr) || !pWalker) {
        throw WinOperationException("FindControlByType: Failed to get RawViewWalker.", FAILED_TO_GET_RAWVIEWWALKER);
    }
    
    IUIAutomationElement* pParent = nullptr;
    hr = pWalker->GetParentElement(pContainer, &pParent);
    if (FAILED(hr) || !pParent) {
        pParent = pContainer; // 如果没有父元素，则从容器本身开始
        pParent->AddRef();
    }
    
    // 遍历子元素，查找指定类型的控件
    IUIAutomationCondition* pTrueCondition = nullptr;
    pAutomation->CreateTrueCondition(&pTrueCondition);

    IUIAutomationElementArray* pDescendants = nullptr;
    pParent->FindAll(TreeScope_Descendants, pTrueCondition, &pDescendants);

    if (pTrueCondition) pTrueCondition->Release();
    pParent->Release();
    pWalker->Release();

    if (!pDescendants) return nullptr;

    int length = 0;
    pDescendants->get_Length(&length);
    for (int i = 0; i < length; ++i) {
        IUIAutomationElement* pElement = nullptr;
        pDescendants->GetElement(i, &pElement);

        if (pElement) {
            void* res = GetControlByType(pElement, controlType);
            if (res) return res;
            pElement->Release();
        }
    }
    return nullptr;
}

void* WinGuider::Core::WinOperation::GetControlByType(
    IUIAutomationElement* pElement, 
    int controlType
) {
    if (!pElement) return nullptr;
    void* res = nullptr;
    switch (controlType) {
        case UIA_TogglePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationTogglePattern), &res);
            break;
        case UIA_ValuePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationValuePattern), &res);
            break;
        case UIA_SelectionPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationSelectionPattern), &res);
            break;
        case UIA_RangeValuePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationRangeValuePattern), &res);
            break;
        case UIA_ExpandCollapsePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationExpandCollapsePattern), &res);
            break;
        case UIA_SelectionItemPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationSelectionItemPattern), &res);
            break;
        case UIA_WindowPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationWindowPattern), &res);
            break;
        case UIA_InvokePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationInvokePattern), &res);
            break;
        case UIA_ScrollPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationScrollPattern), &res);
            break;
        case UIA_DockPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationDockPattern), &res);
            break;
        case UIA_GridPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationGridPattern), &res);
            break;
        case UIA_TablePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationTablePattern), &res);
            break;
        case UIA_TextPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationTextPattern), &res);
            break;
        case UIA_TransformPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationTransformPattern), &res);
            break;
        case UIA_LegacyIAccessiblePatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationLegacyIAccessiblePattern), &res);
            break;
        case UIA_ScrollItemPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationScrollItemPattern), &res);
            break;
        case UIA_ItemContainerPatternId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationItemContainerPattern), &res);
            break;
        case UIA_ButtonControlTypeId:
            pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationInvokePattern), &res);
            break;
        // 可根据需要添加更多控件类型
        default:
            break;
    }
    return res;
}