
#ifndef PARCELSYSTEM_HPP
#define PARCELSYSTEM_HPP

#include "ActivityLog.hpp"
#include "Parcel.hpp"
#include "ParcelProcessing.hpp"
#include "ParcelTree.hpp"
#include "Resource.hpp"
#include "ResourceManagement.hpp"
#include "ServiceManagement.hpp"
#include "ServiceRequest.hpp"

#include <fstream>
#include <string>

struct SystemContext {
    ParcelTree      parcels;      
    IdQueue         intake;       
    RequestStore    requests;     
    RequestHeap     heap;         
    ResourceManager resources;    
    ActivityLog     history;      

    std::string staffId;          
    int parcelCounter;            
    int requestCounter;           
    int requestSeq;               

    SystemContext();
};

class ParcelSystem {
public:
    ParcelSystem();
    void run();

private:
    SystemContext ctx;
    std::string dataPrefix;       

    bool openData(const std::string& name, std::ifstream& f);
    void loadParcels();
    void loadResources();
    void loadRequests();
    void loadActivities();
    void loadData();
    bool saveData();
    void dashboard();
};

#endif
