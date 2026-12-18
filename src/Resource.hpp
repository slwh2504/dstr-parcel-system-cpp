 
 
 
 
 
 
 
 
 
 
 
 
#ifndef RESOURCE_HPP
#define RESOURCE_HPP

#include "Common.hpp"

#include <string>

struct Resource {
    std::string id;               
    ResourceType type;
    std::string location;
    ResourceStatus status;
    std::string currentRequest;   
    std::string currentParcel;    
    int handled;                  

    Resource();
};

class CircularQueue {
public:
    explicit CircularQueue(int capacity);
    ~CircularQueue();
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    bool isEmpty() const;
    bool isFull() const;
    int  size() const;
    bool enqueue(int value);        
    bool dequeue(int& value);       
    int  at(int i) const;           

private:
    int* data;
    int cap;
    int frontIdx;
    int count;
};

#endif
