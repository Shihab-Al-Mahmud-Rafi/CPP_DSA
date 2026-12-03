#ifndef SORTING_H
#define SORTING_H

#include <vector>
#include "Donor.h"

struct DonorScore {
    int donorId;
    int score;
};

struct EmergencyMatch {
    int donorIndex;
    int donorId;
    int distance;
    bool isAreaMatch;
    bool isExactBlood;
};

void quickSort(DonorScore scores[], int low, int high);
void bubbleSortEmergencyMatches(EmergencyMatch matches[], int count);
void bubbleSortDonorsById(std::vector<Donor>& donors);

#endif