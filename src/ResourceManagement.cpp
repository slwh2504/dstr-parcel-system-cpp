 
 
 
#include "ResourceManagement.hpp"

#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

 
 
 
ResourceManager::ResourceManager() : n(0), ring(MAX_RES) {}

int ResourceManager::size() const { return n; }

Resource* ResourceManager::at(int i) { return (i >= 0 && i < n) ? &res[i] : 0; }

Resource* ResourceManager::find(const string& id) {
    for (int i = 0; i < n; ++i) if (res[i].id == id) return &res[i];
    return 0;
}

bool ResourceManager::suitable(ServiceType s, ResourceType t) {
    switch (s) {
    case SV_COLLECTION:  return t == RT_COUNTER;
    case SV_DELIVERY:
    case SV_REDELIVERY:  return t == RT_PERSONNEL || t == RT_DELIVERY_DESK;
    case SV_SPECIAL:     return t == RT_SPECIAL_COUNTER;
    default:             return t == RT_DELIVERY_DESK;    
    }
}

const char* ResourceManager::prefixFor(ResourceType t) {
    switch (t) {
    case RT_COUNTER:         return "CC";
    case RT_DELIVERY_DESK:   return "DD";
    case RT_SPECIAL_COUNTER: return "SC";
    default:                 return "DP";
    }
}

string ResourceManager::nextId(ResourceType t) {
    int mx = 0;
    for (int i = 0; i < n; ++i)
        if (res[i].type == t) { int v = idNumber(res[i].id, 2); if (v > mx) mx = v; }
    return makeId(prefixFor(t), mx + 1, 2);
}

Resource* ResourceManager::add(ResourceType t, const string& location, ResourceStatus st, int handled,
                               const string& forcedId, string& err) {
    if (n >= MAX_RES) { err = "Resource list is full (maximum " + to_string(MAX_RES) + ")."; return 0; }
    if (!validFreeText(location, 2, 30)) { err = "Invalid location (2-30 characters, no commas)."; return 0; }
    if (st == RES_OCCUPIED) { err = "A new resource cannot be registered as Occupied."; return 0; }
    string id = forcedId.empty() ? nextId(t) : toUpper(forcedId);
    if (!validResourceId(id)) { err = "Invalid Resource ID format."; return 0; }
    if (find(id)) { err = "Duplicate Resource ID " + id + "."; return 0; }
    res[n].id = id; res[n].type = t; res[n].location = location; res[n].status = st;
    res[n].handled = handled; res[n].currentRequest = ""; res[n].currentParcel = "";
    ring.enqueue(n);
    return &res[n++];
}

 
Resource* ResourceManager::assignNext(ServiceType s, const string& reqId, const string& parcelId) {
    int tries = ring.size();
    for (int i = 0; i < tries; ++i) {
        int idx;
        ring.dequeue(idx);
        ring.enqueue(idx);                                
        Resource& r = res[idx];
        if (r.status == RES_AVAILABLE && suitable(s, r.type)) {
            r.status = RES_OCCUPIED;
            r.currentRequest = reqId;
            r.currentParcel = parcelId;
            return &r;
        }
    }
    return 0;
}

 
bool ResourceManager::assignTo(Resource* r, ServiceType s, const string& reqId, const string& parcelId, string& err) {
    if (!r) { err = "Invalid Resource ID."; return false; }
    if (r->status == RES_OCCUPIED)    { err = "Resource " + r->id + " is already occupied (duplicate active assignment)."; return false; }
    if (r->status == RES_UNAVAILABLE) { err = "Resource " + r->id + " is Unavailable."; return false; }
    if (r->status == RES_MAINTENANCE) { err = "Resource " + r->id + " is under Maintenance."; return false; }
    if (!suitable(s, r->type)) {
        err = "Resource " + r->id + " (" + toStr(r->type) + ") is not suitable for " + toStr(s) + ".";
        return false;
    }
    r->status = RES_OCCUPIED;
    r->currentRequest = reqId;
    r->currentParcel = parcelId;
    return true;
}

 
void ResourceManager::release(Resource* r, bool countTransaction) {
    r->status = RES_AVAILABLE;
    r->currentRequest = "";
    r->currentParcel = "";
    if (countTransaction) ++r->handled;
}

