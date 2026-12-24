#include <iostream>

#include "greeting.hpp"
#include "army.hpp"
#include "battle.hpp"

int main() {
    displayGreeting();

    Army attacker(10);
    Army defender(6);

    // Attacker selects 3 dice; defender selects 2.
    Battle battle(attacker, defender, 3, 2);

    BattleResult result = battle.simulate();

    std::cout << "\n===== BATTLE REPORT =====\n";

    for (unsigned int i = 0; i < result.rounds.size(); i++) {
        const BattleRound& round = result.rounds[i];

        std::cout << "\nRound " << i + 1 << "\n";

        std::cout << "Attacker rolls: ";
        for (int die : round.attackerRolls) {
            std::cout << die << " ";
        }

        std::cout << "\nDefender rolls: ";
        for (int die : round.defenderRolls) {
            std::cout << die << " ";
        }

        std::cout << "\nAttacker losses: "
                  << round.attackerLosses;

        std::cout << "\nDefender losses: "
                  << round.defenderLosses;

        std::cout << "\nAttacker remaining: "
                  << round.attackerTroopsRemaining;

        std::cout << "\nDefender remaining: "
                  << round.defenderTroopsRemaining << "\n";
    }

    std::cout << "\n===== FINAL RESULT =====\n";

    if (result.winner == BattleWinner::Attacker) {
        std::cout << "Attacker wins!\n";
    } else {
        std::cout << "Defender wins!\n";
    }

    std::cout << "Attacker troops remaining: "
              << result.attackerTroopsRemaining << "\n";

    std::cout << "Defender troops remaining: "
              << result.defenderTroopsRemaining << "\n";

    return 0;
}