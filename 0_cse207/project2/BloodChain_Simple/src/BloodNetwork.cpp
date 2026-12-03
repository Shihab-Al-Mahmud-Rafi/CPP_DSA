#include "../include/BloodNetwork.h"
#include "../include/LinkedQueue.h"
#include "../include/LinkedStack.h"
#include "../include/Sorting.h"

#include <cctype>
#include <iostream>

using namespace std;

static string toLower(const string& s) {
    string out = s;
    for (int i = 0; i < (int)out.size(); i++) {
        out[i] = (char)tolower((unsigned char)out[i]);
    }
    return out;
}

BloodNetwork::BloodNetwork() {
    nextId = 1;
}

BloodNetwork::~BloodNetwork() {
    for (int i = 0; i < (int)donors.size(); i++) {
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            ConnectionNode* temp = current;
            current = current->next;
            delete temp;
        }
        donors[i].head = nullptr;
    }
}

string BloodNetwork::normalizeBlood(const string& group) const {
    string clean;
    for (int i = 0; i < (int)group.size(); i++) {
        if (!isspace((unsigned char)group[i])) {
            clean += (char)toupper((unsigned char)group[i]);
        }
    }
    return clean;
}

bool BloodNetwork::isValidBlood(const string& group) const {
    return group == "A+" || group == "A-" ||
           group == "B+" || group == "B-" ||
           group == "AB+" || group == "AB-" ||
           group == "O+" || group == "O-";
}

bool BloodNetwork::isCompatible(const string& donorGroup, const string& neededGroup) const {
    if (donorGroup == "O-") return true;
    if (donorGroup == "O+") {
        return neededGroup == "O+" || neededGroup == "A+" ||
               neededGroup == "B+" || neededGroup == "AB+";
    }
    if (donorGroup == "A-") {
        return neededGroup == "A-" || neededGroup == "A+" ||
               neededGroup == "AB-" || neededGroup == "AB+";
    }
    if (donorGroup == "A+") {
        return neededGroup == "A+" || neededGroup == "AB+";
    }
    if (donorGroup == "B-") {
        return neededGroup == "B-" || neededGroup == "B+" ||
               neededGroup == "AB-" || neededGroup == "AB+";
    }
    if (donorGroup == "B+") {
        return neededGroup == "B+" || neededGroup == "AB+";
    }
    if (donorGroup == "AB-") {
        return neededGroup == "AB-" || neededGroup == "AB+";
    }
    if (donorGroup == "AB+") {
        return neededGroup == "AB+";
    }
    return false;
}

bool BloodNetwork::isEligibleNow(const Donor& donor) const {
    bool cooldownOk = (donor.daysSinceLastDonation < 0) ||
                      (donor.daysSinceLastDonation >= COOLDOWN_DAYS);
    return donor.isAvailable && cooldownOk;
}

