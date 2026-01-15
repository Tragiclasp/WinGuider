#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
// 异常类型宏
#define COINITIALIZE_FAILED 0 // CoInitialize 失败
#define COCREATEINSTANCE_FAILED 1 // CoCreateInstance 失败
#define SETTINGS_WINDOW_NOT_FOUND 2 // 未找到设置窗口
#define PAUTOMATION_NULL          3 // IUIAutomation 指针为空
#define PCONTAINER_NULL           4 // 容器元素指针为空
#define FAILED_TO_GET_RAWVIEWWALKER 5 // 获取 RawViewWalker 失败

#include "framework.h"

struct WinOperationException : public std::exception {
    const char* detail;
    int type; // 取自异常类型宏

    WinOperationException(const char* detail, int type) : std::exception() {
        detail = detail;
        type   = type;
    }

    const char* what() const throw() {
        return detail;
    }
};

#endif // EXCEPTIONS_H