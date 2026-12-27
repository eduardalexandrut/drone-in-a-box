//
// Created by aedua on 12/2/2026.
//

#ifndef DRONE_IN_A_BOX_FIXEDQUEUE_H
#define DRONE_IN_A_BOX_FIXEDQUEUE_H

// First-in first-out queue with a fixed capacity: no dynamic memory.
template <typename T, int CAPACITY>
class FixedQueue {
public:
    // Adds an item at the end. Returns false (and counts it) if the queue is full.
    bool push(const T& item) {
        if (count == CAPACITY) {
            dropped++;
            return false;
        }
        items[(head + count) % CAPACITY] = item;
        count++;
        return true;
    }

    // Takes the oldest item. Returns false if the queue is empty.
    bool pop(T& out) {
        if (count == 0) {
            return false;
        }
        out = items[head];
        head = (head + 1) % CAPACITY;
        count--;
        return true;
    }

    bool peek(T& out)
    {
        if (count == 0)
        {
            return false;
        }
        out = items[head];
        return true;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    int getDropped() const { return dropped; }

private:
    T items[CAPACITY] = {};
    int head = 0;
    int count = 0;
    int dropped = 0;
};

#endif //DRONE_IN_A_BOX_FIXEDQUEUE_H
