#include <iostream>
#include <vector>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

#include "../engine/army.hpp"
#include "../engine/battle.hpp"

// --------------------------------------------------
// Simple test framework
// --------------------------------------------------

int testsPassed = 0;
int testsFailed = 0;

#define CHECK(condition)                                      \
    do {                                                      \
        if (!(condition)) {                                   \
            throw std::runtime_error(                         \
                "Check failed: " #condition                  \
            );                                                \
        }                                                     \
    } while (false)

template <typename Exception, typename Function>
void expectThrows(Function function) {
    try {
        function();
    } catch (const Exception&) {
        return;
    }

    throw std::runtime_error("Expected exception was not thrown.");
}

void runTest(const std::string& name, std::function<void()> test) {
    try {
        test();
        std::cout << "[PASS] " << name << "\n";
        testsPassed++;
    } catch (const std::exception& error) {
        std::cout << "[FAIL] " << name
                  << " - " << error.what() << "\n";
        testsFailed++;
    }
}

// --------------------------------------------------
// Deterministic dice helper
// --------------------------------------------------

std::function<int()> makeDiceRoller(std::vector<int> rolls) {
    return [rolls = std::move(rolls), index = std::size_t{0}]() mutable {
        return rolls.at(index++);
    };
}

// --------------------------------------------------
// Army tests
// --------------------------------------------------

void testArmyStartsWithCorrectTroops() {
    Army army(5);

    CHECK(army.getTroopCount() == 5);
}

void testArmyRejectsZeroTroops() {
    expectThrows<std::invalid_argument>([] {
        Army army(0);
    });
}

void testArmySuccessfullyRemovesTroops() {
    Army army(5);

    bool success = army.subtractTroops(2, 1);

    CHECK(success == true);
    CHECK(army.getTroopCount() == 3);
}

void testArmyCannotLoseFinalRequiredTroop() {
    Army army(5);

    bool success = army.subtractTroops(5, 1);

    CHECK(success == false);
    CHECK(army.getTroopCount() == 5);
}

void testArmyCanBeCompletelyEliminated() {
    Army army(1);

    bool success = army.subtractTroops(1, 0);

    CHECK(success == true);
    CHECK(army.getTroopCount() == 0);
}

void testArmyRejectsLossesGreaterThanTroops() {
    Army army(3);

    bool success = army.subtractTroops(4, 0);

    CHECK(success == false);
    CHECK(army.getTroopCount() == 3);
}

// --------------------------------------------------
// Battle tests
// --------------------------------------------------

void testAttackerWinsBattle() {
    Army attacker(2);
    Army defender(1);

    Battle battle(
        attacker,
        defender,
        1,
        1,
        makeDiceRoller({6, 3})
    );

    BattleResult result = battle.simulate();

    CHECK(result.winner == BattleWinner::Attacker);
    CHECK(result.attackerTroopsRemaining == 2);
    CHECK(result.defenderTroopsRemaining == 0);
    CHECK(result.rounds.size() == 1);
}

void testDefenderWinsOnTie() {
    Army attacker(2);
    Army defender(2);

    Battle battle(
        attacker,
        defender,
        1,
        1,
        makeDiceRoller({4, 4})
    );

    BattleResult result = battle.simulate();

    CHECK(result.winner == BattleWinner::Defender);
    CHECK(result.attackerTroopsRemaining == 1);
    CHECK(result.defenderTroopsRemaining == 2);
}

void testTwoDiceComparisonsAndSorting() {
    Army attacker(3);
    Army defender(2);

    Battle battle(
        attacker,
        defender,
        2,
        2,
        makeDiceRoller({
            2, 6, 3, 5,  // First round
            1, 6         // Second round
        })
    );

    BattleResult result = battle.simulate();

    CHECK(result.rounds.size() == 2);

    // First round: dice should be sorted descending.
    CHECK(result.rounds[0].attackerRolls[0] == 6);
    CHECK(result.rounds[0].attackerRolls[1] == 2);

    CHECK(result.rounds[0].defenderRolls[0] == 5);
    CHECK(result.rounds[0].defenderRolls[1] == 3);

    // Each side loses one troop in the first round.
    CHECK(result.rounds[0].attackerLosses == 1);
    CHECK(result.rounds[0].defenderLosses == 1);

    // Second round: defender wins.
    CHECK(result.winner == BattleWinner::Defender);
    CHECK(result.attackerTroopsRemaining == 1);
    CHECK(result.defenderTroopsRemaining == 1);
}

void testAttackerCannotFightWithOneTroop() {
    Army attacker(1);
    Army defender(3);

    Battle battle(
        attacker,
        defender,
        3,
        2,
        makeDiceRoller({})
    );

    BattleResult result = battle.simulate();

    CHECK(result.winner == BattleWinner::Defender);
    CHECK(result.rounds.empty());
    CHECK(result.attackerTroopsRemaining == 1);
    CHECK(result.defenderTroopsRemaining == 3);
}

void testDiceRollerRejectsInvalidDice() {
    Army attacker(2);
    Army defender(1);

    Battle battle(
        attacker,
        defender,
        1,
        1,
        makeDiceRoller({7})
    );

    expectThrows<std::runtime_error>([&] {
        battle.simulate();
    });
}

void testBattleRejectsInvalidDiceConfiguration() {
    Army attacker(5);
    Army defender(5);

    expectThrows<std::invalid_argument>([&] {
        Battle battle(attacker, defender, 0, 1);
    });
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    std::cout << "\n===== RISK ROLLER TEST SUITE =====\n\n";

    runTest("Army starts with correct troops",
            testArmyStartsWithCorrectTroops);

    runTest("Army rejects zero troops",
            testArmyRejectsZeroTroops);

    runTest("Army successfully removes troops",
            testArmySuccessfullyRemovesTroops);

    runTest("Army cannot lose final required troop",
            testArmyCannotLoseFinalRequiredTroop);

    runTest("Army can be completely eliminated",
            testArmyCanBeCompletelyEliminated);

    runTest("Army rejects excessive losses",
            testArmyRejectsLossesGreaterThanTroops);

    runTest("Attacker wins battle",
            testAttackerWinsBattle);

    runTest("Defender wins on ties",
            testDefenderWinsOnTie);

    runTest("Two dice comparisons and sorting",
            testTwoDiceComparisonsAndSorting);

    runTest("Attacker cannot fight with one troop",
            testAttackerCannotFightWithOneTroop);

    runTest("Dice roller rejects invalid dice",
            testDiceRollerRejectsInvalidDice);

    runTest("Battle rejects invalid dice configuration",
            testBattleRejectsInvalidDiceConfiguration);

    std::cout << "\n===== TEST SUMMARY =====\n";
    std::cout << "Passed: " << testsPassed << "\n";
    std::cout << "Failed: " << testsFailed << "\n";

    return testsFailed == 0 ? 0 : 1;
}