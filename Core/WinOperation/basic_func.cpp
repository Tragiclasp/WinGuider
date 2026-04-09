#include "basic_func.h"

IUIAutomation* WinGuider::Core::WinOperation::GetAutomationPtr() {
    IUIAutomation* pAutomation = nullptr;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        std::wstring exception_detail = L"CoInitialize 失败: ";
        exception_detail.append(std::to_wstring(hr));
        throw WinOperationException(exception_detail.c_str(), COINITIALIZE_FAILED);
    }

    // 使用 CUIAutomation8（Windows 11 推荐）
    hr = CoCreateInstance(__uuidof(CUIAutomation8), NULL, CLSCTX_INPROC_SERVER,
						  __uuidof(IUIAutomation), (void**)&pAutomation);
    if (FAILED(hr) || !pAutomation) {
        CoUninitialize();
        std::wstring exception_detail = L"CoCreateInstance 失败: ";
        exception_detail.append(std::to_wstring(hr));
        throw WinOperationException(exception_detail.c_str(), COCREATEINSTANCE_FAILED);
    }
    return pAutomation;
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
        throw WinOperationException(L"SearchForWindowByName: IUIAutomation pointer is null.",
									PAUTOMATION_NULL);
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
    IUIAutomationElementArray* pFoundElements = nullptr;
    VARIANT varName;
    VariantInit(&varName);
    varName.vt = VT_BSTR;
    varName.bstrVal = SysAllocString(name);

    IUIAutomationCondition* pCondition = nullptr;
    if (pAutomation == NULL) {
        throw WinOperationException(L"FindElementByName: pAutomation is null.", PAUTOMATION_NULL);
    }
    pAutomation->CreatePropertyCondition(UIA_NamePropertyId, varName, &pCondition);

    if (pContainer) {
        pContainer->FindAll(TreeScope_Descendants, pCondition, &pFoundElements);
    } else {
        throw WinOperationException(L"FindElementByName: pContainer is null.", PCONTAINER_NULL);
    }

    VariantClear(&varName);
    if (pCondition) pCondition->Release();
    // 查找所有滚动条
    IUIAutomationElementArray* pScrolls = nullptr;
    pAutomation->CreatePropertyCondition(UIA_ControlTypePropertyId,
										 _variant_t(UIA_ScrollBarControlTypeId), &pCondition);
    pContainer->FindAll(TreeScope_Descendants, pCondition, &pScrolls);
    if (pCondition) pCondition->Release();

    int numScrolls = 0, numElements = 0;
    if (pScrolls) pScrolls->get_Length(&numScrolls);
    if (pFoundElements) pFoundElements->get_Length(&numElements);
    return ScrollForElement(pFoundElements, pScrolls, numElements, numScrolls, 0);
}

void* WinGuider::Core::WinOperation::FindControlByType(
    IUIAutomation* pAutomation, 
    IUIAutomationElement* pContainer, 
    int controlType
	) {
    if (!pAutomation) throw WinOperationException(L"FindControlByType: pAutomation is null.",
												  PAUTOMATION_NULL);
    if (!pContainer) throw WinOperationException(L"FindControlByType: pContainer is null.",
												 PCONTAINER_NULL);

    IUIAutomationTreeWalker* pWalker = nullptr;
    HRESULT hr = pAutomation->get_RawViewWalker(&pWalker);
    if (FAILED(hr) || !pWalker) {
        throw WinOperationException(L"FindControlByType: Failed to get RawViewWalker.",
									FAILED_TO_GET_RAWVIEWWALKER);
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
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationSelectionPattern),
									  &res);
		break;
	case UIA_RangeValuePatternId:
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationRangeValuePattern),
									  &res);
		break;
	case UIA_ExpandCollapsePatternId:
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationExpandCollapsePattern),
									  &res);
		break;
	case UIA_SelectionItemPatternId:
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationSelectionItemPattern),
									  &res);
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
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationTransformPattern),
									  &res);
		break;
	case UIA_LegacyIAccessiblePatternId:
		pElement->GetCurrentPatternAs(controlType,
									  __uuidof(IUIAutomationLegacyIAccessiblePattern), &res);
		break;
	case UIA_ScrollItemPatternId:
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationScrollItemPattern),
									  &res);
		break;
	case UIA_ItemContainerPatternId:
		pElement->GetCurrentPatternAs(controlType, __uuidof(IUIAutomationItemContainerPattern),
									  &res);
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

