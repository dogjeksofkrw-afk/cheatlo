#include "misc.hpp"

#include "invisible.hpp"
#include "norecoil.hpp"

namespace func::misc {

    void update() {
        invisible::run();
        norecoil::run();

    }

}