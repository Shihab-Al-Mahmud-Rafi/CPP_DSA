#ifndef BLOODNETWORK_H
#define BLOODNETWORK_H

#include <string>
#include <vector>
#include "Donor.h"

class BloodNetwork {
private:
    std::vector<Donor> donors;
    int nextId;

    int findDonorIndex(int id) const;
    bool hasConnection(int id1, int id2) const;
    void addOneWayConnection(int fromId, int toId);
    bool removeOneWayConnection(int fromId, int toId);
    void dfsHelper(int index, std::vector<bool>& visited) const;
    void dfsCountComponent(int index,
                           int skipIndex,
                           std::vector<bool>& visited,
                           int& componentSize) const;
    int countClustersAndPairs(int skipIndex, long long& reachablePairs) const;
    void clearNetwork();

    static std::string sanitizeField(const std::string& text);
    static bool parseIntSafe(const std::string& text, int& outValue);

public:
    static const int COOLDOWN_DAYS = 90;

    BloodNetwork();
    ~BloodNetwork();

    // Prevent accidental shallow copying of ConnectionNode* adjacency lists.
    BloodNetwork(const BloodNetwork&) = delete;
    BloodNetwork& operator=(const BloodNetwork&) = delete;

    static std::string normalizeBloodGroup(const std::string& input);
    static bool isValidBloodGroup(const std::string& bloodGroup);
    static bool isBloodCompatible(const std::string& donorGroup, const std::string& recipientGroup);
    static bool isCooldownCleared(int daysSinceLastDonation);
    static int getCooldownDaysRemaining(int daysSinceLastDonation);
    static bool isDonorReady(const Donor& donor);

    void addDonor(const std::string& name,
                  const std::string& bloodGroup,
                  const std::string& area,
                  const std::string& phone,
                  bool isAvailable = true,
                  int daysSinceLastDonation = -1);
    bool removeDonor(int id);
    void toggleAvailability(int id);
    void recordDonation(int id);
    void updateDaysSinceDonation(int id, int days);
    void addConnection(int id1, int id2);
    void removeConnection(int id1, int id2);

    void displayAllDonors() const;
    void displayConnections(int id) const;
    void displayFullNetwork() const;

    void findEmergencyDonors(int requesterId,
                             const std::string& neededBloodGroup,
                             const std::string& preferredArea) const;
    void findShortestTrustPath(int sourceId, int destinationId) const;
    void findMutualContacts(int id1, int id2) const;
    void displayClusters() const;
    void rankTopConnectors() const;
    void analyzeNetworkBottlenecks() const;
    void displaySupplyStatistics() const;

    // bool saveToFile(const std::string& filename) const;
    // bool loadFromFile(const std::string& filename);
    void loadDemoNetwork();
    bool isEmpty() const;
};

#endif