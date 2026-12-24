#include "army.hpp"

Army::Army(unsigned int troops) {
    troopCount = troops;
}

unsigned int Army::getTroopCount() const {
    return troopCount;
}

bool Army::subtractTroops(unsigned int losses) {
    if (losses < getTroopCount()) {
        troopCount -= losses;
        return true;
    } else {
        return false;
    }
}