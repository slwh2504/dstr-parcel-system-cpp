 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef SERVICEREQUEST_HPP
#define SERVICEREQUEST_HPP

#include "Common.hpp"

#include <string>

struct ServiceRequest {
    std::string id;               
    std::string parcelId;
    std::string recipientId;
    std::string recipientName;
    ServiceType service;
    std::string reqTime;
    RequestStatus status;
    std::string resourceId;       
    int seq;                      

    ServiceRequest();
};

int priorityRank(ServiceType s);                          
void printRequestHeader(bool withRank);
void printRequestRow(const ServiceRequest& r, int rank);  

 
class RequestStore {
public:
    RequestStore();
    ~RequestStore();
    RequestStore(const RequestStore&) = delete;
    RequestStore& operator=(const RequestStore&) = delete;

    ServiceRequest* add(const ServiceRequest& r);
    ServiceRequest* find(const std::string& id) const;
    ServiceRequest* findActiveForParcel(const std::string& parcelId) const;    
    ServiceRequest* at(int index) const;                                       
    int size() const;
    int countByStatus(RequestStatus s) const;
    void updateRecipientName(const std::string& parcelId, const std::string& name);
    int displayByStatus(RequestStatus s) const;
    int displayAll() const;

private:
    struct Node {
        ServiceRequest r;
        Node* next;
        explicit Node(const ServiceRequest& x) : r(x), next(0) {}
    };
    Node* head;
    Node* tail;
    int count;
};

#endif