IUIAutomationElement* WinGuider::Core::WinOperation::ScrollForElement(
    IUIAutomationElementArray* pElements, 
    IUIAutomationElementArray* pScrolls, 
    int                        numElements, 
    int                        numScrolls, 
    int                        crtScroll
	) {
    if (crtScroll >= numScrolls) {
        for (int i = 0; i < numElements; i++) {
            IUIAutomationElement* pElement = nullptr;
            pElements->GetElement(i, &pElement);
            if (pElement) {
                RECT rect;
                HRESULT hr = pElement->get_CurrentBoundingRectangle(&rect);
                if (FAILED(hr)) {
                    pElement->Release();
                    continue;
                }
                if (rect.left == rect.right && rect.top == rect.bottom) {
                    pElement->Release();
                    continue; // 跳过不可见元素
                }
                pElements->Release();
                return pElement;
            }
        }
        return nullptr; // 未找到可见元素
    }

    IUIAutomationElement* pScroll = nullptr;
    pScrolls->GetElement(crtScroll, &pScroll);
    if (!pScroll) return ScrollForElement(pElements, pScrolls, numElements, numScrolls,
										  crtScroll + 1);

    RECT rect;
    HRESULT hr = pScroll->get_CurrentBoundingRectangle(&rect);
    if (FAILED(hr)) {
        pScroll->Release();
        return ScrollForElement(pElements, pScrolls, numElements, numScrolls, crtScroll + 1);
    }
    
    IUIAutomationRangeValuePattern* pRangeValue =
		(IUIAutomationRangeValuePattern*)GetControlByType(pScroll, UIA_RangeValuePatternId);
    if (!pRangeValue) {
        pScroll->Release();
        return ScrollForElement(pElements, pScrolls, numElements, numScrolls, crtScroll + 1);
    }
    // 模拟鼠标滚轮滚动
    SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
    
    double crtValue = 0, minValue = 0, maxValue = 0;
    pRangeValue->get_CurrentValue(&crtValue);
    pRangeValue->get_CurrentMinimum(&minValue);
    pRangeValue->get_CurrentMaximum(&maxValue);
    while (crtValue > minValue) {
        INPUT input = {0};
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_WHEEL;
        input.mi.mouseData = WHEEL_DELTA; // 向上滚动
        SendInput(1, &input, sizeof(INPUT));
        Sleep(20);
        pRangeValue->get_CurrentValue(&crtValue);
    }
    while (crtValue <= maxValue) {
        IUIAutomationElement* pFoundElement = ScrollForElement(pElements, pScrolls, numElements,
															   numScrolls, crtScroll + 1);
        if (pFoundElement) {
            pScroll->Release();
            return pFoundElement;
        }
        if (crtValue == maxValue) break;
        INPUT input = {0};
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_WHEEL;
        input.mi.mouseData = -WHEEL_DELTA; // 向下滚动
        SendInput(1, &input, sizeof(INPUT));
        Sleep(20); // 等待滚动完成
        pRangeValue->get_CurrentValue(&crtValue);
    }
    return nullptr;
}

std::wstring WinGuider::Core::WinOperation::GetUITreeJSON(IUIAutomation* pAutomation,
														  IUIAutomationElement* pWindow) {
    std::wstring res;
    DfsUITreeJSON(pAutomation, pWindow, res);
    return res;
}

std::vector<IUIAutomationElement*> WinGuider::Core::WinOperation::GetChildElements(
	IUIAutomation* pAutomation, IUIAutomationElement* pElement) {
    std::vector<IUIAutomationElement*> res;

    IUIAutomationTreeWalker* pWalker = nullptr;
    pAutomation->get_RawViewWalker(&pWalker);
    if (!pWalker) return res;

    IUIAutomationElement* pChild = nullptr;
    pWalker->GetFirstChildElement(pElement, &pChild);

    while (pChild) {
        res.push_back(pChild);
        IUIAutomationElement* pNextSibling = nullptr;
        pWalker->GetNextSiblingElement(pChild, &pNextSibling);
        pChild = pNextSibling;
    }
    return res;
}

