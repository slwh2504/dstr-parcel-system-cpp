 
 
 
#include "Resource.hpp"

Resource::Resource() : type(RT_COUNTER), status(RES_AVAILABLE), handled(0) {}

CircularQueue::CircularQueue(int capacity)
    : data(new int[capacity]), cap(capacity), frontIdx(0), count(0) {}

CircularQueue::~CircularQueue() { delete[] data; }

bool CircularQueue::isEmpty() const { return count == 0; }
bool CircularQueue::isFull() const { return count == cap; }
int  CircularQueue::size() const { return count; }

bool CircularQueue::enqueue(int value) {
    if (isFull()) return false;
    data[(frontIdx + count) % cap] = value;       
    ++count;
    return true;
}

bool CircularQueue::dequeue(int& value) {
    if (isEmpty()) return false;
    value = data[frontIdx];
    frontIdx = (frontIdx + 1) % cap;              
    --count;
    return true;
}

int CircularQueue::at(int i) const {
    return data[(frontIdx + i) % cap];
}
