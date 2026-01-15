#include "WinOperation.h"

namespace WinGuider::Core::Test {
    int WinOperationTest(int &argc, char *argv[]) {
        try {
            WinOperation::OpenSettings();
        } catch (WinOperationException &e) {
            std::cerr << "WinOperationException caught: " << e.what() << " (type " << e.type_ << ")" << std::endl;
            return e.type_;
        } catch (std::exception &e) {
            std::cerr << "Standard exception caught: " << e.what() << std::endl;
            return -1;
        }
        return 0;
    }
}

int main(int argc, char *argv[]) {
    return WinGuider::Core::Test::WinOperationTest(argc, argv);
}