std::wstring WinGuider::Core::WinOperation::ToJSONString(const wchar_t* str) {
    std::wstring jsonStr = L"";
    for (size_t i = 0; i < wcslen(str); ++i) {
        wchar_t c = str[i];
        switch (c) {
		case L'\\': jsonStr += L"\\\\"; break;
		case L'"':  jsonStr += L"\\\""; break;
		case L'\b': jsonStr += L"\\b";  break;
		case L'\f': jsonStr += L"\\f";  break;
		case L'\n': jsonStr += L"\\n";  break;
		case L'\r': jsonStr += L"\\r";  break;
		case L'\t': jsonStr += L"\\t";  break;
		default:   jsonStr += c;       break;
        }
    }
    return jsonStr;
}

void WinGuider::Core::WinOperation::DfsUITreeJSON(IUIAutomation* pAutomation,
												  IUIAutomationElement* pElement, std::wstring& json) {
    if (!pElement) return;

    // 获取元素名称
    BSTR bstrName;
    HRESULT hr = pElement->get_CurrentName(&bstrName);
    std::wstring name = L"";
    if (SUCCEEDED(hr) && bstrName) {
        name = ToJSONString(bstrName);
        SysFreeString(bstrName);
    }

    // 构建当前元素的 JSON 表示
    json += L"{\"name\":\"" + ToJSONString(name.c_str()) + L"\",\"children\":[";

    // 获取子元素并递归遍历
    std::vector<IUIAutomationElement*> pChildElements = GetChildElements(pAutomation, pElement);
    if (pChildElements.size() > 0) {
        for (size_t i = 0; i < pChildElements.size(); ++i) {
            IUIAutomationElement* pChild = pChildElements[i];
            if (pChild) {
                DfsUITreeJSON(pAutomation, pChild, json);
                pChild->Release();
                if (i < pChildElements.size() - 1) {
                    json += L","; // 添加逗号分隔符
                }
            }
        }
    }

    json += L"]}"; // 关闭当前元素的 JSON 对象
}

