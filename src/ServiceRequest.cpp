 
 
 
#include "ServiceRequest.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

ServiceRequest::ServiceRequest() : service(SV_COLLECTION), status(RS_PENDING), seq(0) {}

int priorityRank(ServiceType s) {
    switch (s) {
    case SV_SPECIAL:     return 1;
    case SV_RETURN:      return 2;
    case SV_REDELIVERY:  return 3;
    case SV_DELIVERY:    return 4;
    default:             return 5;    
    }
}

void printRequestHeader(bool withRank) {
    if (withRank) cout << left << setw(5) << "Rank";
    cout << left << setw(8) << "ReqID" << setw(8) << "Parcel" << setw(10) << "RecipID"
         << setw(20) << "Recipient" << setw(22) << "Service" << setw(20) << "Requested"
         << setw(12) << "Status" << "Resource\n";
    cout << string(withRank ? 112 : 107, '-') << "\n";
}

void printRequestRow(const ServiceRequest& r, int rank) {
    if (rank > 0) cout << left << setw(5) << rank;
    cout << left << setw(8) << r.id << setw(8) << r.parcelId << setw(10) << r.recipientId
         << setw(20) << fit(r.recipientName, 19) << setw(22) << toStr(r.service)
         << setw(20) << fit(r.reqTime, 19) << setw(12) << toStr(r.status)
         << (r.resourceId.empty() ? "-" : r.resourceId) << "\n";
}

 
RequestStore::RequestStore() : head(0), tail(0), count(0) {}

RequestStore::~RequestStore() {
    while (head) { Node* n = head; head = head->next; delete n; }
}

ServiceRequest* RequestStore::add(const ServiceRequest& r) {
    Node* n = new Node(r);
    if (!tail) head = tail = n; else { tail->next = n; tail = n; }
    ++count;
    return &n->r;
}

ServiceRequest* RequestStore::find(const string& id) const {
    for (Node* c = head; c; c = c->next) if (c->r.id == id) return &c->r;
    return 0;
}

ServiceRequest* RequestStore::findActiveForParcel(const string& parcelId) const {
    for (Node* c = head; c; c = c->next)
        if (c->r.parcelId == parcelId && (c->r.status == RS_PENDING || c->r.status == RS_PROCESSING))
            return &c->r;
    return 0;
}

ServiceRequest* RequestStore::at(int index) const {
    int i = 0;
    for (Node* c = head; c; c = c->next, ++i) if (i == index) return &c->r;
    return 0;
}

int RequestStore::size() const { return count; }

int RequestStore::countByStatus(RequestStatus s) const {
    int n = 0;
    for (Node* c = head; c; c = c->next) if (c->r.status == s) ++n;
    return n;
}

void RequestStore::updateRecipientName(const string& parcelId, const string& name) {
    for (Node* c = head; c; c = c->next) if (c->r.parcelId == parcelId) c->r.recipientName = name;
}

int RequestStore::displayByStatus(RequestStatus s) const {
    int n = 0;
    printRequestHeader(false);
    for (Node* c = head; c; c = c->next)
        if (c->r.status == s) { printRequestRow(c->r, -1); ++n; }
    return n;
}

int RequestStore::displayAll() const {
    printRequestHeader(false);
    int n = 0;
    for (Node* c = head; c; c = c->next) { printRequestRow(c->r, -1); ++n; }
    return n;
}
