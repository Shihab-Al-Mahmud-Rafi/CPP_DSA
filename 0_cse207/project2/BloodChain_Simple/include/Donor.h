#ifndef DONOR_H
#define DONOR_H

#include <string>

struct ConnectionNode {
    int donorId;
    ConnectionNode* next;
};

struct Donor {
    int id;
    std::string name;
    std::string bloodGroup;
    std::string area;
    std::string phone;
    bool isAvailable;
    int daysSinceLastDonation; // -1 = never donated, >= 90 = eligible after cooldown
    ConnectionNode* head;
};

#endif