int BloodNetwork::findDonorIndex(int id) const {
    int low = 0;
    int high = (int)donors.size() - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (donors[mid].id == id) {
            return mid;
        }
        if (donors[mid].id < id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

bool BloodNetwork::hasConnection(int id1, int id2) const {
    int idx = findDonorIndex(id1);
    if (idx == -1) return false;

    ConnectionNode* current = donors[idx].head;
    while (current != nullptr) {
        if (current->donorId == id2) {
            return true;
        }
        current = current->next;
    }
    return false;
}

void BloodNetwork::addOneWayConnection(int fromId, int toId) {
    int idx = findDonorIndex(fromId);
    if (idx == -1) return;

    ConnectionNode* newNode = new ConnectionNode;
    newNode->donorId = toId;
    newNode->next = donors[idx].head;
    donors[idx].head = newNode;
}

bool BloodNetwork::removeOneWayConnection(int fromId, int toId) {
    int idx = findDonorIndex(fromId);
    if (idx == -1) return false;

    ConnectionNode* current = donors[idx].head;
    ConnectionNode* prev = nullptr;

    while (current != nullptr) {
        if (current->donorId == toId) {
            if (prev == nullptr) {
                donors[idx].head = current->next;
            } else {
                prev->next = current->next;
            }
            delete current;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

void BloodNetwork::addDonor(const string& name,
                            const string& bloodGroup,
                            const string& area,
                            const string& phone,
                            int daysSinceLastDonation) {
    if (name.empty() || area.empty() || phone.empty()) {
        cout << "Name, area, and phone cannot be empty.\n";
        return;
    }
    if (daysSinceLastDonation < -1) {
        cout << "Enter -1 for never donated, or 0 or more days.\n";
        return;
    }

    string group = normalizeBlood(bloodGroup);
    if (!isValidBlood(group)) {
        cout << "Invalid blood group (use A+, A-, B+, B-, AB+, AB-, O+, O-).\n";
        return;
    }

    Donor d;
    d.id = nextId;
    d.name = name;
    d.bloodGroup = group;
    d.area = area;
    d.phone = phone;
    d.isAvailable = true;
    d.daysSinceLastDonation = daysSinceLastDonation;
    d.head = nullptr;

    donors.push_back(d);
    cout << "Registered " << d.name << " with ID " << d.id << ".\n";
    nextId++;
}

void BloodNetwork::removeDonor(int id) {
    int idx = findDonorIndex(id);
    if (idx == -1) {
        cout << "Member not found.\n";
        return;
    }

    // Free outgoing connection nodes
    ConnectionNode* current = donors[idx].head;
    while (current != nullptr) {
        ConnectionNode* temp = current;
        current = current->next;
        delete temp;
    }
    donors[idx].head = nullptr;

    // Remove incoming connection nodes from all other members
    for (int i = 0; i < (int)donors.size(); i++) {
        if (i != idx) {
            removeOneWayConnection(donors[i].id, id);
        }
    }

    string removedName = donors[idx].name;
    donors.erase(donors.begin() + idx);
    cout << "Removed " << removedName << " (ID " << id << ").\n";
}

void BloodNetwork::toggleAvailability(int id) {
    int idx = findDonorIndex(id);
    if (idx == -1) {
        cout << "Member not found.\n";
        return;
    }

    donors[idx].isAvailable = !donors[idx].isAvailable;
    cout << donors[idx].name << " is now "
         << (donors[idx].isAvailable ? "AVAILABLE" : "UNAVAILABLE") << ".\n";
}

void BloodNetwork::recordDonation(int id) {
    int idx = findDonorIndex(id);
    if (idx == -1) {
        cout << "Member not found.\n";
        return;
    }

    donors[idx].daysSinceLastDonation = 0;
    cout << "Recorded donation for " << donors[idx].name
         << ". Cooldown reset to 0/" << COOLDOWN_DAYS << " days.\n";
}

void BloodNetwork::updateDaysSinceDonation(int id, int days) {
    int idx = findDonorIndex(id);
    if (idx == -1) {
        cout << "Member not found.\n";
        return;
    }
    if (days < -1) {
        cout << "Days must be -1 or >= 0.\n";
        return;
    }

    donors[idx].daysSinceLastDonation = days;
    cout << "Updated last donation days for " << donors[idx].name << ".\n";
}

void BloodNetwork::addConnection(int id1, int id2) {
    if (findDonorIndex(id1) == -1 || findDonorIndex(id2) == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }
    if (id1 == id2) {
        cout << "Cannot connect a member to themselves.\n";
        return;
    }
    if (hasConnection(id1, id2)) {
        cout << "Already connected.\n";
        return;
    }

    addOneWayConnection(id1, id2);
    addOneWayConnection(id2, id1);
    cout << "Trusted connection added.\n";
}

void BloodNetwork::removeConnection(int id1, int id2) {
    if (findDonorIndex(id1) == -1 || findDonorIndex(id2) == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }
    if (!hasConnection(id1, id2)) {
        cout << "No connection exists between them.\n";
        return;
    }

    removeOneWayConnection(id1, id2);
    removeOneWayConnection(id2, id1);
    cout << "Trusted connection removed.\n";
}

void BloodNetwork::displayAllDonors() const {
    if (donors.empty()) {
        cout << "No members registered yet.\n";
        return;
    }

    cout << "\n--- REGISTERED MEMBERS ---\n";
    for (int i = 0; i < (int)donors.size(); i++) {
        string cooldownText = (donors[i].daysSinceLastDonation < 0)
            ? "Never"
            : (to_string(donors[i].daysSinceLastDonation) + "d ago");

        cout << "ID: " << donors[i].id
             << " | " << donors[i].name
             << " | Blood: " << donors[i].bloodGroup
             << " | Area: " << donors[i].area
             << " | Phone: " << donors[i].phone
             << " | Last: " << cooldownText
             << " | Status: " << (isEligibleNow(donors[i]) ? "ELIGIBLE" : "NOT ELIGIBLE")
             << "\n";
    }
}

void BloodNetwork::displayConnections(int id) const {
    int idx = findDonorIndex(id);
    if (idx == -1) {
        cout << "Member not found.\n";
        return;
    }

    cout << donors[idx].name << " (ID " << donors[idx].id << "): ";
    ConnectionNode* current = donors[idx].head;

    if (current == nullptr) {
        cout << "No connections\n";
        return;
    }

    while (current != nullptr) {
        int friendIdx = findDonorIndex(current->donorId);
        if (friendIdx != -1) {
            cout << donors[friendIdx].name << " (ID " << donors[friendIdx].id << ")";
            if (current->next != nullptr) {
                cout << " -> ";
            }
        }
        current = current->next;
    }
    cout << "\n";
}

void BloodNetwork::displayFullNetwork() const {
    if (donors.empty()) {
        cout << "Network is empty.\n";
        return;
    }

    cout << "\n--- FULL TRUST NETWORK ---\n";
    for (int i = 0; i < (int)donors.size(); i++) {
        displayConnections(donors[i].id);
    }
}

void BloodNetwork::findEmergencyDonors(int requesterId,
                                       const string& neededBloodGroup,
                                       const string& preferredArea) const {
    int startIdx = findDonorIndex(requesterId);
    if (startIdx == -1) {
        cout << "Requester ID not found.\n";
        return;
    }

    string targetGroup = normalizeBlood(neededBloodGroup);
    if (!isValidBlood(targetGroup)) {
        cout << "Invalid blood group.\n";
        return;
    }

    int n = (int)donors.size();
    vector<bool> visited(n, false);
    vector<int> parent(n, -1);
    vector<int> dist(n, 0);

    LinkedQueue queue;
    visited[startIdx] = true;
    queue.enqueue(startIdx);

    string areaFilter = preferredArea.empty() ? donors[startIdx].area : preferredArea;
    string areaLower = toLower(areaFilter);

    vector<EmergencyMatch> matches;

    while (!queue.isEmpty()) {
        int curr = queue.dequeue();

        if (curr != startIdx &&
            isEligibleNow(donors[curr]) &&
            isCompatible(donors[curr].bloodGroup, targetGroup)) {
            EmergencyMatch m;
            m.donorIndex = curr;
            m.distance = dist[curr];
            m.sameArea = (toLower(donors[curr].area) == areaLower);
            m.exactBlood = (donors[curr].bloodGroup == targetGroup);
            matches.push_back(m);
        }

        ConnectionNode* node = donors[curr].head;
        while (node != nullptr) {
            int nextIdx = findDonorIndex(node->donorId);
            if (nextIdx != -1 && !visited[nextIdx]) {
                visited[nextIdx] = true;
                parent[nextIdx] = curr;
                dist[nextIdx] = dist[curr] + 1;
                queue.enqueue(nextIdx);
            }
            node = node->next;
        }
    }

    if (matches.empty()) {
        cout << "No eligible reachable donors found for " << targetGroup << ".\n";
        return;
    }

    sortEmergencyMatches(matches.data(), (int)matches.size());

    cout << "\n--- EMERGENCY DONOR MATCHES (PRIORITY AREA -> SHORTEST PATH) ---\n";
    for (int i = 0; i < (int)matches.size(); i++) {
        int dIdx = matches[i].donorIndex;
        cout << i + 1 << ". " << donors[dIdx].name
             << " | Blood: " << donors[dIdx].bloodGroup
             << " | Area: " << donors[dIdx].area
             << " | Phone: " << donors[dIdx].phone
             << " | Hops: " << matches[i].distance << "\n";

        LinkedStack path;
        int trace = dIdx;
        while (trace != -1) {
            path.push(trace);
            trace = parent[trace];
        }

        cout << "   Path: ";
        while (!path.isEmpty()) {
            int pIdx = path.pop();
            cout << donors[pIdx].name;
            if (!path.isEmpty()) cout << " -> ";
        }
        cout << "\n";
    }
}

void BloodNetwork::findShortestTrustPath(int sourceId, int destinationId) const {
    int startIdx = findDonorIndex(sourceId);
    int endIdx = findDonorIndex(destinationId);

    if (startIdx == -1 || endIdx == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }

    int n = (int)donors.size();
    vector<bool> visited(n, false);
    vector<int> parent(n, -1);

    LinkedQueue queue;
    visited[startIdx] = true;
    queue.enqueue(startIdx);

    while (!queue.isEmpty()) {
        int curr = queue.dequeue();
        if (curr == endIdx) break;

        ConnectionNode* node = donors[curr].head;
        while (node != nullptr) {
            int nextIdx = findDonorIndex(node->donorId);
            if (nextIdx != -1 && !visited[nextIdx]) {
                visited[nextIdx] = true;
                parent[nextIdx] = curr;
                queue.enqueue(nextIdx);
            }
            node = node->next;
        }
    }

    if (!visited[endIdx]) {
        cout << "No connection path exists between these members.\n";
        return;
    }

    LinkedStack path;
    int trace = endIdx;
    while (trace != -1) {
        path.push(trace);
        trace = parent[trace];
    }

    cout << "Shortest path: ";
    int steps = 0;
    while (!path.isEmpty()) {
        int pIdx = path.pop();
        cout << donors[pIdx].name;
        steps++;
        if (!path.isEmpty()) cout << " -> ";
    }
    cout << "\nSteps: " << steps - 1 << "\n";
}

void BloodNetwork::findMutualContacts(int id1, int id2) const {
    int idx1 = findDonorIndex(id1);
    int idx2 = findDonorIndex(id2);

    if (idx1 == -1 || idx2 == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }

    cout << "Mutual contacts: ";
    int count = 0;
    ConnectionNode* current = donors[idx1].head;

    while (current != nullptr) {
        if (hasConnection(id2, current->donorId)) {
            int mIdx = findDonorIndex(current->donorId);
            if (mIdx != -1) {
                if (count > 0) cout << ", ";
                cout << donors[mIdx].name;
                count++;
            }
        }
        current = current->next;
    }

    if (count == 0) cout << "None";
    cout << "\nTotal mutual contacts: " << count << "\n";
}

void BloodNetwork::rankTopConnectors() const {
    if (donors.empty()) {
        cout << "Network is empty.\n";
        return;
    }

    int n = (int)donors.size();
    DonorScore* scores = new DonorScore[n];

    for (int i = 0; i < n; i++) {
        int count = 0;
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            count++;
            current = current->next;
        }
        scores[i].donorId = donors[i].id;
        scores[i].contactsCount = count;
    }

    quickSortByContacts(scores, 0, n - 1);

    cout << "\n--- TOP CONNECTORS ---\n";
    for (int i = 0; i < n; i++) {
        int idx = findDonorIndex(scores[i].donorId);
        cout << i + 1 << ". " << donors[idx].name
             << " (" << scores[i].contactsCount << " contacts)\n";
    }

    delete[] scores;
}

void BloodNetwork::displaySupplyStats() const {
    if (donors.empty()) {
        cout << "Network is empty.\n";
        return;
    }

    const string groups[8] = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
    int eligibleCount[8] = {0};
    int totalCount[8] = {0};
    int readyTotal = 0;

    for (int i = 0; i < (int)donors.size(); i++) {
        bool ready = isEligibleNow(donors[i]);
        if (ready) readyTotal++;

        for (int g = 0; g < 8; g++) {
            if (donors[i].bloodGroup == groups[g]) {
                totalCount[g]++;
                if (ready) eligibleCount[g]++;
                break;
            }
        }
    }

    cout << "\n--- BLOOD SUPPLY SUMMARY ---\n";
    cout << "Total members: " << donors.size() << " | Eligible right now: " << readyTotal << "\n";
    for (int g = 0; g < 8; g++) {
        cout << "  " << groups[g] << ": " << eligibleCount[g]
             << " eligible / " << totalCount[g] << " total\n";
    }
}

void BloodNetwork::loadDemoNetwork() {
    if (!donors.empty()) {
        cout << "Load demo network only when the network is empty.\n";
        return;
    }

    addDonor("Rafi",   "A+",  "Aftabnagar", "01711-100001", 120);
    addDonor("Sara",   "O+",  "Rampura",    "01711-100002", 105);
    addDonor("Rahim",  "B+",  "Badda",      "01711-100003", 30);
    addDonor("Karim",  "O-",  "Aftabnagar", "01711-100004", -1);
    addDonor("Tanvir", "A-",  "Dhanmondi",  "01711-100005", 95);
    addDonor("Mim",    "B-",  "Rampura",    "01711-100006", 150);

    addConnection(1, 2);
    addConnection(1, 3);
    addConnection(2, 4);
    addConnection(3, 5);
    addConnection(4, 5);
    addConnection(5, 6);

    cout << "Demo network loaded.\n";
}
