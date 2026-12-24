#include "piyon/core/attacks.hpp"
#include "piyon/core/position.hpp"
#include "piyon/utils/threading.hpp"

using namespace piyon;

int main(int argc, char* argv[])
{
    thread_pool pool{8};
    attacks::init();

    position pos{"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"};

    return 0;
}
