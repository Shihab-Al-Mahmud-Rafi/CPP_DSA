#include "../include/BloodNetwork.h"
#include "../include/LinkedQueue.h"
#include "../include/LinkedStack.h"
#include "../include/Sorting.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

static string trimWhitespace(const string& text) {
    int start = 0;
    int end = (int)text.size() - 1;

    while (start <= end && isspace((unsigned char)text[start])) {
        start++;
    }
    while (end >= start && isspace((unsigned char)text[end])) {
        end--;
    }

    if (start > end) {
        return "";
    }
    return text.substr(start, end - start + 1);
}

static string toLowerCase(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.size(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

static vector<string> splitByPipe(const string& line) {
    vector<string> parts;
    string current;
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == '|') {
            parts.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    parts.push_back(current);
    return parts;
}

static string formatLastDonation(int daysSinceLastDonation) {
    if (daysSinceLastDonation < 0) {
        return "Never";
    }
    return to_string(daysSinceLastDonation) + "d ago";
}

static string formatEligibilityStatus(const Donor& donor) {
    if (!donor.isAvailable) {
        return "UNAVAILABLE";
    }
    if (!BloodNetwork::isCooldownCleared(donor.daysSinceLastDonation)) {
        int remaining = BloodNetwork::getCooldownDaysRemaining(donor.daysSinceLastDonation);
        return "COOLDOWN (" + to_string(remaining) + "d left)";
    }
    return "READY";
}

BloodNetwork::BloodNetwork() {
    nextId = 1;
}

BloodNetwork::~BloodNetwork() {
    clearNetwork();
}

void BloodNetwork::clearNetwork() {
    for (int i = 0; i < (int)donors.size(); i++) {
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            ConnectionNode* temp = current;
            current = current->next;
            delete temp;
        }
        donors[i].head = nullptr;
    }
    donors.clear();
    nextId = 1;
}

bool BloodNetwork::isEmpty() const {
    return donors.empty();
}

string BloodNetwork::sanitizeField(const string& text) {
    string cleaned = trimWhitespace(text);
    for (int i = 0; i < (int)cleaned.size(); i++) {
        if (cleaned[i] == '|') {
            cleaned[i] = '/';
        } else if (cleaned[i] == '\r' || cleaned[i] == '\n') {
            cleaned[i] = ' ';
        }
    }
    return cleaned;
}

bool BloodNetwork::parseIntSafe(const string& text, int& outValue) {
    string trimmed = trimWhitespace(text);
    if (trimmed.empty()) {
        return false;
    }

    size_t consumed = 0;
    try {
        long long value = stoll(trimmed, &consumed);
        if (consumed != trimmed.size()) {
            return false;
        }
        if (value < -1000000 || value > 1000000000) {
            return false;
        }
        outValue = (int)value;
        return true;
    } catch (...) {
        return false;
    }
}

string BloodNetwork::normalizeBloodGroup(const string& input) {
    string cleaned;
    for (int i = 0; i < (int)input.size(); i++) {
        if (!isspace((unsigned char)input[i])) {
            cleaned += (char)toupper((unsigned char)input[i]);
        }
    }
    return cleaned;
}

bool BloodNetwork::isValidBloodGroup(const string& bloodGroup) {
    return bloodGroup == "A+" || bloodGroup == "A-" ||
           bloodGroup == "B+" || bloodGroup == "B-" ||
           bloodGroup == "AB+" || bloodGroup == "AB-" ||
           bloodGroup == "O+" || bloodGroup == "O-";
}

bool BloodNetwork::isBloodCompatible(const string& donorGroup, const string& recipientGroup) {
    if (donorGroup == "O-") return true;
    if (donorGroup == "O+") {
        return recipientGroup == "O+" || recipientGroup == "A+" ||
               recipientGroup == "B+" || recipientGroup == "AB+";
    }
    if (donorGroup == "A-") {
        return recipientGroup == "A-" || recipientGroup == "A+" ||
               recipientGroup == "AB-" || recipientGroup == "AB+";
    }
    if (donorGroup == "A+") {
        return recipientGroup == "A+" || recipientGroup == "AB+";
    }
    if (donorGroup == "B-") {
        return recipientGroup == "B-" || recipientGroup == "B+" ||
               recipientGroup == "AB-" || recipientGroup == "AB+";
    }
    if (donorGroup == "B+") {
        return recipientGroup == "B+" || recipientGroup == "AB+";
    }
    if (donorGroup == "AB-") {
        return recipientGroup == "AB-" || recipientGroup == "AB+";
    }
    if (donorGroup == "AB+") {
        return recipientGroup == "AB+";
    }
    return false;
}

bool BloodNetwork::isCooldownCleared(int daysSinceLastDonation) {
    return daysSinceLastDonation < 0 || daysSinceLastDonation >= COOLDOWN_DAYS;
}

int BloodNetwork::getCooldownDaysRemaining(int daysSinceLastDonation) {
    if (isCooldownCleared(daysSinceLastDonation)) {
        return 0;
    }
    return COOLDOWN_DAYS - daysSinceLastDonation;
}

bool BloodNetwork::isDonorReady(const Donor& donor) {
    return donor.isAvailable && isCooldownCleared(donor.daysSinceLastDonation);
}

int BloodNetwork::findDonorIndex(int id) const {
    // IDs are kept in strictly ascending order, so binary search runs in O(log V).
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
    int index = findDonorIndex(id1);
    if (index == -1) {
        return false;
    }

    ConnectionNode* current = donors[index].head;
    while (current != nullptr) {
        if (current->donorId == id2) {
            return true;
        }
        current = current->next;
    }

    return false;
}

void BloodNetwork::addOneWayConnection(int fromId, int toId) {
    int index = findDonorIndex(fromId);
    if (index == -1) {
        return;
    }

    ConnectionNode* newNode = new ConnectionNode;
    newNode->donorId = toId;
    newNode->next = donors[index].head;
    donors[index].head = newNode;
}

bool BloodNetwork::removeOneWayConnection(int fromId, int toId) {
    int index = findDonorIndex(fromId);
    if (index == -1) {
        return false;
    }

    ConnectionNode* current = donors[index].head;
    ConnectionNode* previous = nullptr;

    while (current != nullptr) {
        if (current->donorId == toId) {
            if (previous == nullptr) {
                donors[index].head = current->next;
            } else {
                previous->next = current->next;
            }
            delete current;
            return true;
        }
        previous = current;
        current = current->next;
    }

    return false;
}

void BloodNetwork::addDonor(const string& name,
                            const string& bloodGroup,
                            const string& area,
                            const string& phone,
                            bool isAvailable,
                            int daysSinceLastDonation) {
    string cleanName = sanitizeField(name);
    string cleanArea = sanitizeField(area);
    string cleanPhone = sanitizeField(phone);

    if (cleanName.empty() || cleanArea.empty() || cleanPhone.empty()) {
        cout << "Name, area, and phone number cannot be empty.\n";
        return;
    }

    if (daysSinceLastDonation < -1) {
        cout << "Days since last donation must be -1 (never donated) or 0 or greater.\n";
        return;
    }

    string normalizedGroup = normalizeBloodGroup(bloodGroup);
    if (!isValidBloodGroup(normalizedGroup)) {
        cout << "Invalid blood group. Use A+, A-, B+, B-, AB+, AB-, O+, or O-.\n";
        return;
    }

    Donor newDonor;
    newDonor.id = nextId;
    newDonor.name = cleanName;
    newDonor.bloodGroup = normalizedGroup;
    newDonor.area = cleanArea;
    newDonor.phone = cleanPhone;
    newDonor.isAvailable = isAvailable;
    newDonor.daysSinceLastDonation = daysSinceLastDonation;
    newDonor.head = nullptr;

    donors.push_back(newDonor);
    cout << "Member registered successfully. Assigned ID: " << nextId
         << " | Eligibility: " << formatEligibilityStatus(newDonor) << "\n";
    nextId++;
}

bool BloodNetwork::removeDonor(int id) {
    int index = findDonorIndex(id);
    if (index == -1) {
        cout << "Member ID " << id << " not found.\n";
        return false;
    }

    string removedName = donors[index].name;

    // 1. Free all outgoing ConnectionNodes owned by this member.
    ConnectionNode* current = donors[index].head;
    while (current != nullptr) {
        ConnectionNode* temp = current;
        current = current->next;
        delete temp;
    }
    donors[index].head = nullptr;

    // 2. Remove all incoming references from every other member's adjacency list.
    int cleanedLinks = 0;
    for (int i = 0; i < (int)donors.size(); i++) {
        if (i == index) {
            continue;
        }

        ConnectionNode* node = donors[i].head;
        ConnectionNode* prev = nullptr;
        while (node != nullptr) {
            if (node->donorId == id) {
                ConnectionNode* toDelete = node;
                if (prev == nullptr) {
                    donors[i].head = node->next;
                } else {
                    prev->next = node->next;
                }
                node = node->next;
                delete toDelete;
                cleanedLinks++;
            } else {
                prev = node;
                node = node->next;
            }
        }
    }

    // 3. Erase from sorted vector; ascending ID order and binary search remain valid.
    donors.erase(donors.begin() + index);

    cout << "Removed member " << removedName << " (ID " << id << ") and cleaned up "
         << cleanedLinks << " trusted link(s).\n";
    return true;
}

void BloodNetwork::toggleAvailability(int id) {
    int index = findDonorIndex(id);
    if (index == -1) {
        cout << "Member not found.\n";
        return;
    }

    donors[index].isAvailable = !donors[index].isAvailable;
    cout << donors[index].name << " is now marked as "
         << (donors[index].isAvailable ? "AVAILABLE" : "UNAVAILABLE")
         << " | Effective status: " << formatEligibilityStatus(donors[index]) << ".\n";
}

void BloodNetwork::recordDonation(int id) {
    int index = findDonorIndex(id);
    if (index == -1) {
        cout << "Member not found.\n";
        return;
    }

    if (!isCooldownCleared(donors[index].daysSinceLastDonation)) {
        int remaining = getCooldownDaysRemaining(donors[index].daysSinceLastDonation);
        cout << "Warning: " << donors[index].name << " still has " << remaining
             << " day(s) left in the " << COOLDOWN_DAYS << "-day cooldown.\n";
    }

    donors[index].daysSinceLastDonation = 0;
    cout << "Recorded blood donation for " << donors[index].name
         << ". Cooldown reset (" << COOLDOWN_DAYS << " days until next eligible donation).\n";
}

void BloodNetwork::updateDaysSinceDonation(int id, int days) {
    int index = findDonorIndex(id);
    if (index == -1) {
        cout << "Member not found.\n";
        return;
    }
    if (days < -1) {
        cout << "Days must be -1 (never donated) or 0 or greater.\n";
        return;
    }

    donors[index].daysSinceLastDonation = days;
    cout << "Updated " << donors[index].name << "'s last donation to "
         << formatLastDonation(days) << " | Status: "
         << formatEligibilityStatus(donors[index]) << ".\n";
}

void BloodNetwork::addConnection(int id1, int id2) {
    if (findDonorIndex(id1) == -1 || findDonorIndex(id2) == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }
    if (id1 == id2) {
        cout << "A person cannot be connected to themselves.\n";
        return;
    }
    if (hasConnection(id1, id2)) {
        cout << "These members are already connected.\n";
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
        cout << "No connection exists between these members.\n";
        return;
    }

    removeOneWayConnection(id1, id2);
    removeOneWayConnection(id2, id1);
    cout << "Connection removed.\n";
}

void BloodNetwork::displayAllDonors() const {
    if (donors.empty()) {
        cout << "No members registered yet.\n";
        return;
    }

    cout << "\n--- REGISTERED MEMBERS (" << COOLDOWN_DAYS << "-DAY COOLDOWN RULE) ---\n";
    for (int i = 0; i < (int)donors.size(); i++) {
        cout << "ID: " << donors[i].id
             << " | " << donors[i].name
             << " | Blood: " << donors[i].bloodGroup
             << " | Area: " << donors[i].area
             << " | Phone: " << donors[i].phone
             << " | Last Donation: " << formatLastDonation(donors[i].daysSinceLastDonation)
             << " | Status: " << formatEligibilityStatus(donors[i])
             << "\n";
    }
}

void BloodNetwork::displayConnections(int id) const {
    int index = findDonorIndex(id);
    if (index == -1) {
        cout << "Member not found.\n";
        return;
    }

    cout << donors[index].name << " (ID " << donors[index].id
         << ", " << donors[index].bloodGroup << "): ";

    ConnectionNode* current = donors[index].head;
    if (current == nullptr) {
        cout << "No trusted contacts\n";
        return;
    }

    while (current != nullptr) {
        int friendIndex = findDonorIndex(current->donorId);
        if (friendIndex != -1) {
            cout << donors[friendIndex].name
                 << " [ID " << donors[friendIndex].id
                 << ", " << donors[friendIndex].bloodGroup << "]";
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
        cout << "The network is empty.\n";
        return;
    }

    cout << "\n--- TRUST NETWORK (ADJACENCY LIST) ---\n";
    for (int i = 0; i < (int)donors.size(); i++) {
        displayConnections(donors[i].id);
    }
}

void BloodNetwork::findEmergencyDonors(int requesterId,
                                       const string& neededBloodGroup,
                                       const string& preferredArea) const {
    int startIndex = findDonorIndex(requesterId);
    if (startIndex == -1) {
        cout << "Requester ID not found.\n";
        return;
    }

    string targetGroup = normalizeBloodGroup(neededBloodGroup);
    if (!isValidBloodGroup(targetGroup)) {
        cout << "Invalid blood group requested.\n";
        return;
    }

    int totalMembers = (int)donors.size();
    vector<bool> visited(totalMembers, false);
    vector<int> parent(totalMembers, -1);
    vector<int> distance(totalMembers, -1);

    LinkedQueue queue;
    visited[startIndex] = true;
    distance[startIndex] = 0;
    queue.enqueue(startIndex);

    string trimmedArea = trimWhitespace(preferredArea);
    bool areaSpecified = !trimmedArea.empty() && toLowerCase(trimmedArea) != "any";
    string priorityArea = areaSpecified ? trimmedArea : donors[startIndex].area;
    string priorityAreaLower = toLowerCase(priorityArea);

    vector<EmergencyMatch> matches;
    int skippedCooldown = 0;
    int skippedUnavailable = 0;

    // BFS discovers all reachable donors along shortest trust chains.
    while (!queue.isEmpty()) {
        int currentIndex = queue.dequeue();

        if (currentIndex != startIndex &&
            isBloodCompatible(donors[currentIndex].bloodGroup, targetGroup)) {
            if (isDonorReady(donors[currentIndex])) {
                EmergencyMatch match;
                match.donorIndex = currentIndex;
                match.donorId = donors[currentIndex].id;
                match.distance = distance[currentIndex];
                match.isAreaMatch = (toLowerCase(donors[currentIndex].area) == priorityAreaLower);
                match.isExactBlood = (donors[currentIndex].bloodGroup == targetGroup);
                matches.push_back(match);
            } else if (!donors[currentIndex].isAvailable) {
                skippedUnavailable++;
            } else {
                skippedCooldown++;
            }
        }

        ConnectionNode* current = donors[currentIndex].head;
        while (current != nullptr) {
            int neighborIndex = findDonorIndex(current->donorId);
            if (neighborIndex != -1 && !visited[neighborIndex]) {
                visited[neighborIndex] = true;
                parent[neighborIndex] = currentIndex;
                distance[neighborIndex] = distance[currentIndex] + 1;
                queue.enqueue(neighborIndex);
            }
            current = current->next;
        }
    }

    cout << "\n--- SMARTER EMERGENCY DONOR SEARCH (BFS + BUBBLESORT) ---\n";
    cout << "Requester: " << donors[startIndex].name
         << " (" << donors[startIndex].area << ")"
         << " | Needed: " << targetGroup
         << " | Priority Area: " << priorityArea
         << (areaSpecified ? " [Specified]" : " [Requester's Local Area]") << "\n";

    if (matches.empty()) {
        cout << "No reachable eligible & available donors matched your criteria.\n";
        if (skippedCooldown > 0 || skippedUnavailable > 0) {
            cout << "Excluded compatible reachable donors: "
                 << skippedCooldown << " in " << COOLDOWN_DAYS << "-day cooldown, "
                 << skippedUnavailable << " marked unavailable.\n";
        }
        return;
    }

    // Prioritize local/preferred area -> shortest trust hops -> exact blood match.
    bubbleSortEmergencyMatches(matches.data(), (int)matches.size());

    int localMatchCount = 0;
    for (int i = 0; i < (int)matches.size(); i++) {
        if (matches[i].isAreaMatch) {
            localMatchCount++;
        }
    }

    cout << "Found " << matches.size() << " eligible reachable donor(s): "
         << localMatchCount << " in priority area, "
         << ((int)matches.size() - localMatchCount) << " in nearby/other areas.\n\n";

    for (int i = 0; i < (int)matches.size(); i++) {
        int donorIndex = matches[i].donorIndex;
        cout << i + 1 << ". " << donors[donorIndex].name
             << " (ID " << donors[donorIndex].id << ")"
             << " | " << (matches[i].isAreaMatch ? "[PRIORITY AREA]" : "[OTHER AREA]")
             << " | Blood: " << donors[donorIndex].bloodGroup
             << (matches[i].isExactBlood ? " [Exact]" : " [Compatible]")
             << " | Area: " << donors[donorIndex].area
             << " | Phone: " << donors[donorIndex].phone
             << " | Last Donation: " << formatLastDonation(donors[donorIndex].daysSinceLastDonation)
             << " | Trust Distance: " << matches[i].distance << " hop(s)\n";

        // Reconstruct referral path from requester to donor using LinkedStack.
        LinkedStack path;
        int traceIndex = donorIndex;
        while (traceIndex != -1) {
            path.push(traceIndex);
            traceIndex = parent[traceIndex];
        }

        cout << "   Trust Chain: ";
        while (!path.isEmpty()) {
            int nodeIndex = path.pop();
            cout << donors[nodeIndex].name;
            if (!path.isEmpty()) {
                cout << " -> ";
            }
        }
        cout << "\n";
    }

    if (skippedCooldown > 0 || skippedUnavailable > 0) {
        cout << "\nNote: Excluded " << skippedCooldown << " compatible reachable donor(s) in "
             << COOLDOWN_DAYS << "-day cooldown and " << skippedUnavailable
             << " marked unavailable.\n";
    }
}

void BloodNetwork::findShortestTrustPath(int sourceId, int destinationId) const {
    int startIndex = findDonorIndex(sourceId);
    int destIndex = findDonorIndex(destinationId);

    if (startIndex == -1 || destIndex == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }

    int totalMembers = (int)donors.size();
    vector<bool> visited(totalMembers, false);
    vector<int> parent(totalMembers, -1);

    LinkedQueue queue;
    visited[startIndex] = true;
    queue.enqueue(startIndex);

    while (!queue.isEmpty()) {
        int currentIndex = queue.dequeue();
        if (currentIndex == destIndex) {
            break;
        }

        ConnectionNode* current = donors[currentIndex].head;
        while (current != nullptr) {
            int neighborIndex = findDonorIndex(current->donorId);
            if (neighborIndex != -1 && !visited[neighborIndex]) {
                visited[neighborIndex] = true;
                parent[neighborIndex] = currentIndex;
                queue.enqueue(neighborIndex);
            }
            current = current->next;
        }
    }

    if (!visited[destIndex]) {
        cout << "No trust path exists between these members.\n";
        return;
    }

    LinkedStack path;
    int traceIndex = destIndex;
    while (traceIndex != -1) {
        path.push(traceIndex);
        traceIndex = parent[traceIndex];
    }

    cout << "Shortest trust path: ";
    int count = 0;
    while (!path.isEmpty()) {
        int idx = path.pop();
        cout << donors[idx].name << " (" << donors[idx].bloodGroup << ")";
        count++;
        if (!path.isEmpty()) {
            cout << " -> ";
        }
    }
    cout << "\nHops (degrees of separation): " << count - 1 << "\n";
}

void BloodNetwork::findMutualContacts(int id1, int id2) const {
    int index1 = findDonorIndex(id1);
    int index2 = findDonorIndex(id2);

    if (index1 == -1 || index2 == -1) {
        cout << "One or both member IDs do not exist.\n";
        return;
    }

    int mutualCount = 0;
    ConnectionNode* current = donors[index1].head;

    cout << "Mutual trusted contacts between " << donors[index1].name
         << " and " << donors[index2].name << ": ";

    while (current != nullptr) {
        if (hasConnection(id2, current->donorId)) {
            int mutualIndex = findDonorIndex(current->donorId);
            if (mutualIndex != -1) {
                if (mutualCount > 0) cout << ", ";
                cout << donors[mutualIndex].name;
                mutualCount++;
            }
        }
        current = current->next;
    }

    if (mutualCount == 0) {
        cout << "None";
    }
    cout << "\nTotal mutual contacts: " << mutualCount << "\n";
}

void BloodNetwork::dfsHelper(int index, vector<bool>& visited) const {
    visited[index] = true;
    cout << donors[index].name << "(" << donors[index].bloodGroup << ") ";

    ConnectionNode* current = donors[index].head;
    while (current != nullptr) {
        int neighborIndex = findDonorIndex(current->donorId);
        if (neighborIndex != -1 && !visited[neighborIndex]) {
            dfsHelper(neighborIndex, visited);
        }
        current = current->next;
    }
}

void BloodNetwork::dfsCountComponent(int index,
                                     int skipIndex,
                                     vector<bool>& visited,
                                     int& componentSize) const {
    visited[index] = true;
    componentSize++;

    ConnectionNode* current = donors[index].head;
    while (current != nullptr) {
        int neighborIndex = findDonorIndex(current->donorId);
        if (neighborIndex != -1 && neighborIndex != skipIndex && !visited[neighborIndex]) {
            dfsCountComponent(neighborIndex, skipIndex, visited, componentSize);
        }
        current = current->next;
    }
}

int BloodNetwork::countClustersAndPairs(int skipIndex, long long& reachablePairs) const {
    int totalMembers = (int)donors.size();
    vector<bool> visited(totalMembers, false);
    int clusterCount = 0;
    reachablePairs = 0;

    for (int i = 0; i < totalMembers; i++) {
        if (i == skipIndex || visited[i]) {
            continue;
        }
        int componentSize = 0;
        dfsCountComponent(i, skipIndex, visited, componentSize);
        clusterCount++;
        reachablePairs += (long long)componentSize * (componentSize - 1) / 2;
    }

    return clusterCount;
}

void BloodNetwork::displayClusters() const {
    if (donors.empty()) {
        cout << "The network is empty.\n";
        return;
    }

    vector<bool> visited(donors.size(), false);
    int clusterCount = 0;

    cout << "\n--- DONOR CLUSTERS (DFS) ---\n";
    for (int i = 0; i < (int)donors.size(); i++) {
        if (!visited[i]) {
            clusterCount++;
            cout << "Cluster " << clusterCount << ": ";
            dfsHelper(i, visited);
            cout << "\n";
        }
    }

    cout << "Total connected clusters: " << clusterCount << "\n";
    if (clusterCount > 1) {
        cout << "Tip: Connecting isolated clusters improves emergency donor reach.\n";
    }
}

void BloodNetwork::rankTopConnectors() const {
    if (donors.empty()) {
        cout << "The network is empty.\n";
        return;
    }

    int count = (int)donors.size();
    DonorScore* scores = new DonorScore[count];

    for (int i = 0; i < count; i++) {
        int degree = 0;
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            degree++;
            current = current->next;
        }
        scores[i].donorId = donors[i].id;
        scores[i].score = degree;
    }

    quickSort(scores, 0, count - 1);

    cout << "\n--- TOP VOLUNTEER CONNECTORS (QUICKSORT) ---\n";
    for (int i = 0; i < count; i++) {
        int idx = findDonorIndex(scores[i].donorId);
        cout << i + 1 << ". " << donors[idx].name
             << " (ID " << donors[idx].id << ", " << donors[idx].area << ")"
             << " - " << scores[i].score << " trusted contact(s)"
             << " | Status: " << formatEligibilityStatus(donors[idx]) << "\n";
    }

    delete[] scores;
}

void BloodNetwork::analyzeNetworkBottlenecks() const {
    int count = (int)donors.size();
    if (count < 2) {
        cout << "At least 2 members are needed for bottleneck analysis.\n";
        return;
    }

    long long basePairs = 0;
    int baseClusters = countClustersAndPairs(-1, basePairs);

    // Precompute each member's component size and degree.
    vector<int> memberComponentSize(count, 0);
    vector<bool> visited(count, false);
    for (int i = 0; i < count; i++) {
        if (!visited[i]) {
            vector<bool> compVisited(count, false);
            int compSize = 0;
            dfsCountComponent(i, -1, compVisited, compSize);
            for (int j = 0; j < count; j++) {
                if (compVisited[j]) {
                    visited[j] = true;
                    memberComponentSize[j] = compSize;
                }
            }
        }
    }

    vector<DonorScore> criticalConnectors;
    vector<int> clusterIncreaseByIndex(count, 0);
    vector<int> degreeByIndex(count, 0);

    for (int i = 0; i < count; i++) {
        int degree = 0;
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            degree++;
            current = current->next;
        }
        degreeByIndex[i] = degree;

        long long pairsWithoutMember = 0;
        int clustersWithoutMember = countClustersAndPairs(i, pairsWithoutMember);

        // Removing vertex i disconnects its cluster iff total components strictly increase.
        if (clustersWithoutMember > baseClusters) {
            long long otherPairsBefore = basePairs - (memberComponentSize[i] - 1);
            long long brokenOtherPairs = otherPairsBefore - pairsWithoutMember;

            clusterIncreaseByIndex[i] = clustersWithoutMember - baseClusters;
            DonorScore entry;
            entry.donorId = donors[i].id;
            entry.score = (int)brokenOtherPairs;
            criticalConnectors.push_back(entry);
        }
    }

    cout << "\n--- NETWORK BOTTLENECK & KEY CONNECTOR ANALYSIS ---\n";
    cout << "Current clusters: " << baseClusters
         << " | Total reachable member-pairs: " << basePairs << "\n\n";

    cout << "1. Critical Connectors (Articulation Points):\n";
    if (criticalConnectors.empty()) {
        cout << "   None detected! No single member's removal splits an existing cluster.\n";
    } else {
        quickSort(criticalConnectors.data(), 0, (int)criticalConnectors.size() - 1);
        for (int i = 0; i < (int)criticalConnectors.size(); i++) {
            int idx = findDonorIndex(criticalConnectors[i].donorId);
            cout << "   " << i + 1 << ". " << donors[idx].name
                 << " (ID " << donors[idx].id << ", " << donors[idx].area << ")"
                 << " | Contacts: " << degreeByIndex[idx]
                 << " | Split Impact: +" << clusterIncreaseByIndex[idx] << " cluster(s)"
                 << " | Broken Pairs: " << criticalConnectors[i].score
                 << " | Status: " << formatEligibilityStatus(donors[idx]);
            if (!isDonorReady(donors[idx])) {
                cout << " [RISK: Critical bridge is not currently ready]";
            }
            cout << "\n";
        }
    }

    // Also summarize top high-connectivity hubs.
    DonorScore* hubScores = new DonorScore[count];
    for (int i = 0; i < count; i++) {
        hubScores[i].donorId = donors[i].id;
        hubScores[i].score = degreeByIndex[i];
    }
    quickSort(hubScores, 0, count - 1);

    int topHubs = count < 3 ? count : 3;
    cout << "\n2. Top High-Connectivity Hubs:\n";
    for (int i = 0; i < topHubs; i++) {
        int idx = findDonorIndex(hubScores[i].donorId);
        cout << "   " << i + 1 << ". " << donors[idx].name
             << " (ID " << donors[idx].id << ", " << donors[idx].area << ")"
             << " - " << hubScores[i].score << " direct link(s)"
             << (clusterIncreaseByIndex[idx] > 0 ? " [Single Point of Failure]" : " [Redundant Links]")
             << "\n";
    }
    delete[] hubScores;

    if (!criticalConnectors.empty()) {
        cout << "\nRecommendation: Add backup trusted connections bypassing the critical connectors above.\n";
    }
}

