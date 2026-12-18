 
 
 
 
 
 
 
 
 
 
 
 
 
 
#ifndef RESOURCEMANAGEMENT_HPP
#define RESOURCEMANAGEMENT_HPP

#include "Resource.hpp"

#include <string>

struct SystemContext;    

class ResourceManager {
public:
    static const int MAX_RES = 20;

    ResourceManager();
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    int size() const;
    Resource* at(int i);                                   
    Resource* find(const std::string& id);                 
    static bool suitable(ServiceType s, ResourceType t);   
    std::string nextId(ResourceType t);                    

     
    Resource* add(ResourceType t, const std::string& location, ResourceStatus st, int handled,
                  const std::string& forcedId, std::string& err);

    Resource* assignNext(ServiceType s, const std::string& reqId, const std::string& parcelId);    
    bool assignTo(Resource* r, ServiceType s, const std::string& reqId, const std::string& parcelId,
                  std::string& err);                                                                
    void release(Resource* r, bool countTransaction);
    std::string unavailableReason(ServiceType s);
    int countByStatus(ResourceStatus st) const;

    void displayAll() const;
    void displayAvailability() const;
    void displayUtilisation() const;
    void displayRing() const;

private:
    Resource res[MAX_RES];
    int n;
    CircularQueue ring;

    static const char* prefixFor(ResourceType t);
};

 
void requeueFromResource(SystemContext& ctx, Resource* r);

 
void runResourceMenu(SystemContext& ctx);

#endif