void WinGuider::Core::WinOperation::PrintJSON(const std::wstring json) {
    int indent = 0;
    for (size_t i = 0; i < json.length(); ++i) {
        if (json[i] == L'{') {
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "{" << std::endl;
            indent++;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else if (json[i] == L'}') {
            indent--;
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "}";
        } else if (json[i] == L',') {
            std::cout << "," << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else {
            setlocale(LC_ALL, "zh-CN.UTF-8");
            std::wcout << json[i];
        }
    }
}

std::vector<IUIAutomationElement*> WinGuider::Core::WinOperation::GetAllDescendants(
    IUIAutomation* pAutomation, IUIAutomationElement* pElement) {
    std::vector<IUIAutomationElement*> res;
    std::vector<IUIAutomationElement*> childElements = GetChildElements(pAutomation, pElement);
    for (IUIAutomationElement* child : childElements) {
        res.push_back(child);
        // 深度优先遍历 UI 树，获取所有子孙元素
        std::vector<IUIAutomationElement*> descendants = GetAllDescendants(pAutomation, child);
        res.insert(res.end(), descendants.begin(), descendants.end());
    }
    return res;
}

std::wstring WinGuider::Core::WinOperation::GetElementName(IUIAutomationElement* pElement) {
    std::wstring name = L"";
    if (!pElement) return name;
    BSTR bstrName;
    HRESULT hr = pElement->get_CurrentName(&bstrName);
    if (SUCCEEDED(hr) && bstrName) {
        name = bstrName;
        SysFreeString(bstrName);
    }
    return name;
}

void WinGuider::Core::WinOperation::WriteJSONToFile(const std::wstring json, 
													const std::string  filename) {
    freopen(filename.c_str(), "w", stdout);
    int indent = 0;
    bool inString = false;
    for (size_t i = 0; i < json.length(); ++i) {
        if (json[i] == L'"') inString = !inString; // 切换字符串状态
        if (json[i] == L'{' && !inString) {
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "{" << std::endl;
            indent++;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else if (json[i] == L'}' && !inString) {
            indent--;
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "}";
        } else if (json[i] == L',' && !inString) {
            std::cout << "," << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else {
            setlocale(LC_ALL, "zh-CN.UTF-8");
            std::wcout << json[i];
        }
    }
    fclose(stdout);
}

void WinGuider::Core::WinOperation::ClickRect(IUIAutomationElement* pWindow, RECT rect) {
    // 获取窗口句柄并置前
    HWND hwnd = nullptr;
    pWindow->get_CurrentNativeWindowHandle((UIA_HWND*)&hwnd);
    SetForegroundWindow(hwnd);
    Sleep(500);
    // 模拟点击
    SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
    INPUT input[2] = {0};
    input[0].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].type = INPUT_MOUSE;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(2, input, sizeof(INPUT));
}

WinGuider::Core::WinOperation::UITree* WinGuider::Core::WinOperation::GetUITree(
    IUIAutomation* pAutomation,
	IUIAutomationElement* pElement) {
    if (!pElement) return nullptr;
    UITree* node = new UITree();
    node->element = pElement;
    node->numElements = 1; // 包含自身

    std::vector<IUIAutomationElement*> childElements = GetChildElements(pAutomation, pElement);
    for (IUIAutomationElement* child : childElements) {
        UITree* childNode = GetUITree(pAutomation, child);
        if (childNode) {
            node->children.push_back(childNode);
            node->numElements += childNode->numElements;
        }
    }
    return node;
}

void WinGuider::Core::WinOperation::PrintSubJSON(const std::wstring json, int& indent,
                                                 bool& inString) {
    for (size_t i = 0; i < json.length(); ++i) {
        if (json[i] == L'"') inString = !inString; // 切换字符串状态
        if (json[i] == L'{' && !inString) {
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "{" << std::endl;
            indent++;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else if (json[i] == L'}' && !inString) {
            indent--;
            std::cout << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
            std::cout << "}";
        } else if (json[i] == L',' && !inString) {
            std::cout << "," << std::endl;
            for (int j = 0; j < indent * 4; j++) std::cout << " ";
        } else {
            setlocale(LC_ALL, "zh-CN.UTF-8");
            std::wcout << json[i];
        }
    }
}

std::vector<WinGuider::Core::WinOperation::UITree*> WinGuider::Core::WinOperation::GetNodeRoute(
    UITree* root, UITree* target) {
    std::vector<UITree*> route;
    if (!root || !target) return route;
    std::vector<UITree*> routeStack;
    UITree* crtNode = target;
    while (crtNode && crtNode != root) {
        routeStack.push_back(crtNode);
        crtNode = crtNode->parent;
    }
    while (!routeStack.empty()) {
        route.push_back(routeStack.back());
        routeStack.pop_back();
    }
    return route; // 未找到目标节点
}

std::wstring WinGuider::Core::WinOperation::UITreeToJSON(UITree* node) {
    if (!node) return L"";
    std::wstring json = L"{\"name\":\"" + ToJSONString(node->name.c_str()) + L"\",\"children\":[";
    for (size_t i = 0; i < node->children.size(); ++i) {
        json += UITreeToJSON(node->children[i]);
        if (i < node->children.size() - 1) json += L","; // 添加逗号分隔符
    }
    if (json.back() == L',') json.pop_back(); // 移除最后一个逗号
    json += L"]}";
    return json;
}

RECT WinGuider::Core::WinOperation::SearchForRect(UITree* root, const wchar_t* targetName) {
    if (!root) return {0, 0, 0, 0};
    for (UITree* child : root->children) {
        RECT res = SearchForRect(child, targetName);
        if (res.left != res.right && res.top != res.bottom) {
            return res; // 找到目标元素且其矩形有效
        }
    }
    if (GetElementName(root->element) == targetName) {
        RECT rect;
        HRESULT hr = root->element->get_CurrentBoundingRectangle(&rect);
        if (FAILED(hr)) return {0, 0, 0, 0};
        return rect;
    }
    return {0, 0, 0, 0}; // 未找到目标元素或矩形无效
}

std::vector<IUIAutomationElement*> WinGuider::Core::WinOperation::SearchForElementsByName(
    UITree* root, const wchar_t* targetName) {
    std::vector<IUIAutomationElement*> res;
    if (!root) return res;
    for (UITree* child : root->children) {
        std::vector<IUIAutomationElement*> childRes = SearchForElementsByName(child, targetName);
        res.insert(res.end(), childRes.begin(), childRes.end());
    }
    if (GetElementName(root->element) == targetName) {
        res.push_back(root->element);
    }
    return res;
}