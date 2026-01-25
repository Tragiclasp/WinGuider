#include "exceptions.h"

WinOperationException::WinOperationException(const wchar_t* detail, int type) : std::exception() {
    this->detail = detail;
    this->type   = type;
}

const wchar_t* WinOperationException::whatW() const {
    return detail;
}