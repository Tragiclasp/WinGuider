#include "../Header/WinOperation.h"

namespace WinGuider::Core::Test {
    int WinOperationTest(int &argc, char *argv[]) {
        srand((unsigned int)time(nullptr)); // 设置随机数种子
        try {
            WinOperation::BasicCmdArg basicArg = WinOperation::OpenSettings();
            /*
            std::vector<std::wstring> route;
            std::vector<std::wstring> containerClicked;
            std::wstring json;
            int indent = 0;
            bool inString = false;
            */
            //std::wstring json = WinOperation::GetUITreeJSON(basicArg.pAutomation, basicArg.pWindow);
            /*
            WinOperation::GetCompleteUITreeJSON(basicArg.pAutomation, basicArg.pWindow, json, route,
												containerClicked, indent, inString);
                                                */
            WinOperation::UITree* root = WinOperation::BfsForUITree(basicArg.pAutomation, basicArg.pWindow);
            std::wstring json = WinOperation::UITreeToJSON(root);
            WinOperation::WriteJSONToFile(json, "ui_tree_3.json");
            // 释放资源
            if (basicArg.pAutomation) basicArg.pAutomation->Release();
            if (basicArg.pWindow) basicArg.pWindow->Release();
            if (basicArg.pContainer) basicArg.pContainer->Release();
        } catch (WinOperationException &e) {
            std::cerr << "WinOperationException caught: ";
            setlocale(LC_ALL, "zh-CN.UTF-8");
            std::wcerr << e.whatW();
            std::cerr << " (type " << e.type << ")" << std::endl;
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

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::ExecuteCommand(
	BasicCmdArg basicArg, std::vector<std::wstring> command) {
    if (command.empty()) return (BasicCmdArg){nullptr, nullptr, nullptr};
    std::wstring func = command[0];
    try {
        if (func == L"opensettings") return OpenSettings();
        if (func == L"setcontainer" && command.size() >= 2) return SetContainer(basicArg,
																				command[1].c_str());
        if (func == L"clickcontainer" && command.size() >= 2)
			return ClickContainer(basicArg, command[1].c_str());
        if (func == L"settogglestate" && command.size() >= 2)
			return SetToggleState(basicArg, command[1].c_str());
        if (func == L"setexpcolstate" && command.size() >= 2)
			return SetExpColState(basicArg, command[1].c_str());
        if (func == L"opencontrol") return OpenControl();
        if (func == L"setrangevalue" && command.size() >= 2)
			return SetRangeValue(basicArg, command[1].c_str());
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    return (BasicCmdArg){nullptr, nullptr, nullptr};
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetContainer(
	BasicCmdArg basicArg, const wchar_t* containerName) {
    IUIAutomationElement* pContainer = nullptr;
    for (int i = 0; i < 3; i++) {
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

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::ClickContainer(
	BasicCmdArg basicArg, const wchar_t* containerName) {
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
    if (FAILED(hr)) throw WinOperationException(
		L"ClickContainer: Failed to get bounding rectangle.", FAILED_TO_GET_RECT);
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

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetToggleState(
	BasicCmdArg basicArg, const wchar_t* state) {
    IUIAutomationTogglePattern* pToggle = nullptr;
    try {
        /*
        pToggle = (IUIAutomationTogglePattern*)FindControlByType(basicArg.pAutomation,
																 basicArg.pContainer,
																 UIA_TogglePatternId);
                                                                 */
        UITree* uiTree = GetUITree(basicArg.pAutomation, basicArg.pWindow);
        std::wstring containerName = GetElementName(basicArg.pContainer);
        std::vector<IUIAutomationElement*> elements = SearchForElementsByName(
            uiTree, containerName.c_str());
        for (IUIAutomationElement* element : elements) {
            pToggle = (IUIAutomationTogglePattern*)FindControlByType(basicArg.pAutomation, 
                                                                     element, UIA_TogglePatternId);
            if (pToggle) break;
        }
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    if (!pToggle) throw WinOperationException(L"SetToggleState: TogglePattern control not found.",
											  TOGGLE_NOT_FOUND);

    if (wcscmp(state, L"on") == 0) {
        ToggleState currentState;
        HRESULT hr = pToggle->get_CurrentToggleState(&currentState);
        if (FAILED(hr)) {
            pToggle->Release();
            throw WinOperationException(L"SetToggleState: Failed to get current toggle state.",
										FAILED_TO_GET_TOGGLE_STATE);
        }
        if (currentState != ToggleState_On) pToggle->Toggle();
    } else if (wcscmp(state, L"off") == 0) {
        ToggleState currentState;
        HRESULT hr = pToggle->get_CurrentToggleState(&currentState);
        if (FAILED(hr)) {
            pToggle->Release();
            throw WinOperationException(L"SetToggleState: Failed to get current toggle state.",
										FAILED_TO_GET_TOGGLE_STATE);
        }
        if (currentState != ToggleState_Off) pToggle->Toggle();
    } else {
        pToggle->Release();
        throw WinOperationException(L"SetToggleState: Invalid toggle state parameter.",
									INVALID_TOGGLE_STATE);
    }
    pToggle->Release();
    return basicArg;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetExpColState(
	BasicCmdArg basicArg, const wchar_t* state) {
    IUIAutomationExpandCollapsePattern* pExpandCollapse = nullptr;
    try {
        pExpandCollapse = (IUIAutomationExpandCollapsePattern*)FindControlByType(
			basicArg.pAutomation, basicArg.pContainer, UIA_ExpandCollapsePatternId);
    } catch (WinOperationException &e) {
        throw; // 重新抛出异常
    }
    if (!pExpandCollapse) throw WinOperationException(
		L"SetExpColState: ExpandCollapsePattern control not found.", EXPCOLL_NOT_FOUND);

    if (wcscmp(state, L"exp") == 0) {
        ExpandCollapseState currentState;
        HRESULT hr = pExpandCollapse->get_CurrentExpandCollapseState(&currentState);
        if (FAILED(hr)) {
            pExpandCollapse->Release();
            throw WinOperationException(
				L"SetExpColState: Failed to get current expand/collapse state.",
				FAILED_TO_GET_EXPCOL_STATE);
        }
        if (currentState != ExpandCollapseState_Expanded) pExpandCollapse->Expand();
    } else if (wcscmp(state, L"col") == 0) {
        ExpandCollapseState currentState;
        HRESULT hr = pExpandCollapse->get_CurrentExpandCollapseState(&currentState);
        if (FAILED(hr)) {
            pExpandCollapse->Release();
            throw WinOperationException(
				L"SetExpColState: Failed to get current expand/collapse state.",
				FAILED_TO_GET_EXPCOL_STATE);
        }
        if (currentState != ExpandCollapseState_Collapsed) pExpandCollapse->Collapse();
    } else {
        pExpandCollapse->Release();
        throw WinOperationException(L"SetExpColState: Invalid expand/collapse state parameter.",
									INVALID_EXPCOL_STATE);
    }
    pExpandCollapse->Release();
    return basicArg;
}

RECT WinGuider::Core::WinOperation::GetContainerRect(BasicCmdArg basicArg) {
    RECT rect;
    HRESULT hr = basicArg.pContainer->get_CurrentBoundingRectangle(&rect);
    if (FAILED(hr)) throw WinOperationException(
		L"GetContainerRect: Failed to get bounding rectangle.", FAILED_TO_GET_RECT);
    return rect;
}

WinGuider::Core::WinOperation::BasicCmdArg WinGuider::Core::WinOperation::SetRangeValue(
	BasicCmdArg basicArg, const wchar_t* value) {
    try {
        IUIAutomationRangeValuePattern* pRangeValue =
			(IUIAutomationRangeValuePattern*)FindControlByType(basicArg.pAutomation,
															   basicArg.pContainer,
															   UIA_RangeValuePatternId);
        if (!pRangeValue) throw WinOperationException(
			L"SetRangeValue: RangeValuePattern control not found.", RANGEVALUE_NOT_FOUND);

        double val = wcstod(value, nullptr);
        HRESULT hr = pRangeValue->SetValue(val);
        if (FAILED(hr)) {
            pRangeValue->Release();
            throw WinOperationException(L"SetRangeValue: Failed to set range value.",
										FAILED_TO_SET_RANGEVALUE);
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

void WinGuider::Core::WinOperation::GetCompleteUITreeJSON(
    IUIAutomation* pAutomation, IUIAutomationElement* pWindow, std::wstring& json,
	std::vector<std::wstring>& route, std::vector<std::wstring>& containerClicked, int& indent,
    bool& inString
	) {
    /*
    for (std::wstring step : route) {
        setlocale(LC_ALL, "zh-CN.UTF-8");
        std::wcout << step << " ";
    }
    std::wcout << std::endl;
    */
	json += L"{\"route\":\"";
	for (int i = 0; i < route.size(); ++i) {
        json += route[i];
        if (i < route.size() - 1) json += L" > ";
    }
    json += L"\"";
    json += /*L",\"current_page\":" + GetUITreeJSON(pAutomation, pWindow) + */L",\"children\":[";
    PrintSubJSON(json, indent, inString);
    json.clear();
    /*
	  std::vector<IUIAutomationElement*> descendants = GetAllDescendants(pAutomation, pWindow);
	  for (int i = 0; i < descendants.size(); i++) {
	  RECT rect = GetContainerRect((BasicCmdArg){pAutomation, pWindow, descendants[i]});
	  if (rect.left == rect.right || rect.top == rect.bottom) continue; // 跳过不可见元素
	  std::wstring containerName = GetElementName(descendants[i]);
	  setlocale(LC_ALL, "zh-CN.UTF-8");
	  std::wcout << L"Checking element: " << containerName << std::endl;
	  if (containerName.empty()) continue; // 跳过没有名称的元素
	  if (containerName == L"最小化 设置" || containerName == L"还原 设置" || 
	  containerName == L"关闭 设置") 
	  continue; // 跳过标题栏按钮
	  bool containerAlreadyClicked = false;
	  for (int j = 0; j < containerClicked.size(); ++j) {
	  if (containerClicked[j] == containerName) {
	  containerAlreadyClicked = true;
	  break;
	  }
	  }
	  if (containerAlreadyClicked) continue; // 跳过已经点击过的容器，避免死循环
	  route.push_back(containerName);
	  ClickRect(pWindow, rect);
	  if (containerName != L"返回") containerClicked.push_back(containerName);
	  GetCompleteUITreeJSON(pAutomation, pWindow, json, route, containerClicked);
	  if (!route.empty()) route.pop_back();
	  if (i < descendants.size() - 1) json += L","; // 添加逗号分隔符
	  }
    */
    /*
    UITree* uiTree = GetUITree(pAutomation, pWindow);
    std::vector<IUIAutomationElement*> elementsToClick;
    DfsToClick(pAutomation, pWindow, containerClicked, uiTree, elementsToClick);
    for (int i = 0; i < elementsToClick.size(); ++i) {
        route.push_back(GetElementName(elementsToClick[i]));
        ClickRect(pWindow, GetContainerRect((BasicCmdArg){pAutomation, pWindow, 
														  elementsToClick[i]}));
        GetCompleteUITreeJSON(pAutomation, pWindow, json, route, containerClicked);
        route.pop_back();
        if (i < elementsToClick.size() - 1) json += L","; // 添加逗号分隔符
    }
    */
    if (route.size() >= 64) { // 限制最大递归深度
        json += L"]}"; // 关闭当前页面的 JSON 对象
        PrintSubJSON(json, indent, inString);
        json.clear();
        try {
            ClickContainer((BasicCmdArg){pAutomation, pWindow, nullptr}, L"返回"); // 点击返回按钮返回上一层
        } catch (WinOperationException &e) {
            // 懒得鸟你
        }
        return; // 达到最大递归深度，返回上一层
    }
    while (1) {
        UITree* uiTree = GetUITree(pAutomation, pWindow);
        std::vector<IUIAutomationElement*> elementsToClick;
        if (!DfsToClick(pAutomation, pWindow, containerClicked, uiTree, elementsToClick)) {
            /*
            for (std::wstring step : route) {
                setlocale(LC_ALL, "zh-CN.UTF-8");
                std::wcout << step << " ";
            }
            std::wcout << std::endl;
            */
            //printf("Current page has %d elements\n", uiTree->numElements);
            break; // 没有可点击的元素了，退出循环
        }
        //printf("%d elements to click\n", (int)elementsToClick.size());
        int randIndex = rand() % elementsToClick.size(); // 随机选择一个元素点击
        std::wstring containerName = GetElementName(elementsToClick[randIndex]);
        try {
            ClickRect(pWindow, GetContainerRect((BasicCmdArg){pAutomation, pWindow, 
                                                elementsToClick[randIndex]}));
            route.push_back(containerName);
            containerClicked.push_back(containerName);
            GetCompleteUITreeJSON(pAutomation, pWindow, json, route, containerClicked, indent, inString);
            json += L","; // 添加逗号分隔符
            route.pop_back();
        } catch (...) {
            containerClicked.push_back(containerName); // 即使点击失败了也记录下来，避免死循环
        }
    }
    if (!json.empty() && json.back() == L',') json.pop_back(); // 移除最后一个逗号
    json += L"]}"; // 关闭当前页面的 JSON 对象
    PrintSubJSON(json, indent, inString);
    json.clear();
    try {
        ClickContainer((BasicCmdArg){pAutomation, pWindow, nullptr}, L"返回"); // 点击返回按钮返回上一层
    } catch (WinOperationException &e) {
        // 懒得鸟你
    }
}

bool WinGuider::Core::WinOperation::DfsToClick(IUIAutomation* pAutomation, 
											   IUIAutomationElement* pWindow, 
											   std::vector<std::wstring>& containerClicked, 
											   UITree*                    crtNode,
                                               std::vector<IUIAutomationElement*>& elementsToClick
    ) {
    if (!crtNode || !crtNode->element) return false;
    bool clicked = false;
    for (UITree* child : crtNode->children) {
        if (DfsToClick(pAutomation, pWindow, containerClicked, child, elementsToClick)) {
			clicked = true;
            //break;
        }
    }
    if (!clicked) {
        RECT rect = {0, 0, 0, 0};
        try {
            rect = GetContainerRect((BasicCmdArg){pAutomation, pWindow, crtNode->element});
        } catch (...) {
            return clicked;
        }
        if (rect.left == rect.right || rect.top == rect.bottom) return clicked; // 跳过不可见元素
        std::wstring containerName = GetElementName(crtNode->element);
        if (containerName.empty()) return clicked; // 跳过没有名称的元素
        if (containerName == L"最小化 设置" || containerName == L"还原 设置" || 
            containerName == L"关闭 设置" || containerName == L"返回" || 
            containerName == L"最大化 设置") 
            return clicked; // 跳过标题栏按钮
        /*
        void* pControl = GetControlByType(crtNode->element, UIA_InvokePatternId);
        if (!pControl) return clicked; // 不是可点击的控件，跳过
        */
        bool containerAlreadyClicked = false;
        for (int j = 0; j < containerClicked.size(); ++j) {
            if (containerClicked[j] == containerName) {
                containerAlreadyClicked = true;
                break;
            }
        }
        if (containerAlreadyClicked) return clicked; // 跳过已经点击过的容器，避免死循环
        elementsToClick.push_back(crtNode->element);
        ///* if (containerName != L"返回") */containerClicked.push_back(containerName);
        clicked = true;
    }
    return clicked;
}

WinGuider::Core::WinOperation::UITree* WinGuider::Core::WinOperation::BfsForUITree(
    IUIAutomation* pAutomation, IUIAutomationElement* pWindow
) {
    if (!pWindow) return nullptr;
    std::vector<std::wstring> containerClicked; // 记录已经访问过的容器，避免死循环
    std::queue<UITree*> nodeQueue; // BFS 队列
    UITree* root = new UITree();
    root->element = pWindow;
    root->name = GetElementName(pWindow);
    nodeQueue.push(root);
    containerClicked.push_back(GetElementName(pWindow)); // 将根结点所在页面加入已访问列表，避免死循环
    int depth = 3;
    while (depth--) {
        std::vector<UITree*> newNodes; // 存储新一层的节点
        while (!nodeQueue.empty()) {
            UITree* crtNode = nodeQueue.front();
            nodeQueue.pop();
            if (!crtNode || !crtNode->element) continue;
            // 获取当前结点的路径，并点击相应次数”返回“按钮回到根结点所在页面
            std::vector<UITree*> nodeRoute = GetNodeRoute(root, crtNode);
            for (int i = 0; i < nodeRoute.size(); i++) {
                try {
                    ClickContainer((BasicCmdArg){pAutomation, pWindow, nodeRoute[i]->element}, 
                                   L"返回"); // 点击返回按钮返回上一层
                    Sleep(1000); // 等待页面加载
                } catch (...) {
                    // 懒得鸟你
                }
            }
            // 按照路径依次点击进入当前结点所在页面
            bool reached = true;
            for (int i = 0; i < nodeRoute.size(); i++) {
                /*
                ClickRect(pWindow, GetContainerRect((BasicCmdArg){pAutomation, pWindow, 
                                                                  nodeRoute[i]->element}));
                                                                  */
                /*
                try {
                    ClickContainer((BasicCmdArg){pAutomation, pWindow, nodeRoute[i]->element}, 
                               nodeRoute[i]->name.c_str());
                } catch (WinOperationException &e) {
                    reached = false;
                    break;
                }
                    */
                UITree* pageUITree = GetUITree(pAutomation, pWindow);
                RECT targetRect = SearchForRect(pageUITree, nodeRoute[i]->name.c_str());
                if (targetRect.left == targetRect.right || targetRect.top == targetRect.bottom) {
                    reached = false;
                    break; // 没有找到目标元素，无法进入下一层，跳过
                }
                ClickRect(pWindow, targetRect);
                Sleep(1000); // 等待页面加载
            }
            if (!reached) continue; // 没有成功进入当前结点所在页面，跳过

            std::vector<IUIAutomationElement*> elementsToClick;
            UITree* pageUITree = GetUITree(pAutomation, pWindow);
            DfsToClick(pAutomation, pWindow, containerClicked, pageUITree, elementsToClick);
            for (IUIAutomationElement* child : elementsToClick) {
                RECT rect = {0, 0, 0, 0};
                try {
                    rect = GetContainerRect((BasicCmdArg){pAutomation, pWindow, child});
                } catch (...) {
                    continue;
                }
                if (rect.left == rect.right || rect.top == rect.bottom) continue; // 跳过不可见元素
                std::wstring containerName = GetElementName(child);
                if (containerName.empty()) continue; // 跳过没有名称的元素
                if (containerName == L"最小化 设置" || containerName == L"还原 设置" ||
                    containerName == L"关闭 设置" || containerName == L"返回" || 
                    containerName == L"最大化 设置") 
                    continue; // 跳过标题栏按钮和返回按钮
                bool containerAlreadyClicked = false;
                for (int j = 0; j < containerClicked.size(); ++j) {
                    if (containerClicked[j] == containerName) {
                        containerAlreadyClicked = true;
                        break;
                    }
                }
                if (containerAlreadyClicked) continue; // 跳过已经访问过的容器，避免死循环
                UITree* childNode = new UITree();
                childNode->element = child;
                childNode->name = containerName;
                crtNode->children.push_back(childNode);
                childNode->parent = crtNode; // 设置父结点指针
                newNodes.push_back(childNode);
            }
            for (IUIAutomationElement* child : elementsToClick) {
                std::wstring containerName = GetElementName(child);
                // 将当前结点所在页面的容器加入已访问列表，避免死循环
                if (!containerName.empty() && containerName != L"最小化 设置" && 
                    containerName != L"还原 设置" && containerName != L"关闭 设置" && 
                    containerName != L"返回" && containerName != L"最大化 设置") {
                    containerClicked.push_back(containerName);
                }
            }
        }
        for (UITree* node : newNodes) nodeQueue.push(node); // 将新一层的节点加入 BFS 队列
    }
    return root;
}