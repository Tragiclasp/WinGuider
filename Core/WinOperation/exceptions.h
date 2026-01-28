#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
// 异常类型宏
#define COINITIALIZE_FAILED 0 // CoInitialize 失败
#define COCREATEINSTANCE_FAILED 1 // CoCreateInstance 失败
#define SETTINGS_WINDOW_NOT_FOUND 2 // 未找到设置窗口
#define PAUTOMATION_NULL          3 // IUIAutomation 指针为空
#define PCONTAINER_NULL           4 // 容器元素指针为空
#define FAILED_TO_GET_RAWVIEWWALKER 5 // 获取 RawViewWalker 失败
#define CONTAINER_NOT_FOUND         6 // 未找到指定容器
#define FAILED_TO_GET_HWND          7 // 获取窗口句柄失败
#define FAILED_TO_GET_RECT          8 // 获取控件矩形失败
#define TOGGLE_NOT_FOUND            9 // 未找到 Toggle 控件
#define FAILED_TO_GET_TOGGLE_STATE  10 // 获取 Toggle 状态失败
#define INVALID_TOGGLE_STATE        11 // 无效的 Toggle 状态参数
#define EXPCOLL_NOT_FOUND           12 // 未找到 ExpandCollapse 控件
#define INVALID_EXPCOL_STATE        13 // 无效的 ExpandCollapse 状态参数
#define FAILED_TO_GET_EXPCOL_STATE  14 // 获取 ExpandCollapse 状态失败
#define RANGEVALUE_NOT_FOUND        15 // 未找到 RangeValue 控件
#define FAILED_TO_SET_RANGEVALUE    16 // 设置 RangeValue 失败
#define CONTROL_WINDOW_NOT_FOUND    17 // 未找到控制面板窗口

#include "framework.h"

struct WinOperationException : public std::exception {
    const wchar_t* detail;
    int            type; // 取自异常类型宏

    WinOperationException(const wchar_t* detail, int type);
    const wchar_t* whatW() const;
};

#endif // EXCEPTIONS_H