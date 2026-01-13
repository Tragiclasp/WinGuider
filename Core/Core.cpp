
#include "Core.h"

namespace WinGuider::Core {

}

namespace WinGuider::Core::Test {
    int CoreTest(int &argc, char *argv[]) {
        return 0;
    }
}

int main(int argc, char *argv[]) {
    return WinGuider::Core::Test::CoreTest(argc, argv);
}