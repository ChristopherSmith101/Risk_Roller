#pragma once

class Army {
private:
    unsigned int troopCount;

public:
    explicit Army(unsigned int troops);

    unsigned int getTroopCount() const;

    bool subtractTroops(
        unsigned int losses,
        unsigned int minimumRemaining
    );
};