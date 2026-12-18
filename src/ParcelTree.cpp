 
 
 
#include "ParcelTree.hpp"

#include "ParcelProcessing.hpp"
#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

 
 
 
ParcelTree::ParcelTree() : root(0), count(0), lastRemoveCase(0) {}

ParcelTree::~ParcelTree() { destroy(root); }

ParcelTree::Node* ParcelTree::insertNode(Node* n, const Parcel& p, bool& ok) {
    if (!n) { ok = true; ++count; return new Node(p); }
    if (p.id < n->data.id)      n->left  = insertNode(n->left, p, ok);
    else if (p.id > n->data.id) n->right = insertNode(n->right, p, ok);
    else ok = false;                                        
    return n;
}

ParcelTree::Node* ParcelTree::removeNode(Node* n, const string& id, bool& ok) {
    if (!n) { ok = false; return 0; }
    if (id < n->data.id)      n->left  = removeNode(n->left, id, ok);
    else if (id > n->data.id) n->right = removeNode(n->right, id, ok);
    else {
        ok = true;
        if (!n->left && !n->right) {                        
            lastRemoveCase = 0; delete n; --count; return 0;
        }
        if (!n->left) {                                     
            lastRemoveCase = 1; Node* r = n->right; delete n; --count; return r;
        }
        if (!n->right) {                                    
            lastRemoveCase = 1; Node* l = n->left; delete n; --count; return l;
        }
         
        Node* s = n->right;
        while (s->left) s = s->left;
        n->data = s->data;
        bool tmp;
        n->right = removeNode(n->right, n->data.id, tmp);
        lastRemoveCase = 2;
    }
    return n;
}

bool ParcelTree::insert(const Parcel& p) {
    bool ok = false;
    root = insertNode(root, p, ok);
    return ok;
}

Parcel* ParcelTree::search(const string& id) const {
    Node* cur = root;
    while (cur) {
        if (id == cur->data.id) return &cur->data;
        cur = (id < cur->data.id) ? cur->left : cur->right;
    }
    return 0;
}

bool ParcelTree::remove(const string& id) {
    bool ok = false;
    root = removeNode(root, id, ok);
    return ok;
}

int  ParcelTree::removeCase() const { return lastRemoveCase; }
bool ParcelTree::empty() const { return root == 0; }
int  ParcelTree::size() const { return count; }
int  ParcelTree::height() const { return heightOf(root); }
int  ParcelTree::countByStatus(ParcelStatus s) const { return countStatus(root, s); }

 
void ParcelTree::inOrder(Node* n, int& c) const {
    if (!n) return;
    inOrder(n->left, c); printParcelRow(n->data); ++c; inOrder(n->right, c);
}
void ParcelTree::preOrder(Node* n, int& c) const {
    if (!n) return;
    printParcelRow(n->data); ++c; preOrder(n->left, c); preOrder(n->right, c);
}
void ParcelTree::postOrder(Node* n, int& c) const {
    if (!n) return;
    postOrder(n->left, c); postOrder(n->right, c); printParcelRow(n->data); ++c;
}

int ParcelTree::displayInOrder() const   { int c = 0; printParcelHeader(); inOrder(root, c);   return c; }
int ParcelTree::displayPreOrder() const  { int c = 0; printParcelHeader(); preOrder(root, c);  return c; }
int ParcelTree::displayPostOrder() const { int c = 0; printParcelHeader(); postOrder(root, c); return c; }

 
 
bool ParcelTree::matches(const Parcel& p, int mode, const string& key) {
    switch (mode) {
    case 0:  return toLower(toStr(p.status)) == toLower(key);
    case 1:  return toLower(p.company) == toLower(key);
    case 2:  return toLower(toStr(p.type)) == toLower(key);
    default: return p.recipientId == key;
    }
}

void ParcelTree::scan(Node* n, int mode, const string& key, int& c) const {
    if (!n) return;
    scan(n->left, mode, key, c);
    if (matches(n->data, mode, key)) { printParcelRow(n->data); ++c; }
    scan(n->right, mode, key, c);
}

int ParcelTree::displayByStatus(ParcelStatus s) const {
    int c = 0; printParcelHeader(); scan(root, 0, toStr(s), c); return c;
}
int ParcelTree::displayByCompany(const string& company) const {
    int c = 0; printParcelHeader(); scan(root, 1, company, c); return c;
}
int ParcelTree::displayByCategory(ParcelType t) const {
    int c = 0; printParcelHeader(); scan(root, 2, toStr(t), c); return c;
}
int ParcelTree::displayByRecipient(const string& recipientId) const {
    int c = 0; printParcelHeader(); scan(root, 3, recipientId, c); return c;
}

 
void ParcelTree::sideways(Node* n, int depth) const {
    if (!n) return;
    sideways(n->right, depth + 1);
    cout << string(depth * 6, ' ') << n->data.id << " [" << fit(toStr(n->data.status), 10) << "]\n";
    sideways(n->left, depth + 1);
}

void ParcelTree::displayStructure() const {
    cout << "(root on the left, right subtree drawn above, left subtree below)\n";
    sideways(root, 0);
}

int ParcelTree::heightOf(Node* n) const {
    if (!n) return 0;
    int l = heightOf(n->left), r = heightOf(n->right);
    return 1 + (l > r ? l : r);
}

