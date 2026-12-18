
#ifndef COMMON_HPP
#define COMMON_HPP

#include <cstddef>
#include <string>

 
enum ParcelType { PT_STANDARD, PT_LARGE, PT_FRAGILE, PT_DOCUMENT, PT_SPECIAL, PT_COUNT };

enum ParcelStatus {
    PS_RECEIVED, PS_PENDING, PS_PROCESSING, PS_READY, PS_OUT_FOR_DELIVERY,
    PS_COLLECTED, PS_RETURNED, PS_MISSING, PS_CANCELLED, PS_ON_HOLD, PS_COUNT
};

enum ServiceType { SV_COLLECTION, SV_DELIVERY, SV_SPECIAL, SV_RETURN, SV_REDELIVERY, SV_COUNT };

enum RequestStatus { RS_PENDING, RS_PROCESSING, RS_COMPLETED, RS_CANCELLED, RS_RETURNED, RS_COUNT };

enum ResourceType { RT_COUNTER, RT_DELIVERY_DESK, RT_SPECIAL_COUNTER, RT_PERSONNEL, RT_COUNT };

enum ResourceStatus { RES_AVAILABLE, RES_OCCUPIED, RES_UNAVAILABLE, RES_MAINTENANCE, RES_COUNT };

enum ActivityType {
    AT_REGISTRATION, AT_PARCEL_UPDATE, AT_REQUEST_CREATION, AT_RESOURCE_ASSIGNMENT,
    AT_STATUS_CHANGE, AT_COLLECTION_CONFIRM, AT_CANCELLATION, AT_RETURN_PROCESSING, AT_COUNT
};

 
extern const char* const PARCEL_TYPE_NAMES[PT_COUNT];
extern const char* const PARCEL_STATUS_NAMES[PS_COUNT];
extern const char* const SERVICE_NAMES[SV_COUNT];
extern const char* const REQUEST_STATUS_NAMES[RS_COUNT];
extern const char* const RESOURCE_TYPE_NAMES[RT_COUNT];
extern const char* const RESOURCE_STATUS_NAMES[RES_COUNT];
extern const char* const ACTIVITY_NAMES[AT_COUNT];

std::string toStr(ParcelType t);
std::string toStr(ParcelStatus s);
std::string toStr(ServiceType s);
std::string toStr(RequestStatus s);
std::string toStr(ResourceType t);
std::string toStr(ResourceStatus s);
std::string toStr(ActivityType t);

bool parseParcelType(const std::string& s, ParcelType& out);
bool parseParcelStatus(const std::string& s, ParcelStatus& out);
bool parseServiceType(const std::string& s, ServiceType& out);
bool parseRequestStatus(const std::string& s, RequestStatus& out);
bool parseResourceType(const std::string& s, ResourceType& out);
bool parseResourceStatus(const std::string& s, ResourceStatus& out);
bool parseActivityType(const std::string& s, ActivityType& out);

 
std::string trim(const std::string& s);
std::string toLower(std::string s);
std::string toUpper(std::string s);
bool isDigitChar(char c);
bool isUpperChar(char c);
bool isLetterChar(char c);
bool isAllDigits(const std::string& s);
std::string fit(const std::string& s, std::size_t width);    

 
int splitCSV(const std::string& line, std::string out[], int maxFields);

 
std::string makeId(const std::string& prefix, int number, int width);    
int idNumber(const std::string& id, std::size_t prefixLen);               

 
bool validParcelId(const std::string& s);       
bool validRequestId(const std::string& s);      
bool validResourceId(const std::string& s);     
bool validRecipientId(const std::string& s);    
bool validPersonName(const std::string& s);
bool validFreeText(const std::string& s, std::size_t minLen, std::size_t maxLen);

 
std::string nowString();                         

 
std::string readLine(const std::string& prompt);
int readInt(const std::string& prompt, int lo, int hi);
bool confirmAction(const std::string& prompt);
void waitEnter();
void banner(const std::string& title);

 
bool isFinalParcelStatus(ParcelStatus s);                        
bool validParcelTransition(ParcelStatus from, ParcelStatus to);   

#endif
