#include "../include/LinkedQueue.h"

LinkedQueue::LinkedQueue() {
    front = nullptr;
    rear = nullptr;
}

LinkedQueue::~LinkedQueue() {
    while (!isEmpty()) {
        dequeue();
    }
}

bool LinkedQueue::isEmpty() const {
    return front == nullptr;
}

void LinkedQueue::enqueue(int value) {
    QueueNode* newNode = new QueueNode;
    newNode->value = value;
    newNode->next = nullptr;

    if (isEmpty()) {
        front = newNode;
        rear = newNode;
    } else {
        rear->next = newNode;
        rear = newNode;
    }
}

int LinkedQueue::dequeue() {
    if (isEmpty()) {
        return -1;
    }

    QueueNode* temp = front;
    int removedValue = temp->value;

    front = front->next;
    if (front == nullptr) {
        rear = nullptr;
    }

    delete temp;
    return removedValue;
}