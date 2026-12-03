#include "../include/LinkedStack.h"

LinkedStack::LinkedStack() {
    top = nullptr;
}

LinkedStack::~LinkedStack() {
    while (!isEmpty()) {
        pop();
    }
}

bool LinkedStack::isEmpty() const {
    return top == nullptr;
}

void LinkedStack::push(int value) {
    StackNode* newNode = new StackNode;
    newNode->value = value;
    newNode->next = top;
    top = newNode;
}

int LinkedStack::pop() {
    if (isEmpty()) {
        return -1;
    }

    StackNode* temp = top;
    int removedValue = temp->value;

    top = top->next;
    delete temp;
    return removedValue;
}