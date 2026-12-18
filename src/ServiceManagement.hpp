 
 
 
 
 
 
 
 
 
 
#ifndef SERVICEMANAGEMENT_HPP
#define SERVICEMANAGEMENT_HPP

#include "Parcel.hpp"
#include "ServiceRequest.hpp"

#include <string>

struct SystemContext;    
struct Resource;         

class RequestHeap {
public:
    RequestHeap();
    ~RequestHeap();
    RequestHeap(const RequestHeap&) = delete;
    RequestHeap& operator=(const RequestHeap&) = delete;

    bool empty() const;
    int  size() const;
    void insert(ServiceRequest* r);                  
    ServiceRequest* peek() const;                    
    ServiceRequest* extractMin();                    
    bool contains(const std::string& id) const;      
    bool removeById(const std::string& id);          
    void displayOrdered() const;                     

private:
    ServiceRequest** a;
    int cap;
    int n;

    static bool before(const ServiceRequest* x, const ServiceRequest* y);
    static void siftUp(ServiceRequest** arr, int i);
    static void siftDown(ServiceRequest** arr, int size, int i);
    void grow();
};

 
bool canCreateRequest(SystemContext& ctx, Parcel* p, ServiceType s, std::string& why);
ServiceRequest* createRequest(SystemContext& ctx, Parcel* p, ServiceType s);     
void retireRequest(SystemContext& ctx, ServiceRequest* rq, RequestStatus fin);   
void startProcessing(SystemContext& ctx, ServiceRequest* rq, Resource* r);       

 
void runServiceMenu(SystemContext& ctx);

#endif
