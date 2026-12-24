#include <iostream>
#include "greeting.hpp"
#include "army.hpp"

int main() {
    displayGreeting();

	Army a1 = Army(5);
	bool success = a1.subtractTroops(2);
	if(success){
		std::cout << "Successfully removed 2 troops from 5 troop army.\n";
	} else {
		std::cout << "Failed to remove 2 troops from 5 troop army.\n";
	}

	if (a1.getTroopCount() == 3) {
		std::cout << "TEST PASSED\n";
	} else {
		std::cout << "TEST FAILED\n";
	}

    return 0;
}
