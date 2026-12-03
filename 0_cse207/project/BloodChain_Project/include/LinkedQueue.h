#ifndef LINKEDQUEUE_H
#define LINKEDQUEUE_H

struct QueueNode {
    int value;
    QueueNode* next;
};

class LinkedQueue {
private:
    QueueNode* front;
    QueueNode* rear;

public:
    LinkedQueue();
    ~LinkedQueue();

    // Prevent shallow copying of raw heap pointers.
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    bool isEmpty() const;
    void enqueue(int value);
    int dequeue();
};

#endif