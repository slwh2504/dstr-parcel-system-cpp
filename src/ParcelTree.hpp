
#ifndef PARCELTREE_HPP
#define PARCELTREE_HPP

#include "Parcel.hpp"

struct SystemContext;    

class ParcelTree {
public:
    ParcelTree();
    ~ParcelTree();
    ParcelTree(const ParcelTree&) = delete;
    ParcelTree& operator=(const ParcelTree&) = delete;

     
    bool insert(const Parcel& p);                     
    Parcel* search(const std::string& id) const;      
    bool remove(const std::string& id);               
    int  removeCase() const;                          

    bool empty() const;
    int  size() const;
    int  height() const;
    int  countByStatus(ParcelStatus s) const;

     
    int displayInOrder() const;
    int displayPreOrder() const;
    int displayPostOrder() const;

     
    int displayByStatus(ParcelStatus s) const;
    int displayByCompany(const std::string& company) const;
    int displayByCategory(ParcelType t) const;
    int displayByRecipient(const std::string& recipientId) const;

    void displayStructure() const;                    

     
    void buildFromSorted(const Parcel* arr, int n);   
    void rebalance();                                 
    int  copyInOrder(Parcel* out) const;              

private:
    struct Node {
        Parcel data;
        Node* left;
        Node* right;
        explicit Node(const Parcel& p) : data(p), left(0), right(0) {}
    };

    Node* root;
    int count;
    int lastRemoveCase;

    Node* insertNode(Node* n, const Parcel& p, bool& ok);
    Node* removeNode(Node* n, const std::string& id, bool& ok);
    void inOrder(Node* n, int& c) const;
    void preOrder(Node* n, int& c) const;
    void postOrder(Node* n, int& c) const;
    static bool matches(const Parcel& p, int mode, const std::string& key);
    void scan(Node* n, int mode, const std::string& key, int& c) const;
    void sideways(Node* n, int depth) const;
    int  heightOf(Node* n) const;
    int  countStatus(Node* n, ParcelStatus s) const;
    void destroy(Node* n);
    Node* buildBalanced(const Parcel* arr, int lo, int hi);
    void collect(Node* n, Parcel* out, int& i) const;
};

 
void runParcelTreeMenu(SystemContext& ctx);

#endif