void BloodNetwork::displaySupplyStatistics() const {
    if (donors.empty()) {
        cout << "The network is empty.\n";
        return;
    }

    const string groups[8] = {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"};
    int readyCounts[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int cooldownCounts[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int totalCounts[8] = {0, 0, 0, 0, 0, 0, 0, 0};

    int totalDegree = 0;
    int readyTotal = 0;
    int cooldownTotal = 0;
    int unavailableTotal = 0;
    int topIndex = 0;
    int maxDegree = -1;

    for (int i = 0; i < (int)donors.size(); i++) {
        bool ready = isDonorReady(donors[i]);
        bool inCooldown = donors[i].isAvailable && !isCooldownCleared(donors[i].daysSinceLastDonation);

        if (ready) {
            readyTotal++;
        } else if (inCooldown) {
            cooldownTotal++;
        } else {
            unavailableTotal++;
        }

        for (int g = 0; g < 8; g++) {
            if (donors[i].bloodGroup == groups[g]) {
                totalCounts[g]++;
                if (ready) readyCounts[g]++;
                if (inCooldown) cooldownCounts[g]++;
                break;
            }
        }

        int degree = 0;
        ConnectionNode* current = donors[i].head;
        while (current != nullptr) {
            degree++;
            current = current->next;
        }
        totalDegree += degree;
        if (degree > maxDegree) {
            maxDegree = degree;
            topIndex = i;
        }
    }

    cout << "\n--- NETWORK & BLOOD SUPPLY STATISTICS ---\n";
    cout << "Total registered members: " << donors.size() << "\n";
    cout << "Ready to donate now: " << readyTotal
         << " | In " << COOLDOWN_DAYS << "-day cooldown: " << cooldownTotal
         << " | Marked unavailable: " << unavailableTotal << "\n";
    cout << "Total trusted links: " << totalDegree / 2 << "\n";
    cout << "Strongest hub volunteer: " << donors[topIndex].name
         << " (" << maxDegree << " connections)\n\n";

    cout << "Blood Group Readiness:\n";
    for (int g = 0; g < 8; g++) {
        cout << "  " << groups[g] << ": " << readyCounts[g]
             << " ready / " << cooldownCounts[g]
             << " cooldown / " << totalCounts[g] << " total";
        if (readyCounts[g] == 0) {
            cout << "  [ALERT: No ready donor]";
        }
        cout << "\n";
    }
}

// bool BloodNetwork::saveToFile(const string& filename) const {
//     string cleanFilename = trimWhitespace(filename);
//     if (cleanFilename.empty()) {
//         cout << "Filename cannot be empty.\n";
//         return false;
//     }

//     ofstream outFile(cleanFilename);
//     if (!outFile.is_open()) {
//         cout << "Could not open file for saving: " << cleanFilename << "\n";
//         return false;
//     }

//     outFile << "BLOODCHAIN_V2\n";
//     for (int i = 0; i < (int)donors.size(); i++) {
//         outFile << "DONOR|"
//                 << donors[i].id << "|"
//                 << sanitizeField(donors[i].name) << "|"
//                 << donors[i].bloodGroup << "|"
//                 << sanitizeField(donors[i].area) << "|"
//                 << sanitizeField(donors[i].phone) << "|"
//                 << (donors[i].isAvailable ? 1 : 0) << "|"
//                 << donors[i].daysSinceLastDonation << "\n";
//     }

//     // Write each undirected edge once (only when id1 < id2).
//     for (int i = 0; i < (int)donors.size(); i++) {
//         ConnectionNode* current = donors[i].head;
//         while (current != nullptr) {
//             if (donors[i].id < current->donorId) {
//                 outFile << "EDGE|" << donors[i].id << "|" << current->donorId << "\n";
//             }
//             current = current->next;
//         }
//     }

//     bool writeOk = outFile.good();
//     outFile.close();

//     if (!writeOk) {
//         cout << "Error occurred while writing to " << cleanFilename << "\n";
//         return false;
//     }

//     cout << "Network saved safely to " << cleanFilename
//          << " (" << donors.size() << " member(s)).\n";
//     return true;
// }

// bool BloodNetwork::loadFromFile(const string& filename) {
//     string cleanFilename = trimWhitespace(filename);
//     if (cleanFilename.empty()) {
//         cout << "Filename cannot be empty.\n";
//         return false;
//     }

//     ifstream inFile(cleanFilename);
//     if (!inFile.is_open()) {
//         cout << "Could not open file for loading: " << cleanFilename
//              << " (current network unchanged).\n";
//         return false;
//     }

//     // Stage parsed records locally so a broken file never corrupts the active network.
//     vector<Donor> stagedDonors;
//     vector<int> edgeFrom;
//     vector<int> edgeTo;
//     int skippedLines = 0;

//     string line;
//     while (getline(inFile, line)) {
//         if (!line.empty() && line.back() == '\r') {
//             line.pop_back();
//         }
//         string trimmed = trimWhitespace(line);
//         if (trimmed.empty() || trimmed[0] == '#' || trimmed == "BLOODCHAIN_V2") {
//             continue;
//         }

//         vector<string> fields = splitByPipe(trimmed);
//         if (fields.empty()) {
//             skippedLines++;
//             continue;
//         }

//         if (fields[0] == "DONOR") {
//             // Support both V2 (8 fields) and legacy V1 (7 fields without cooldown).
//             if (fields.size() != 8 && fields.size() != 7) {
//                 skippedLines++;
//                 continue;
//             }

//             int id = 0;
//             int availInt = 0;
//             int daysSince = -1;

//             if (!parseIntSafe(fields[1], id) || id <= 0 ||
//                 !parseIntSafe(fields[6], availInt) || (availInt != 0 && availInt != 1)) {
//                 skippedLines++;
//                 continue;
//             }

//             if (fields.size() == 8) {
//                 if (!parseIntSafe(fields[7], daysSince) || daysSince < -1) {
//                     skippedLines++;
//                     continue;
//                 }
//             }

//             string cleanName = sanitizeField(fields[2]);
//             string normGroup = normalizeBloodGroup(fields[3]);
//             string cleanArea = sanitizeField(fields[4]);
//             string cleanPhone = sanitizeField(fields[5]);

//             if (cleanName.empty() || cleanArea.empty() || cleanPhone.empty() ||
//                 !isValidBloodGroup(normGroup)) {
//                 skippedLines++;
//                 continue;
//             }

//             bool duplicateId = false;
//             for (int i = 0; i < (int)stagedDonors.size(); i++) {
//                 if (stagedDonors[i].id == id) {
//                     duplicateId = true;
//                     break;
//                 }
//             }
//             if (duplicateId) {
//                 skippedLines++;
//                 continue;
//             }

//             Donor d;
//             d.id = id;
//             d.name = cleanName;
//             d.bloodGroup = normGroup;
//             d.area = cleanArea;
//             d.phone = cleanPhone;
//             d.isAvailable = (availInt == 1);
//             d.daysSinceLastDonation = daysSince;
//             d.head = nullptr;
//             stagedDonors.push_back(d);
//         } else if (fields[0] == "EDGE") {
//             if (fields.size() != 3) {
//                 skippedLines++;
//                 continue;
//             }
//             int id1 = 0, id2 = 0;
//             if (!parseIntSafe(fields[1], id1) || !parseIntSafe(fields[2], id2) ||
//                 id1 <= 0 || id2 <= 0 || id1 == id2) {
//                 skippedLines++;
//                 continue;
//             }
//             edgeFrom.push_back(id1);
//             edgeTo.push_back(id2);
//         } else {
//             skippedLines++;
//         }
//     }

//     inFile.close();

//     if (stagedDonors.empty() && skippedLines > 0) {
//         cout << "Load aborted: file contained no valid donor records (current network unchanged).\n";
//         return false;
//     }

//     // Restore strictly ascending ID order so O(log V) binary search stays valid.
//     bubbleSortDonorsById(stagedDonors);

//     // Commit staged network safely.
//     clearNetwork();
//     donors = stagedDonors;
//     nextId = donors.empty() ? 1 : (donors.back().id + 1);

//     int loadedEdges = 0;
//     int skippedEdges = 0;
//     for (int i = 0; i < (int)edgeFrom.size(); i++) {
//         int id1 = edgeFrom[i];
//         int id2 = edgeTo[i];
//         if (findDonorIndex(id1) == -1 || findDonorIndex(id2) == -1 || hasConnection(id1, id2)) {
//             skippedEdges++;
//             continue;
//         }
//         addOneWayConnection(id1, id2);
//         addOneWayConnection(id2, id1);
//         loadedEdges++;
//     }

//     cout << "Loaded network from " << cleanFilename << ": "
//          << donors.size() << " member(s), " << loadedEdges << " link(s).\n";
//     if (skippedLines > 0 || skippedEdges > 0) {
//         cout << "Safety report: skipped " << skippedLines << " malformed line(s) and "
//              << skippedEdges << " invalid/duplicate edge(s).\n";
//     }
//     return true;
// }

void BloodNetwork::loadDemoNetwork() {
    if (!donors.empty()) {
        cout << "Demo network can only be loaded when the current network is empty.\n";
        return;
    }

    // Sample EWU / Dhaka donor network showcasing cooldowns, local priority, and bottlenecks.
    addDonor("Rafi",   "A+",  "Aftabnagar", "01711-100001", true,  120); // Ready
    addDonor("Sara",   "O+",  "Rampura",    "01711-100002", true,  105); // Ready (Critical bridge)
    addDonor("Rahim",  "B+",  "Badda",      "01711-100003", true,   35); // Cooldown (55d left)
    addDonor("Karim",  "O-",  "Aftabnagar", "01711-100004", true,   -1); // Ready (Never donated, local)
    addDonor("Nabil",  "AB+", "Banashree",  "01711-100005", false, 150); // Unavailable (Critical bridge)
    addDonor("Tanvir", "A-",  "Dhanmondi",  "01711-100006", true,   95); // Ready (Critical bridge)
    addDonor("Mim",    "B-",  "Rampura",    "01711-100007", true,  200); // Ready
    addDonor("Ayan",   "O-",  "Uttara",     "01711-100008", true,   20); // Cooldown (70d left)
    addDonor("Tasfia", "AB-", "Mirpur",     "01711-100009", true,   -1); // Ready (Cluster 2)
    addDonor("Farhan", "A+",  "Gulshan",    "01711-100010", true,  110); // Ready (Cluster 2)

    // Main connected campus trust graph
    addConnection(1, 2);
    addConnection(1, 3);
    addConnection(2, 4);
    addConnection(2, 5);
    addConnection(3, 6);
    addConnection(4, 6);
    addConnection(5, 7);
    addConnection(6, 8);

    // Separate cluster (so DFS cluster analysis shows 2 groups)
    addConnection(9, 10);

    cout << "EWU / Dhaka demo blood donor network loaded.\n";
}