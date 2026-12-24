#pragma once

#include "army.hpp"

#include <functional>
#include <vector>

enum class BattleWinner {
    Attacker,
    Defender
};

struct BattleRound {
    std::vector<int> attackerRolls;
    std::vector<int> defenderRolls;

    unsigned int attackerLosses;
    unsigned int defenderLosses;

    unsigned int attackerTroopsRemaining;
    unsigned int defenderTroopsRemaining;
};

struct BattleResult {
    BattleWinner winner;

    unsigned int attackerTroopsRemaining;
    unsigned int defenderTroopsRemaining;

    std::vector<BattleRound> rounds;
};

class Battle {
private:
    Army& attacker;
    Army& defender;

    unsigned int attackerDice;
    unsigned int defenderDice;

    // Allows us to inject predetermined dice rolls during testing.
    std::function<int()> diceRoller;

    // Used for normal, random dice rolls.
    int rollDie();

public:
    Battle(
        Army& attackingArmy,
        Army& defendingArmy,
        unsigned int attackingDice,
        unsigned int defendingDice,
        std::function<int()> customDiceRoller = nullptr
    );

    BattleResult simulate();
};