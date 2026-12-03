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

    bool isEmpty() const;
    void push(int value);
    int pop();
};

#endif
