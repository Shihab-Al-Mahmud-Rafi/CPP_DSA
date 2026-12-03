#ifndef LINKEDSTACK_H
#define LINKEDSTACK_H

struct StackNode {
    int value;
    StackNode* next;
};

class LinkedStack {
private:
    StackNode* top;

public:
    LinkedStack();
    ~LinkedStack();

    // Prevent shallow copying of raw heap pointers.
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    bool isEmpty() const;
    void push(int value);
    int pop();
};

#endif