
#include "army.hpp"
#include "battle.hpp"

#include <iostream>
#include <string>
#include <stdexcept>
#include <limits>
#include <cstdint>
#include <iomanip>

unsigned int parseNumber(const char* value, const std::string& name) {
    std::string input(value);

    if (input.empty() ||
        input.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument(name + " must be a whole number.");
    }

    unsigned long parsed = std::stoul(input);

    if (parsed > std::numeric_limits<unsigned int>::max()) {
        throw std::invalid_argument(name + " is too large.");
    }

    return static_cast<unsigned int>(parsed);
}

void printNumberArray(const std::vector<int>& values) {
    std::cout << "[";

    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) std::cout << ",";
        std::cout << values[i];
    }

    std::cout << "]";
}


// Run one normal battle and return its detailed JSON result.
int runSingleBattle(char* argv[]) {
    unsigned int attackerTroops = parseNumber(argv[1], "Attacker troops");
    unsigned int defenderTroops = parseNumber(argv[2], "Defender troops");
    unsigned int attackerDice = parseNumber(argv[3], "Attacker dice");
    unsigned int defenderDice = parseNumber(argv[4], "Defender dice");

    Army attacker(attackerTroops);
    Army defender(defenderTroops);

    Battle battle(attacker, defender, attackerDice, defenderDice);
    BattleResult result = battle.simulate();

    std::cout << "{";
    std::cout << "\"winner\":\""
              << (result.winner == BattleWinner::Attacker ? "attacker" : "defender")
              << "\",";
    std::cout << "\"attackerTroopsRemaining\":"
              << result.attackerTroopsRemaining << ",";
    std::cout << "\"defenderTroopsRemaining\":"
              << result.defenderTroopsRemaining << ",";
    std::cout << "\"rounds\":[";

    for (std::size_t i = 0; i < result.rounds.size(); ++i) {
        const BattleRound& round = result.rounds[i];

        if (i > 0) std::cout << ",";

        std::cout << "{";
        std::cout << "\"attackerRolls\":";
        printNumberArray(round.attackerRolls);
        std::cout << ",\"defenderRolls\":";
        printNumberArray(round.defenderRolls);
        std::cout << ",\"attackerLosses\":" << round.attackerLosses;
        std::cout << ",\"defenderLosses\":" << round.defenderLosses;
        std::cout << ",\"attackerTroopsRemaining\":" << round.attackerTroopsRemaining;
        std::cout << ",\"defenderTroopsRemaining\":" << round.defenderTroopsRemaining;
        std::cout << "}";
    }

    std::cout << "]}" << std::endl;

    return 0;
}


// Run the same scenario many times and calculate aggregate statistics.
int runBulkSimulation(char* argv[]) {
    unsigned int simulations = parseNumber(argv[2], "Simulation count");
    unsigned int attackerTroops = parseNumber(argv[3], "Attacker troops");
    unsigned int defenderTroops = parseNumber(argv[4], "Defender troops");
    unsigned int attackerDice = parseNumber(argv[5], "Attacker dice");
    unsigned int defenderDice = parseNumber(argv[6], "Defender dice");

    if (simulations == 0 || simulations > 1000000) {
        throw std::invalid_argument(
            "Simulation count must be between 1 and 1,000,000."
        );
    }

    if (attackerTroops < 2) {
        throw std::invalid_argument("Attacker needs at least 2 troops.");
    }

    if (defenderTroops < 1) {
        throw std::invalid_argument("Defender needs at least 1 troop.");
    }

    if (attackerDice < 1 || attackerDice > 3 ||
        defenderDice < 1 || defenderDice > 2) {
        throw std::invalid_argument("Invalid dice configuration.");
    }

    std::uint64_t attackerWins = 0;
    std::uint64_t defenderWins = 0;

    std::uint64_t totalAttackerRemaining = 0;
    std::uint64_t totalDefenderRemaining = 0;
    std::uint64_t totalRounds = 0;

    for (unsigned int i = 0; i < simulations; ++i) {
        // Create fresh armies for every simulation.
        Army attacker(attackerTroops);
        Army defender(defenderTroops);

        Battle battle(attacker, defender, attackerDice, defenderDice);

        BattleResult result = battle.simulate();

        if (result.winner == BattleWinner::Attacker) {
            ++attackerWins;
        } else {
            ++defenderWins;
        }

        totalAttackerRemaining += result.attackerTroopsRemaining;
        totalDefenderRemaining += result.defenderTroopsRemaining;
        totalRounds += result.rounds.size();
    }

    double attackerWinRate =
        100.0 * attackerWins / simulations;

    double defenderWinRate =
        100.0 * defenderWins / simulations;

    double averageAttackerRemaining =
        static_cast<double>(totalAttackerRemaining) / simulations;

    double averageDefenderRemaining =
        static_cast<double>(totalDefenderRemaining) / simulations;

    double averageRounds =
        static_cast<double>(totalRounds) / simulations;

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "{";
    std::cout << "\"simulations\":" << simulations << ",";
    std::cout << "\"scenario\":{";
    std::cout << "\"attackerTroops\":" << attackerTroops << ",";
    std::cout << "\"defenderTroops\":" << defenderTroops << ",";
    std::cout << "\"attackerDice\":" << attackerDice << ",";
    std::cout << "\"defenderDice\":" << defenderDice;
    std::cout << "},";
    std::cout << "\"attackerWins\":" << attackerWins << ",";
    std::cout << "\"defenderWins\":" << defenderWins << ",";
    std::cout << "\"attackerWinRate\":" << attackerWinRate << ",";
    std::cout << "\"defenderWinRate\":" << defenderWinRate << ",";
    std::cout << "\"averageAttackerTroopsRemaining\":"
              << averageAttackerRemaining << ",";
    std::cout << "\"averageDefenderTroopsRemaining\":"
              << averageDefenderRemaining << ",";
    std::cout << "\"averageRounds\":" << averageRounds;
    std::cout << "}" << std::endl;

    return 0;
}


int main(int argc, char* argv[]) {
    try {
        if (argc == 7 && std::string(argv[1]) == "--simulate") {
            return runBulkSimulation(argv);
        }

        if (argc == 5) {
            return runSingleBattle(argv);
        }

        throw std::invalid_argument(
            "Usage:\n"
            "  risk_roller.exe <attackerTroops> <defenderTroops> <attackerDice> <defenderDice>\n"
            "  risk_roller.exe --simulate <runs> <attackerTroops> <defenderTroops> <attackerDice> <defenderDice>"
        );
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