string ResourceManager::unavailableReason(ServiceType s) {
    int total = 0, occupied = 0;
    for (int i = 0; i < n; ++i)
        if (suitable(s, res[i].type)) { ++total; if (res[i].status == RES_OCCUPIED) ++occupied; }
    if (total == 0) return "No resource of a suitable type is registered for " + toStr(s) + ".";
    if (occupied == total) return "All suitable resources are currently occupied.";
    return "Suitable resources are occupied, unavailable or under maintenance.";
}

int ResourceManager::countByStatus(ResourceStatus st) const {
    int c = 0;
    for (int i = 0; i < n; ++i) if (res[i].status == st) ++c;
    return c;
}

void ResourceManager::displayAll() const {
    cout << left << setw(7) << "ID" << setw(26) << "Type" << setw(22) << "Location"
         << setw(14) << "Status" << setw(10) << "Request" << setw(9) << "Parcel" << "Handled\n"
         << string(96, '-') << "\n";
    for (int i = 0; i < n; ++i)
        cout << left << setw(7) << res[i].id << setw(26) << toStr(res[i].type)
             << setw(22) << fit(res[i].location, 21) << setw(14) << toStr(res[i].status)
             << setw(10) << (res[i].currentRequest.empty() ? "-" : res[i].currentRequest)
             << setw(9) << (res[i].currentParcel.empty() ? "-" : res[i].currentParcel)
             << res[i].handled << "\n";
}

void ResourceManager::displayAvailability() const {
    cout << "Available: " << countByStatus(RES_AVAILABLE) << "   Occupied: " << countByStatus(RES_OCCUPIED)
         << "   Unavailable: " << countByStatus(RES_UNAVAILABLE) << "   Maintenance: "
         << countByStatus(RES_MAINTENANCE) << "\n\n";
    displayAll();
}

void ResourceManager::displayUtilisation() const {
    int total = 0;
    for (int i = 0; i < n; ++i) total += res[i].handled;
    cout << left << setw(7) << "ID" << setw(26) << "Type" << setw(10) << "Handled" << setw(8) << "Share" << "Load\n"
         << string(70, '-') << "\n";
    for (int i = 0; i < n; ++i) {
        int pct = total ? (res[i].handled * 100) / total : 0;
        cout << left << setw(7) << res[i].id << setw(26) << toStr(res[i].type) << setw(10) << res[i].handled
             << setw(8) << (to_string(pct) + "%") << string(res[i].handled > 30 ? 30 : res[i].handled, '#') << "\n";
    }
    cout << "Total transactions handled: " << total << "\n";
}

 
void ResourceManager::displayRing() const {
    cout << "Rotation order (front -> rear): ";
    for (int i = 0; i < ring.size(); ++i) cout << res[ring.at(i)].id << (i + 1 < ring.size() ? " > " : "");
    cout << "\n";
}

 
 
 
 
void requeueFromResource(SystemContext& ctx, Resource* r) {
    string rid = r->currentRequest;
    ServiceRequest* rq = ctx.requests.find(rid);
    if (rq && rq->status == RS_PROCESSING) {
        rq->status = RS_PENDING;
        rq->resourceId = "";
        ctx.heap.insert(rq);
        Parcel* p = ctx.parcels.search(rq->parcelId);
        if (p && p->status != PS_PROCESSING && validParcelTransition(p->status, PS_PROCESSING)) {
            ParcelStatus prev = p->status;
            p->status = PS_PROCESSING;
            logActivity(ctx, AT_STATUS_CHANGE, p->id, rid, r->id, toStr(prev), toStr(p->status), "noundo");
        }
        cout << "  Request " << rid << " returned to the active queue (Pending).\n";
    }
    r->currentRequest = "";
    r->currentParcel = "";
}

static void registerResourceMenu(SystemContext& ctx) {
    banner("Register Resource");
    cout << "Resource type:\n";
    for (int i = 0; i < RT_COUNT; ++i) cout << "  " << (i + 1) << ". " << RESOURCE_TYPE_NAMES[i] << "\n";
    ResourceType t = (ResourceType)(readInt("Choose (1-4): ", 1, RT_COUNT) - 1);
    string loc = readLine("Location / name: ");
    string err;
    Resource* r = ctx.resources.add(t, loc, RES_AVAILABLE, 0, "", err);
    if (!r) { cout << "  Registration failed: " << err << "\n"; return; }
    cout << "  Registered " << r->id << " - " << toStr(r->type) << " [" << r->location << "], status Available.\n";
}

