#pragma once

#pragma once

class Army {
    private:
        unsigned int troopCount;

    public:
        Army(unsigned int troops);

        unsigned int getTroopCount() const;

        bool subtractTroops(unsigned int losses);
};