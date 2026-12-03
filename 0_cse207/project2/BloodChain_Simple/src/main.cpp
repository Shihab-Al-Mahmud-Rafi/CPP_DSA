#include <iostream>
#include <string>
#include "../include/BloodNetwork.h"

using namespace std;

static void showMenu() {
    cout << "\n========================================\n";
    cout << "       BLOODCHAIN - DONOR NETWORK       \n";
    cout << "========================================\n";
    cout << " 1. Register donor\n";
    cout << " 2. Display all donors\n";
    cout << " 3. Toggle availability\n";
    cout << " 4. Record donation (reset cooldown)\n";
    cout << " 5. Update days since last donation\n";
    cout << " 6. Remove donor\n";
    cout << " 7. Add trusted connection\n";
    cout << " 8. Remove trusted connection\n";
    cout << " 9. View one member's contacts\n";
    cout << "10. View full network\n";
    cout << "11. Emergency donor search\n";
    cout << "12. Shortest trust path\n";
    cout << "13. Mutual contacts\n";
    cout << "14. Rank top connectors\n";
    cout << "15. Blood supply statistics\n";
    cout << "16. Load Dhaka demo network\n";
    cout << " 0. Exit\n";
    cout << "========================================\n";
    cout << "Enter choice: ";
}

int main() {
    BloodNetwork network;
    int choice = -1;

    do {
        showMenu();
        if (!(cin >> choice)) {
            cout << "Please enter a valid number.\n";
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }

        switch (choice) {
            case 1: {
                string name, blood, area, phone;
                int days;
                cin.ignore(10000, '\n');
                cout << "Name: ";
                getline(cin, name);
                cout << "Blood group (A+, O-, etc.): ";
                getline(cin, blood);
                cout << "Area (e.g., Aftabnagar, Rampura): ";
                getline(cin, area);
                cout << "Phone: ";
                getline(cin, phone);
                cout << "Days since last donation (-1 if never): ";
                cin >> days;
                network.addDonor(name, blood, area, phone, days);
                break;
            }
            case 2:
                network.displayAllDonors();
                break;
            case 3: {
                int id;
                cout << "Enter member ID: ";
                cin >> id;
                network.toggleAvailability(id);
                break;
            }
            case 4: {
                int id;
                cout << "Enter donor ID: ";
                cin >> id;
                network.recordDonation(id);
                break;
            }
            case 5: {
                int id, days;
                cout << "Enter member ID: ";
                cin >> id;
                cout << "Days since last donation (-1 if never): ";
                cin >> days;
                network.updateDaysSinceDonation(id, days);
                break;
            }
            case 6: {
                int id;
                cout << "Enter member ID to remove: ";
                cin >> id;
                network.removeDonor(id);
                break;
            }
            case 7: {
                int id1, id2;
                cout << "First member ID: ";
                cin >> id1;
                cout << "Second member ID: ";
                cin >> id2;
                network.addConnection(id1, id2);
                break;
            }
            case 8: {
                int id1, id2;
                cout << "First member ID: ";
                cin >> id1;
                cout << "Second member ID: ";
                cin >> id2;
                network.removeConnection(id1, id2);
                break;
            }
            case 9: {
                int id;
                cout << "Enter member ID: ";
                cin >> id;
                network.displayConnections(id);
                break;
            }
            case 10:
                network.displayFullNetwork();
                break;
            case 11: {
                int reqId;
                string blood, area;
                cout << "Requester ID: ";
                cin >> reqId;
                cin.ignore(10000, '\n');
                cout << "Needed blood group: ";
                getline(cin, blood);
                cout << "Preferred area (Enter to use requester's area): ";
                getline(cin, area);
                network.findEmergencyDonors(reqId, blood, area);
                break;
            }
            case 12: {
                int sId, dId;
                cout << "Start member ID: ";
                cin >> sId;
                cout << "Target member ID: ";
                cin >> dId;
                network.findShortestTrustPath(sId, dId);
                break;
            }
            case 13: {
                int id1, id2;
                cout << "First member ID: ";
                cin >> id1;
                cout << "Second member ID: ";
                cin >> id2;
                network.findMutualContacts(id1, id2);
                break;
            }
            case 14:
                network.rankTopConnectors();
                break;
            case 15:
                network.displaySupplyStats();
                break;
            case 16:
                network.loadDemoNetwork();
                break;
            case 0:
                cout << "Exiting BloodChain.\n";
                break;
            default:
                cout << "Invalid choice.\n";
        }
    } while (choice != 0);

    return 0;
}
