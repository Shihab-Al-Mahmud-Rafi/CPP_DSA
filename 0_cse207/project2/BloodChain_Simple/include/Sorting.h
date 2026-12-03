#ifndef SORTING_H
#define SORTING_H

struct DonorScore {
    int donorId;
    int contactsCount;
};

struct EmergencyMatch {
    int donorIndex;
    int distance;
    bool sameArea;
    bool exactBlood;
};

void quickSortByContacts(DonorScore arr[], int low, int high);
void sortEmergencyMatches(EmergencyMatch arr[], int count);

#endif