static void manualAssignMenu(SystemContext& ctx) {
    banner("Assign Request to a Chosen Resource");
    string rid = toUpper(readLine("Request ID: "));
    if (!validRequestId(rid)) { cout << "  Invalid Request ID format.\n"; return; }
    ServiceRequest* rq = ctx.requests.find(rid);
    if (!rq) { cout << "  Request " << rid << " does not exist.\n"; return; }
    if (rq->status == RS_PROCESSING) {
        cout << "  Duplicate active assignment: " << rid << " is already assigned to " << rq->resourceId << ".\n";
        return;
    }
    if (rq->status != RS_PENDING) { cout << "  Invalid operation: request " << rid << " is " << toStr(rq->status) << ".\n"; return; }
    string resId = toUpper(readLine("Resource ID: "));
    Resource* r = validResourceId(resId) ? ctx.resources.find(resId) : 0;
    if (!r) { cout << "  Invalid Resource ID.\n"; return; }
    string err;
    if (!ctx.resources.assignTo(r, rq->service, rq->id, rq->parcelId, err)) { cout << "  " << err << "\n"; return; }
    startProcessing(ctx, rq, r);
}

static void updateResourceStatusMenu(SystemContext& ctx) {
    banner("Update Resource Status");
    ctx.resources.displayAll();
    string id = toUpper(readLine("\nResource ID: "));
    Resource* r = validResourceId(id) ? ctx.resources.find(id) : 0;
    if (!r) { cout << "  Invalid Resource ID.\n"; return; }
    cout << "  Current status: " << toStr(r->status) << "\n"
         << "    1. Available\n    2. Occupied\n    3. Unavailable\n    4. Maintenance\n    0. Back\n";
    int c = readInt("New status (0-4): ", 0, 4);
    if (c == 0) return;
    ResourceStatus ns = (ResourceStatus)(c - 1);
    if (ns == r->status) { cout << "  No change: resource is already " << toStr(ns) << ".\n"; return; }
    if (ns == RES_OCCUPIED) {
        cout << "  Invalid update: a resource becomes Occupied only through a request assignment.\n";
        return;
    }
    if (r->status == RES_OCCUPIED) {
        cout << "  Resource is handling " << r->currentRequest << " - this interrupts the work.\n";
        if (!confirmAction("Continue?")) return;
        requeueFromResource(ctx, r);
    }
    r->status = ns;
    cout << "  Resource " << r->id << " is now " << toStr(ns) << ".\n";
}

static void releaseResourceMenu(SystemContext& ctx) {
    banner("Release Resource (without completing the work)");
    string id = toUpper(readLine("Resource ID: "));
    Resource* r = validResourceId(id) ? ctx.resources.find(id) : 0;
    if (!r) { cout << "  Invalid Resource ID.\n"; return; }
    if (r->status != RES_OCCUPIED) {
        cout << "  Invalid release: resource " << id << " is not occupied (" << toStr(r->status) << ").\n";
        return;
    }
    requeueFromResource(ctx, r);
    r->status = RES_AVAILABLE;
    cout << "  Resource " << r->id << " is now Available.\n";
}

void runResourceMenu(SystemContext& ctx) {
    while (true) {
        banner("TASK 3 - Collection Counter & Delivery Resources  [Circular Queue]");
        cout << "  1. Register a resource\n  2. Display resource availability\n"
             << "  3. Assign a request to a chosen resource\n  4. Update resource status\n"
             << "  5. Release an occupied resource\n  6. Utilisation / transactions report\n"
             << "  7. Show circular rotation order\n  0. Back\n";
        int c = readInt("Choose (0-7): ", 0, 7);
        if (c == 0) return;
        switch (c) {
        case 1: registerResourceMenu(ctx); break;
        case 2: banner("Resource Availability"); ctx.resources.displayAvailability(); break;
        case 3: manualAssignMenu(ctx); break;
        case 4: updateResourceStatusMenu(ctx); break;
        case 5: releaseResourceMenu(ctx); break;
        case 6: banner("Resource Utilisation"); ctx.resources.displayUtilisation(); break;
        case 7: banner("Circular Rotation Order"); ctx.resources.displayRing(); break;
        }
        waitEnter();
    }
}
