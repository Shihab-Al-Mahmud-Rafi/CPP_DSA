#include <iostream>
#include <limits>
#include <string>

#include "../include/BloodNetwork.h"

using namespace std;

void clearInputLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

 bool readIntPrompt(const string& prompt, int& outValue) {
    cout << prompt;
    if (!(cin >> outValue)) {
        cout << "Invalid number entered.\n";
        clearInputLine();
        return false;
    }
    clearInputLine();
    return true;
}

string readLinePrompt(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}

void handleRegisterDonor(BloodNetwork& network) {
    string name = readLinePrompt("Enter name: ");
    string bloodGroup = readLinePrompt("Enter blood group (e.g., A+, O-, AB+): ");
    string area = readLinePrompt("Enter Dhaka area (e.g., Aftabnagar, Rampura): ");
    string phone = readLinePrompt("Enter phone number: ");

    int daysSinceLast = -1;
    if (!readIntPrompt("Days since last donation (-1 if never donated): ", daysSinceLast)) {
        return;
    }

    network.addDonor(name, bloodGroup, area, phone, true, daysSinceLast);
}

void handleRemoveDonor(BloodNetwork& network) {
    int id = 0;
    if (readIntPrompt("Enter member ID to remove: ", id)) {
        network.removeDonor(id);
    }
}

void handleToggleAvailability(BloodNetwork& network) {
    int id = 0;
    if (readIntPrompt("Enter member ID: ", id)) {
        network.toggleAvailability(id);
    }
}

void handleRecordDonation(BloodNetwork& network) {
    int id = 0;
    if (readIntPrompt("Enter donor ID who just donated: ", id)) {
        network.recordDonation(id);
    }
}

void handleUpdateCooldown(BloodNetwork& network) {
    int id = 0, days = 0;
    if (!readIntPrompt("Enter member ID: ", id)) return;
    if (!readIntPrompt("Enter days since last donation (-1 if never donated): ", days)) return;
    network.updateDaysSinceDonation(id, days);
}

void handleTwoIdAction(BloodNetwork& network, int actionCode) {
    int id1 = 0, id2 = 0;
    if (!readIntPrompt("Enter first member ID: ", id1)) return;
    if (!readIntPrompt("Enter second member ID: ", id2)) return;

    if (actionCode == 1) network.addConnection(id1, id2);
    else if (actionCode == 2) network.removeConnection(id1, id2);
    else if (actionCode == 3) network.findShortestTrustPath(id1, id2);
    else if (actionCode == 4) network.findMutualContacts(id1, id2);
}

 void handleEmergencySearch(const BloodNetwork& network) {
    int requesterId = 0;
    if (!readIntPrompt("Enter requester's member ID: ", requesterId)) {
        return;
    }
    string neededGroup = readLinePrompt("Enter needed blood group (e.g., A+, O-): ");
    string area = readLinePrompt("Preferred Dhaka area (Enter or 'any' to prioritize requester's area): ");
    network.findEmergencyDonors(requesterId, neededGroup, area);
}

// static void handleSaveFile(const BloodNetwork& network) {
//     string filename = readLinePrompt("Enter filename to save (e.g., bloodchain_data.txt): ");
//     network.saveToFile(filename);
// }

// static void handleLoadFile(BloodNetwork& network) {
//     string filename = readLinePrompt("Enter filename to load (e.g., bloodchain_data.txt): ");
//     network.loadFromFile(filename);
// }

static void displayMenu() {
    cout << "\n====================================================\n";
    cout << "     BLOODCHAIN - TRUSTED BLOOD DONOR NETWORK       \n";
    cout << "====================================================\n";
    cout << " -- Member & Eligibility Management --\n";
    cout << "  1. Register a new donor/member\n";
    cout << "  2. Display all registered members\n";
    cout << "  3. Toggle a donor's availability\n";
    cout << "  4. Record a completed donation (start 90d cooldown)\n";
    cout << "  5. Update days since last donation\n";
    cout << "  6. Remove a member cleanly\n\n\n";
    cout << " -- Trust Network Operations --\n";
    cout << "  7. Add a trusted connection\n";
    cout << "  8. Remove a trusted connection\n";
    cout << "  9. View one member's contacts\n";
    cout << " 10. View full trust network\n\n\n";
    cout << " -- Emergency Search & Graph Analytics --\n";
    cout << " 11. EMERGENCY: Find prioritized compatible donors (BFS)\n";
    cout << " 12. Find shortest trust path between two members\n";
    cout << " 13. Find mutual trusted contacts\n";
    cout << " 14. Detect disconnected donor clusters (DFS)\n";
    cout << " 15. Rank top volunteer connectors (QuickSort)\n";
    cout << " 16. Analyze network bottlenecks & critical connectors\n";
    cout << " 17. View blood supply & readiness statistics\n\n\n";
    cout << " -- Demo & Exit --\n";
    // cout << " 18. Save network to file\n";
    // cout << " 19. Load network from file\n";
    cout << " 18. Load Dhaka demo network\n";
    cout << "  0. Exit\n";
    cout << "====================================================\n";
}

int main() {
    BloodNetwork network;
    int choice = -1;

    do {
        displayMenu();
        if (!readIntPrompt("Enter your choice: ", choice)) {
            continue;
        }

        switch (choice) {
            case 1:  handleRegisterDonor(network); break;
            case 2:  network.displayAllDonors(); break;
            case 3:  handleToggleAvailability(network); break;
            case 4:  handleRecordDonation(network); break;
            case 5:  handleUpdateCooldown(network); break;
            case 6:  handleRemoveDonor(network); break;
            case 7:  handleTwoIdAction(network, 1); break;
            case 8:  handleTwoIdAction(network, 2); break;
            case 9: {
                int id = 0;
                if (readIntPrompt("Enter member ID: ", id)) {
                    network.displayConnections(id);
                }
                break;
            }
            case 10: network.displayFullNetwork(); break;
            case 11: handleEmergencySearch(network); break;
            case 12: handleTwoIdAction(network, 3); break;
            case 13: handleTwoIdAction(network, 4); break;
            case 14: network.displayClusters(); break;
            case 15: network.rankTopConnectors(); break;
            case 16: network.analyzeNetworkBottlenecks(); break;
            case 17: network.displaySupplyStatistics(); break;
            // case 18: handleSaveFile(network); break;
            // case 19: handleLoadFile(network); break;
            case 18: network.loadDemoNetwork(); break;
            case 0:  cout << "Exiting BloodChain. Stay safe!\n"; break;
            default: cout << "Invalid choice. Please try again.\n";
        }
    } while (choice != 0);

    return 0;
}