
#ifndef ACTIVITYLOG_HPP
#define ACTIVITYLOG_HPP

#include "Common.hpp"

#include <string>

struct SystemContext;    

struct Activity {
    std::string id;            
    std::string parcelId;
    std::string requestId;     
    std::string resourceId;    
    ActivityType type;
    std::string time;
    std::string prev;          
    std::string next;          
    std::string staffId;
    std::string field;         
    bool reversed;             
    Activity* link;            

    Activity();
};

bool isReversible(const Activity& a);    

void printActivityHeader();
void printActivityRow(const Activity& a);

class ActivityLog {
public:
    ActivityLog();
    ~ActivityLog();
    ActivityLog(const ActivityLog&) = delete;
    ActivityLog& operator=(const ActivityLog&) = delete;

    int  size() const;
    bool empty() const;

     
    Activity* record(ActivityType t, const std::string& parcelId, const std::string& requestId,
                     const std::string& resourceId, const std::string& prev, const std::string& next,
                     const std::string& staff, const std::string& field);

     
    Activity* addLoaded(const Activity& src);

    Activity* first() const;                                    
    Activity* find(const std::string& id) const;
    bool hasAnyForParcel(const std::string& parcelId) const;
    Activity* latestForParcel(const std::string& parcelId) const;    
    Activity* peekTop() const;                                  
    void markReversed(Activity* target);                        

    int displayRecent(int limit) const;                         
    int displayTrace(const std::string& parcelId) const;        

private:
    struct StackNode {
        Activity* a;
        StackNode* next;
        StackNode(Activity* x, StackNode* n) : a(x), next(n) {}
    };
    Activity* head;
    Activity* tail;
    StackNode* top;
    int count;
    int seq;
};

 
void logActivity(SystemContext& ctx, ActivityType t, const std::string& parcelId, const std::string& requestId,
                 const std::string& resourceId, const std::string& prev, const std::string& next,
                 const std::string& field = "");

 
void runActivityMenu(SystemContext& ctx);

#endif