int ParcelTree::countStatus(Node* n, ParcelStatus s) const {
    if (!n) return 0;
    return (n->data.status == s ? 1 : 0) + countStatus(n->left, s) + countStatus(n->right, s);
}

void ParcelTree::destroy(Node* n) {
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

 
 
ParcelTree::Node* ParcelTree::buildBalanced(const Parcel* arr, int lo, int hi) {
    if (lo >= hi) return 0;
    int mid = (lo + hi) / 2;
    Node* n = new Node(arr[mid]);
    n->left = buildBalanced(arr, lo, mid);
    n->right = buildBalanced(arr, mid + 1, hi);
    ++count;
    return n;
}

void ParcelTree::collect(Node* n, Parcel* out, int& i) const {
    if (!n) return;
    collect(n->left, out, i);
    out[i++] = n->data;
    collect(n->right, out, i);
}

 
void ParcelTree::buildFromSorted(const Parcel* arr, int n) {
    destroy(root);
    root = 0;
    count = 0;
    root = buildBalanced(arr, 0, n);
}

void ParcelTree::rebalance() {
    if (count < 2) return;
    int n = count, i = 0;
    Parcel* tmp = new Parcel[n];
    collect(root, tmp, i);
    buildFromSorted(tmp, n);
    delete[] tmp;
}

int ParcelTree::copyInOrder(Parcel* out) const {
    int i = 0;
    collect(root, out, i);
    return i;
}

 
 
 
static void searchByKey(SystemContext& ctx) {
    banner("Search by Organisation Key");
    if (ctx.parcels.empty()) { cout << "  The parcel structure is empty.\n"; return; }
    cout << "  1. Delivery company\n  2. Parcel category\n  3. Recipient ID\n  0. Back\n";
    int c = readInt("Choose (0-3): ", 0, 3);
    int n = 0;
    if (c == 1) {
        string co = readLine("Company name: ");
        n = ctx.parcels.displayByCompany(co);
    } else if (c == 2) {
        ParcelType t = chooseParcelType();
        n = ctx.parcels.displayByCategory(t);
    } else if (c == 3) {
        string rid = toUpper(readLine("Recipient ID: "));
        if (!validRecipientId(rid)) { cout << "  Invalid Recipient ID.\n"; return; }
        n = ctx.parcels.displayByRecipient(rid);
    } else return;
    if (n == 0) cout << "  No matching parcel records found.\n";
    else cout << "\n  " << n << " record(s) found.\n";
}

static void traverseMenu(SystemContext& ctx) {
    banner("Display / Traverse Parcel Records");
    if (ctx.parcels.empty()) { cout << "  The parcel structure is empty.\n"; return; }
    cout << "  1. In-order   (Left, Node, Right) - sorted list by Parcel ID\n"
         << "  2. Pre-order  (Node, Left, Right) - copy / rebuild the tree shape\n"
         << "  3. Post-order (Left, Right, Node) - safe order for deleting all nodes\n  0. Back\n";
    int c = readInt("Choose (0-3): ", 0, 3);
    if (c == 1) {
        cout << "\n  In-order is used for reports because a BST's in-order visit is automatically sorted by key.\n\n";
        ctx.parcels.displayInOrder();
    } else if (c == 2) {
        cout << "\n  Pre-order visits each parent before its children (useful to clone the structure).\n\n";
        ctx.parcels.displayPreOrder();
    } else if (c == 3) {
        cout << "\n  Post-order visits children before the parent (used when freeing the tree).\n\n";
        ctx.parcels.displayPostOrder();
    }
}

static void treeStructure(SystemContext& ctx) {
    banner("Parcel Organisation Structure");
    if (ctx.parcels.empty()) { cout << "  The parcel structure is empty.\n"; return; }
    ctx.parcels.displayStructure();
    cout << "\n  Records: " << ctx.parcels.size() << "   Height: " << ctx.parcels.height() << "\n";
}

static void rebalanceTree(SystemContext& ctx) {
    banner("Rebalance Parcel Tree");
    if (ctx.parcels.empty()) { cout << "  The parcel structure is empty.\n"; return; }
    int before = ctx.parcels.height();
    ctx.parcels.rebalance();
    cout << "  Tree rebuilt from its sorted order. Height: " << before << " -> " << ctx.parcels.height()
         << " (" << ctx.parcels.size() << " records).\n";
}

void runParcelTreeMenu(SystemContext& ctx) {
    while (true) {
        banner("TASK 5 - Parcel Category Organisation");
        cout << "  1. Insert a new parcel record\n  2. Search a parcel by Parcel ID\n  3. Search by company / category / recipient\n"
             << "  4. Display / traverse records (in-order, pre-order, post-order)\n  5. View tree structure and statistics\n"
             << "  6. Update a parcel record\n  7. Delete a parcel record\n  8. Rebalance the tree\n  0. Back\n";
        int c = readInt("Choose (0-8): ", 0, 8);
        if (c == 0) return;
        switch (c) {
        case 1: registerParcel(ctx); break;
        case 2: searchParcel(ctx); break;
        case 3: searchByKey(ctx); break;
        case 4: traverseMenu(ctx); break;
        case 5: treeStructure(ctx); break;
        case 6: updateParcel(ctx); break;
        case 7: removeParcel(ctx); break;
        case 8: rebalanceTree(ctx); break;
        }
        waitEnter();
    }
}
