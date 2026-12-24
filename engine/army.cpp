#include "army.hpp"
#include <stdexcept>

Army::Army(unsigned int troops) : troopCount(troops) {
    if (troops == 0) {
        throw std::invalid_argument(
            "An army must start with at least one troop."
        );
    }
}

unsigned int Army::getTroopCount() const {
    return troopCount;
}

bool Army::subtractTroops(
    unsigned int losses,
    unsigned int minimumRemaining
) {
    if (losses > troopCount) {
        return false;
    }

    if (troopCount - losses < minimumRemaining) {
        return false;
    }

    troopCount -= losses;
    return true;
}