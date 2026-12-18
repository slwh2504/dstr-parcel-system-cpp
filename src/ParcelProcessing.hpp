
#ifndef PARCELPROCESSING_HPP
#define PARCELPROCESSING_HPP

#include "Parcel.hpp"

#include <string>

struct SystemContext;    
class ParcelTree;

class IdQueue {
public:
    IdQueue();
    ~IdQueue();
    IdQueue(const IdQueue&) = delete;
    IdQueue& operator=(const IdQueue&) = delete;

    bool empty() const;
    int  size() const;

    void enqueue(const std::string& id);           
    bool dequeue(std::string& out);                
    bool peek(std::string& out) const;             
    bool contains(const std::string& id) const;    
    bool removeId(const std::string& id);          
    std::string idAt(int position) const;          
    void display(const ParcelTree& tree) const;    

private:
    struct Node {
        std::string id;
        Node* next;
        explicit Node(const std::string& s) : id(s), next(0) {}
    };
    Node* frontNode;
    Node* rearNode;
    int count;
};

 
Parcel* askParcel(SystemContext& ctx, const std::string& prompt);    
void showParcelDetails(SystemContext& ctx, Parcel* p);
void syncIntake(SystemContext& ctx, Parcel* p);    
void registerParcel(SystemContext& ctx);           
void searchParcel(SystemContext& ctx);             
void updateParcel(SystemContext& ctx);             
void removeParcel(SystemContext& ctx);             

 
void runParcelProcessingMenu(SystemContext& ctx);

#endif
