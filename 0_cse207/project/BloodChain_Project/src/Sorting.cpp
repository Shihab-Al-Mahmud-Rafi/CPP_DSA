#include "../include/Sorting.h"

using namespace std;

static bool isHigherPriorityScore(const DonorScore& a, const DonorScore& b) {
    if (a.score != b.score) {
        return a.score > b.score;
    }
    return a.donorId < b.donorId;
}

void quickSort(DonorScore scores[], int low, int high) {
    if (low >= high) {
        return;
    }

    DonorScore pivot = scores[high];
    int i = low - 1;

    // Sort in descending order of score, breaking ties by lower donorId.
    for (int j = low; j < high; j++) {
        if (isHigherPriorityScore(scores[j], pivot)) {
            i++;
            DonorScore temp = scores[i];
            scores[i] = scores[j];
            scores[j] = temp;
        }
    }

    DonorScore temp = scores[i + 1];
    scores[i + 1] = scores[high];
    scores[high] = temp;

    int pivotIndex = i + 1;
    quickSort(scores, low, pivotIndex - 1);
    quickSort(scores, pivotIndex + 1, high);
}

static bool shouldEmergencyMatchComeFirst(const EmergencyMatch& a, const EmergencyMatch& b) {
    // 1. Local/preferred area donors take top priority.
    if (a.isAreaMatch != b.isAreaMatch) {
        return a.isAreaMatch;
    }
    // 2. Shorter trust hop distance comes next.
    if (a.distance != b.distance) {
        return a.distance < b.distance;
    }
    // 3. Exact blood group match ranks ahead of compatible-only match.
    if (a.isExactBlood != b.isExactBlood) {
        return a.isExactBlood;
    }
    // 4. Deterministic tie-break by donor ID.
    return a.donorId < b.donorId;
}

void bubbleSortEmergencyMatches(EmergencyMatch matches[], int count) {
    for (int i = 0; i < count - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < count - i - 1; j++) {
            if (shouldEmergencyMatchComeFirst(matches[j + 1], matches[j])) {
                EmergencyMatch temp = matches[j];
                matches[j] = matches[j + 1];
                matches[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

void bubbleSortDonorsById(vector<Donor>& donors) {
    int count = (int)donors.size();
    for (int i = 0; i < count - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < count - i - 1; j++) {
            if (donors[j].id > donors[j + 1].id) {
                Donor temp = donors[j];
                donors[j] = donors[j + 1];
                donors[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}