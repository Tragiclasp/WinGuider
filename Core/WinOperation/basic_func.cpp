#include "basic_func.h"

WinGuider::Core::WinOperation::OpenSettingsResult WinGuider::Core::WinOperation::OpenSettings() {
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        std::string exception_detail = "CoInitialize 失败: ";
        exception_detail.append(std::to_string(hr));
        throw WinOperationException(exception_detail.c_str(), COINITIALIZE_FAILED);
    }

    IUIAutomation* pAutomation = nullptr;
    // 使用 CUIAutomation8（Windows 11 推荐）
    hr = CoCreateInstance(__uuidof(CUIAutomation8), NULL, CLSCTX_INPROC_SERVER,
        __uuidof(IUIAutomation), (void**)&pAutomation);
    if (FAILED(hr) || !pAutomation) {
        CoUninitialize();
        std::string exception_detail = "CoCreateInstance 失败: ";
        exception_detail.append(std::to_string(hr));
        throw WinOperationException(exception_detail.c_str(), COCREATEINSTANCE_FAILED);
    }

    // 打开显示设置页面
    ShellExecuteA(NULL, "open", "ms-settings:home", NULL, NULL, SW_SHOWNORMAL);

    // 等待“设置”窗口出现（循环查找，最多10秒）
    IUIAutomationElement* pSettingsWindow = nullptr;
    bool found = false;
    for (int i = 0; i < 20; ++i) {  // 每0.5秒查一次
        VARIANT varName;
        VariantInit(&varName);
        varName.vt = VT_BSTR;
        varName.bstrVal = SysAllocString(L"设置");

        IUIAutomationCondition* pCondition = nullptr;
        pAutomation->CreatePropertyCondition(UIA_NamePropertyId, varName, &pCondition);

        IUIAutomationElement* pRoot = nullptr;
        pAutomation->GetRootElement(&pRoot);
        if (pRoot) {
            pRoot->FindFirst(TreeScope_Children, pCondition, &pSettingsWindow);
            pRoot->Release();
        }

        VariantClear(&varName);
        if (pCondition) pCondition->Release();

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