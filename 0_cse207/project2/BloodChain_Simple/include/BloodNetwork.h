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

    std::string normalizeBlood(const std::string& group) const;
    bool isValidBlood(const std::string& group) const;
    bool isCompatible(const std::string& donorGroup, const std::string& neededGroup) const;
    bool isEligibleNow(const Donor& donor) const;

public:
    static const int COOLDOWN_DAYS = 90;

    BloodNetwork();
    ~BloodNetwork();

    void addDonor(const std::string& name,
                  const std::string& bloodGroup,
                  const std::string& area,
                  const std::string& phone,
                  int daysSinceLastDonation);
    void removeDonor(int id);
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
    void rankTopConnectors() const;
    void displaySupplyStats() const;
    void loadDemoNetwork();
};

#endif
