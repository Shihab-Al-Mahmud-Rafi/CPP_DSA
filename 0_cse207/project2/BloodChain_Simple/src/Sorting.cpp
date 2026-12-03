#include "../include/Sorting.h"

void quickSortByContacts(DonorScore arr[], int low, int high) {
    if (low >= high) {
        return;
    }

    int pivot = arr[high].contactsCount;
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (arr[j].contactsCount >= pivot) {
            i++;
            DonorScore temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }
    }

    DonorScore temp = arr[i + 1];
    arr[i + 1] = arr[high];
    arr[high] = temp;

    int pivotPos = i + 1;
    quickSortByContacts(arr, low, pivotPos - 1);
    quickSortByContacts(arr, pivotPos + 1, high);
}

static bool comesBefore(const EmergencyMatch& a, const EmergencyMatch& b) {
    if (a.sameArea != b.sameArea) {
        return a.sameArea; // Preferred / local area first
    }
    if (a.distance != b.distance) {
        return a.distance < b.distance; // Fewer trust hops first
    }
    if (a.exactBlood != b.exactBlood) {
        return a.exactBlood; // Exact blood match before compatible
    }
    return false;
}

void sortEmergencyMatches(EmergencyMatch arr[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (comesBefore(arr[j + 1], arr[j])) {
                EmergencyMatch temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}
