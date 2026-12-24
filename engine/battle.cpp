#include "battle.hpp"

#include <algorithm>
#include <random>
#include <stdexcept>

namespace {
    std::mt19937& randomEngine() {
        static std::mt19937 engine{std::random_device{}()};
        return engine;
    }
}

Battle::Battle(
    Army& attackingArmy,
    Army& defendingArmy,
    unsigned int attackingDice,
    unsigned int defendingDice,
    std::function<int()> customDiceRoller
)
    : attacker(attackingArmy),
      defender(defendingArmy),
      attackerDice(attackingDice),
      defenderDice(defendingDice),
      diceRoller(customDiceRoller)
{
    if (attackingDice < 1 || attackingDice > 3) {
        throw std::invalid_argument(
            "Attacker must select between 1 and 3 dice."
        );
    }

    if (defendingDice < 1 || defendingDice > 2) {
        throw std::invalid_argument(
            "Defender must select between 1 and 2 dice."
        );
    }
}

int Battle::rollDie() {
    int result;

    if (diceRoller) {
        result = diceRoller();
    } else {
        std::uniform_int_distribution<int> distribution(1, 6);
        result = distribution(randomEngine());
    }

    if (result < 1 || result > 6) {
        throw std::runtime_error(
            "Dice roller returned an invalid value."
        );
    }

    return result;
}

BattleResult Battle::simulate() {
    std::vector<BattleRound> rounds;

    while (
        attacker.getTroopCount() > 1 &&
        defender.getTroopCount() > 0
    ) {
        BattleRound currentRound{};

        // Determine how many dice each side can legally roll.
        unsigned int maxAttackerDice = std::min(
            attackerDice,
            std::min(3u, attacker.getTroopCount() - 1)
        );

        unsigned int maxDefenderDice = std::min(
            defenderDice,
            std::min(2u, defender.getTroopCount())
        );

        // Roll attacker dice.
        for (unsigned int i = 0; i < maxAttackerDice; i++) {
            currentRound.attackerRolls.push_back(rollDie());
        }

        // Roll defender dice.
        for (unsigned int i = 0; i < maxDefenderDice; i++) {
            currentRound.defenderRolls.push_back(rollDie());
        }

        // Sort both sets of dice from highest to lowest.
        std::sort(
            currentRound.attackerRolls.begin(),
            currentRound.attackerRolls.end(),
            std::greater<int>()
        );

        std::sort(
            currentRound.defenderRolls.begin(),
            currentRound.defenderRolls.end(),
            std::greater<int>()
        );

        // Compare the highest dice, then second-highest if applicable.
        unsigned int comparisons = std::min(
            currentRound.attackerRolls.size(),
            currentRound.defenderRolls.size()
        );

        for (unsigned int i = 0; i < comparisons; i++) {
            if (
                currentRound.attackerRolls[i] >
                currentRound.defenderRolls[i]
            ) {
                currentRound.defenderLosses++;
            } else {
                // Defender wins ties.
                currentRound.attackerLosses++;
            }
        }

        // Apply losses to the original Army objects.
        attacker.subtractTroops(
            currentRound.attackerLosses,
            1
        );

        defender.subtractTroops(
            currentRound.defenderLosses,
            0
        );

        currentRound.attackerTroopsRemaining =
            attacker.getTroopCount();

        currentRound.defenderTroopsRemaining =
            defender.getTroopCount();

        rounds.push_back(currentRound);
    }

    BattleWinner winner =
        defender.getTroopCount() == 0
            ? BattleWinner::Attacker
            : BattleWinner::Defender;

    return {
        winner,
        attacker.getTroopCount(),
        defender.getTroopCount(),
        rounds
    };
}