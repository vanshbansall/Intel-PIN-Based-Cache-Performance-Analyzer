#include <iostream>

struct Node {
    int data;
    Node* next;
    Node(int d) : data(d), next(nullptr) {}
};
__attribute__((noinline))
void linkedListTraversal(Node* head) {
    Node* curr = head;
    while (curr != nullptr) {
        curr->data += 1; // Poor spatial locality due to heap fragmentation
        curr = curr->next;
    }
}

int main() {
    Node* head = new Node(0);
    Node* curr = head;
    for(int i = 1; i < 100000; i++) {
        curr->next = new Node(i);
        curr = curr->next;
    }
    linkedListTraversal(head);
    return 0;
}