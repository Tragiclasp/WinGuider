#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
// 异常类型宏
#define COINITIALIZE_FAILED 0 // CoInitialize 失败
#define COCREATEINSTANCE_FAILED 1 // CoCreateInstance 失败
#define SETTINGS_WINDOW_NOT_FOUND 2 // 未找到设置窗口

#include "framework.h"

struct WinOperationException : public std::exception {
    const char* detail_;
    int type_; // 取自异常类型宏

    WinOperationException(const char* detail, int type) : std::exception() {
        detail_ = detail;
        type_   = type;
    }

    const char* what() const throw() {
        return detail_;
    }
};

#endif // EXCEPTIONS_H