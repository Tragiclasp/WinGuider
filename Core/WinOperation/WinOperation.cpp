#include "../Header/WinOperation.h"

namespace WinGuider::Core::Test {
    int WinOperationTest(int &argc, char *argv[]) {
        try {
            WinOperation::OpenSettingsResult result = WinOperation::OpenSettings();
            IUIAutomationElement* pContainer = nullptr;
            // 查找“HDR”元素
            for (int i = 0; i < 20; i++) {
                pContainer = WinOperation::FindElementByName(
                    result.pAutomation, result.pSettingsWindow, L"HDR"
                );
                if (pContainer) break;
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            
            if (!pContainer) {
                std::cout << "Element 'HDR' not found." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -2;
            }
            /*
            IUIAutomationTogglePattern* pToggle = (IUIAutomationTogglePattern*)WinOperation::FindControlByType(
                result.pAutomation, pContainer, UIA_TogglePatternId);
            if (!pToggle) {
                std::cout << "TogglePattern control not found." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -3;
            }
            // 切换夜间模式
            pToggle->Toggle();
            pToggle->Release();
            */
            RECT rect;
            HRESULT hr = pContainer->get_CurrentBoundingRectangle(&rect);
            if (FAILED(hr)) {
                std::cout << "Failed to get bounding rectangle." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -5;
            }
            std::cout << "Bounding Rectangle: (" << rect.left << ", " << rect.top << ") - ("
                      << rect.right << ", " << rect.bottom << ")" << std::endl;
            /*
            IUIAutomationInvokePattern* pButton = (IUIAutomationInvokePattern*)WinOperation::FindControlByType(
                result.pAutomation, pContainer, UIA_InvokePatternId);
            if (!pButton) {
                std::cout << "InvokePattern control not found." << std::endl;
                return -4;
            }
            pButton->Invoke();
            pButton->Release();
            */
            /*
            IUIAutomationRangeValuePattern* pRange = (IUIAutomationRangeValuePattern*)WinOperation::FindControlByType(
                result.pAutomation, pContainer, UIA_RangeValuePatternId);
            if (!pRange) {
                std::cout << "RangeValuePattern control not found." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -6;
            }
            // 设置亮度为100%
            pRange->SetValue(100.0);
            pRange->Release();
            */
            /*
            IUIAutomationExpandCollapsePattern* pExpandCollapse = (IUIAutomationExpandCollapsePattern*)WinOperation::FindControlByType(
                result.pAutomation, pContainer, UIA_ExpandCollapsePatternId);
            if (!pExpandCollapse) {
                std::cout << "ExpandCollapsePattern control not found." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -7;
            }
            // 展开该控件
            pExpandCollapse->Expand();
            pExpandCollapse->Release();

            IUIAutomationElement* pExpandedElement = WinOperation::FindElementByName(
                result.pAutomation, pContainer, L"125%"
            );
            if (!pExpandedElement) {
                std::cout << "Element '125%' not found." << std::endl;
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -8;
            }

            hr = pExpandedElement->get_CurrentBoundingRectangle(&rect);
            if (FAILED(hr)) {
                std::cout << "Failed to get bounding rectangle of '125%'." << std::endl;
                pExpandedElement->Release();
                result.pSettingsWindow->Release();
                result.pAutomation->Release();
                return -9;
            }
            std::cout << "200% Bounding Rectangle: (" << rect.left << ", " << rect.top << ") - ("
                      << rect.right << ", " << rect.bottom << ")" << std::endl;
            pExpandedElement->Release();
            */
            HWND hWnd = nullptr;
            result.pSettingsWindow->get_CurrentNativeWindowHandle((UIA_HWND*)&hWnd);
            SetForegroundWindow(hWnd);
            Sleep(500);

            SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
            INPUT input[2] = {0};
            input[0].type = INPUT_MOUSE;
            input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            input[1].type = INPUT_MOUSE;
            input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
            SendInput(2, input, sizeof(INPUT));
            
            pContainer->Release();
            result.pSettingsWindow->Release();
            result.pAutomation->Release();
        } catch (WinOperationException &e) {
            std::cerr << "WinOperationException caught: " << e.what() << " (type " << e.type << ")" << std::endl;
            return e.type;
        } catch (std::exception &e) {
            std::cerr << "Standard exception caught: " << e.what() << std::endl;
            return -1;
        }
        return 0;
    }
}
/*
int main(int argc, char *argv[]) {
    return WinGuider::Core::Test::WinOperationTest(argc, argv);
}
*/