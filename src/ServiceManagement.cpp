 
 
 
#include "ServiceManagement.hpp"

#include "ParcelProcessing.hpp"
#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

 
 
 
RequestHeap::RequestHeap() : a(new ServiceRequest*[16]), cap(16), n(0) {}

RequestHeap::~RequestHeap() { delete[] a; }

 
bool RequestHeap::before(const ServiceRequest* x, const ServiceRequest* y) {
    int rx = priorityRank(x->service), ry = priorityRank(y->service);
    if (rx != ry) return rx < ry;
    return x->seq < y->seq;            
}

void RequestHeap::siftUp(ServiceRequest** arr, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (before(arr[i], arr[p])) { ServiceRequest* t = arr[i]; arr[i] = arr[p]; arr[p] = t; i = p; }
        else break;
    }
}

void RequestHeap::siftDown(ServiceRequest** arr, int size, int i) {
    while (true) {
        int l = 2 * i + 1, r = l + 1, b = i;
        if (l < size && before(arr[l], arr[b])) b = l;
        if (r < size && before(arr[r], arr[b])) b = r;
        if (b == i) break;
        ServiceRequest* t = arr[i]; arr[i] = arr[b]; arr[b] = t;
        i = b;
    }
}

void RequestHeap::grow() {
    int nc = cap * 2;
    ServiceRequest** na = new ServiceRequest*[nc];
    for (int i = 0; i < n; ++i) na[i] = a[i];
    delete[] a;
    a = na;
    cap = nc;
}

bool RequestHeap::empty() const { return n == 0; }
int  RequestHeap::size() const { return n; }

void RequestHeap::insert(ServiceRequest* r) {
    if (n == cap) grow();
    a[n] = r;
    siftUp(a, n);
    ++n;
}

ServiceRequest* RequestHeap::peek() const { return n ? a[0] : 0; }

ServiceRequest* RequestHeap::extractMin() {
    if (!n) return 0;
    ServiceRequest* top = a[0];
    a[0] = a[n - 1];
    --n;
    if (n) siftDown(a, n, 0);
    return top;
}

bool RequestHeap::contains(const string& id) const {
    for (int i = 0; i < n; ++i) if (a[i]->id == id) return true;
    return false;
}

bool RequestHeap::removeById(const string& id) {
    for (int i = 0; i < n; ++i) {
        if (a[i]->id == id) {
            a[i] = a[n - 1];
            --n;
            if (i < n) { siftUp(a, i); siftDown(a, n, i); }
            return true;
        }
    }
    return false;
}

 
void RequestHeap::displayOrdered() const {
    ServiceRequest** tmp = new ServiceRequest*[n > 0 ? n : 1];
    for (int i = 0; i < n; ++i) tmp[i] = a[i];
    int size = n, rank = 1;
    printRequestHeader(true);
    while (size > 0) {
        printRequestRow(*tmp[0], rank++);
        tmp[0] = tmp[size - 1];
        --size;
        if (size) siftDown(tmp, size, 0);
    }
    delete[] tmp;
}

 
 
 
bool canCreateRequest(SystemContext& ctx, Parcel* p, ServiceType s, string& why) {
    if (isFinalParcelStatus(p->status)) {
        why = "Parcel " + p->id + " is already " + toStr(p->status) + " (completed) - no new request allowed."; return false;
    }
    if (p->status == PS_MISSING) { why = "Parcel " + p->id + " is reported Missing - cannot create a request."; return false; }
    if (p->status == PS_ON_HOLD) { why = "Parcel " + p->id + " is On Hold for investigation - resume it first."; return false; }
    ServiceRequest* a = ctx.requests.findActiveForParcel(p->id);
    if (a) { why = "Duplicate request: parcel " + p->id + " already has active request " + a->id + "."; return false; }
    if (s == SV_REDELIVERY && !(p->service == "Campus Delivery" || p->service == "Re-delivery")) {
        why = "Invalid service: Re-delivery needs a previous delivery attempt for this parcel."; return false;
    }
    return true;
}

 
ServiceRequest* createRequest(SystemContext& ctx, Parcel* p, ServiceType s) {
    string why;
    if (!canCreateRequest(ctx, p, s, why)) { cout << "  " << why << "\n"; return 0; }
    ServiceRequest r;
    r.id = makeId("R", ++ctx.requestCounter, 4);
    r.parcelId = p->id; r.recipientId = p->recipientId; r.recipientName = p->recipientName;
    r.service = s; r.reqTime = nowString(); r.status = RS_PENDING; r.seq = ++ctx.requestSeq;
    ServiceRequest* rq = ctx.requests.add(r);
    ctx.heap.insert(rq);
    ParcelStatus prev = p->status;
    string oldService = p->service;
    p->service = toStr(s);
    p->status = PS_PROCESSING;
    syncIntake(ctx, p);
    logActivity(ctx, AT_REQUEST_CREATION, p->id, rq->id, "", toStr(prev), toStr(p->status), oldService);
    return rq;
}

 
void retireRequest(SystemContext& ctx, ServiceRequest* rq, RequestStatus fin) {
    if (rq->status == RS_PENDING) ctx.heap.removeById(rq->id);
    else if (rq->status == RS_PROCESSING) {
        Resource* r = ctx.resources.find(rq->resourceId);
        if (r && r->currentRequest == rq->id) ctx.resources.release(r, false);
    }
    rq->status = fin;
    rq->resourceId = "";
}

 
void startProcessing(SystemContext& ctx, ServiceRequest* rq, Resource* r) {
    ctx.heap.removeById(rq->id);
    rq->status = RS_PROCESSING;
    rq->resourceId = r->id;
    Parcel* p = ctx.parcels.search(rq->parcelId);
    ParcelStatus prev = p->status, target;
    if (rq->service == SV_COLLECTION) target = PS_READY;
    else if (rq->service == SV_DELIVERY || rq->service == SV_REDELIVERY) target = PS_OUT_FOR_DELIVERY;
    else target = PS_PROCESSING;
    p->status = target;
    logActivity(ctx, AT_RESOURCE_ASSIGNMENT, p->id, rq->id, r->id, toStr(prev), toStr(target));
    cout << "  Assigned " << rq->id << " (" << toStr(rq->service) << ", parcel " << p->id << ") to "
         << r->id << " - " << toStr(r->type) << " [" << r->location << "].\n";
    cout << "  Request status: Processing   Parcel status: " << toStr(p->status) << "\n";
}

static void createServiceRequestMenu(SystemContext& ctx) {
    banner("Create Service Request");
    Parcel* p = askParcel(ctx, "Parcel ID: ");
    if (!p) return;
    string rid = toUpper(readLine("Recipient ID (for verification): "));
    if (!validRecipientId(rid)) { cout << "  Rejected: invalid recipient information.\n"; return; }
    if (rid != p->recipientId) {
        cout << "  Rejected: Recipient ID does not match the parcel record (incorrect recipient / collection information).\n";
        return;
    }
    cout << "Service type:\n";
    for (int i = 0; i < SV_COUNT; ++i) cout << "  " << (i + 1) << ". " << SERVICE_NAMES[i] << "\n";
    ServiceType s = (ServiceType)(readInt("Choose (1-5): ", 1, SV_COUNT) - 1);
    ServiceRequest* rq = createRequest(ctx, p, s);
    if (!rq) return;
    cout << "\n  Service request created:\n";
    printRequestHeader(false); printRequestRow(*rq, -1);
    cout << "  Parcel status is now: " << toStr(p->status) << "\n";
}

static void displayActiveRequests(SystemContext& ctx) {
    banner("Active Service Requests (highest priority first)");
    if (ctx.heap.empty()) { cout << "  There are no active service requests (empty).\n"; return; }
    ctx.heap.displayOrdered();
    cout << "\n  Priority rule: Special Handling > Return to Sender > Re-delivery > Campus Delivery >\n"
         << "  Recipient Collection.  Equal rank -> earlier request first.\n  Active requests: " << ctx.heap.size() << "\n";
}

static void viewRequest(SystemContext& ctx) {
    banner("View Service Request");
    string id = toUpper(readLine("Request ID: "));
    if (!validRequestId(id)) { cout << "  Invalid Request ID format (expected R followed by 4 digits).\n"; return; }
    ServiceRequest* rq = ctx.requests.find(id);
    if (!rq) { cout << "  Request " << id << " does not exist.\n"; return; }
    printRequestHeader(false); printRequestRow(*rq, -1);
}

static void showNextRequest(SystemContext& ctx) {
    banner("Next Request To Be Handled");
    ServiceRequest* top = ctx.heap.peek();
    if (!top) { cout << "  There are no active service requests (empty).\n"; return; }
    printRequestHeader(false); printRequestRow(*top, -1);
    cout << "\n  Why it is next: " << toStr(top->service) << " has priority rank " << priorityRank(top->service)
         << " (1 = most urgent). Among equal ranks the earliest request (sequence " << top->seq << ") wins.\n";
}

 
static void processNextRequest(SystemContext& ctx) {
    banner("Process Next Request (auto-assign resource)");
    ServiceRequest* top = ctx.heap.peek();
    if (!top) { cout << "  Cannot process: there are no active service requests (empty).\n"; return; }
    Parcel* p = ctx.parcels.search(top->parcelId);
    if (!p) {
        ctx.heap.removeById(top->id);
        top->status = RS_CANCELLED;
        cout << "  Request " << top->id << " referred to a missing parcel record and was cancelled.\n";
        return;
    }
    cout << "  Selected request:\n";
    printRequestHeader(false); printRequestRow(*top, -1);
    Resource* r = ctx.resources.assignNext(top->service, top->id, top->parcelId);
    if (!r) {
        cout << "\n  No resource assigned: " << ctx.resources.unavailableReason(top->service)
             << "\n  The request stays Pending in the queue.\n";
        return;
    }
    cout << "\n";
    startProcessing(ctx, top, r);
}

static bool finishRequest(SystemContext& ctx, ServiceRequest* rq) {
    Parcel* p = ctx.parcels.search(rq->parcelId);
    if (!p) { cout << "  Parcel record not found.\n"; return false; }
    ParcelStatus target; RequestStatus fin; ActivityType at; string field = "";
    switch (rq->service) {
    case SV_SPECIAL: target = PS_READY;     fin = RS_COMPLETED; at = AT_STATUS_CHANGE;      field = "noundo"; break;
    case SV_RETURN:  target = PS_RETURNED;  fin = RS_RETURNED;  at = AT_RETURN_PROCESSING; break;
    default:         target = PS_COLLECTED; fin = RS_COMPLETED; at = AT_COLLECTION_CONFIRM; break;
    }
    if (!validParcelTransition(p->status, target)) {
        cout << "  Invalid operation: this would leave the parcel in an invalid state ("
             << toStr(p->status) << " -> " << toStr(target) << ").\n";
        return false;
    }
    ParcelStatus prev = p->status;
    p->status = target;
    rq->status = fin;
    string resId = rq->resourceId;
    Resource* r = ctx.resources.find(resId);
    if (r && r->currentRequest == rq->id) ctx.resources.release(r, true);
    logActivity(ctx, at, p->id, rq->id, resId, toStr(prev), toStr(target), field);
    cout << "  Request " << rq->id << " -> " << toStr(rq->status) << ".  Parcel " << p->id << " -> " << toStr(p->status)
         << ".  Resource " << resId << " released (transaction counted).\n";
    return true;
}

static void cancelRequest(SystemContext& ctx, ServiceRequest* rq) {
    Parcel* p = ctx.parcels.search(rq->parcelId);
    string resId = rq->resourceId;
    retireRequest(ctx, rq, RS_CANCELLED);
    if (p) {
        ParcelStatus prev = p->status;
        if (validParcelTransition(p->status, PS_PENDING)) { p->status = PS_PENDING; syncIntake(ctx, p); }
        logActivity(ctx, AT_CANCELLATION, p->id, rq->id, resId, toStr(prev), toStr(p->status), "noundo");
        cout << "  Request " << rq->id << " cancelled. Parcel " << p->id << " is now " << toStr(p->status)
             << " and has returned to the intake queue for re-sorting.\n";
    }
}

static void completeRequestMenu(SystemContext& ctx) {
    banner("Complete / Close a Processing Request");
    string id = toUpper(readLine("Request ID: "));
    if (!validRequestId(id)) { cout << "  Invalid Request ID format.\n"; return; }
    ServiceRequest* rq = ctx.requests.find(id);
    if (!rq) { cout << "  Request " << id << " does not exist.\n"; return; }
    if (rq->status == RS_COMPLETED || rq->status == RS_CANCELLED || rq->status == RS_RETURNED) {
        cout << "  Invalid operation: request " << id << " is already " << toStr(rq->status) << " and cannot be processed again.\n";
        return;
    }
    if (rq->status == RS_PENDING) {
        cout << "  Request " << id << " has no resource yet. Use 'Process next request' or manual assignment first.\n";
        return;
    }
    printRequestHeader(false); printRequestRow(*rq, -1);
    cout << "\n    1. Mark as successfully completed (collected / delivered / handled / returned)\n"
         << "    2. Cancel request (recipient did not collect / delivery failed)\n    0. Back\n";
    int c = readInt("Choose (0-2): ", 0, 2);
    if (c == 1) finishRequest(ctx, rq);
    else if (c == 2) cancelRequest(ctx, rq);
}

static void cancelRequestMenu(SystemContext& ctx) {
    banner("Cancel Service Request");
    string id = toUpper(readLine("Request ID: "));
    if (!validRequestId(id)) { cout << "  Invalid Request ID format.\n"; return; }
    ServiceRequest* rq = ctx.requests.find(id);
    if (!rq) { cout << "  Request " << id << " does not exist.\n"; return; }
    if (rq->status != RS_PENDING && rq->status != RS_PROCESSING) {
        cout << "  Invalid operation: request " << id << " is already " << toStr(rq->status) << ".\n";
        return;
    }
    if (confirmAction("Cancel request " + id + "?")) cancelRequest(ctx, rq);
}

static void viewClosedRequests(SystemContext& ctx) {
    banner("Completed / Cancelled / Returned Requests");
    cout << "  1. Completed   2. Cancelled   3. Returned   4. All requests\n";
    int c = readInt("Choose (1-4): ", 1, 4);
    int n;
    if (c == 4) n = ctx.requests.displayAll();
    else n = ctx.requests.displayByStatus(c == 1 ? RS_COMPLETED : c == 2 ? RS_CANCELLED : RS_RETURNED);
    if (n == 0) cout << "  No matching requests.\n";
    else cout << "\n  " << n << " request(s).\n";
}

void runServiceMenu(SystemContext& ctx) {
    while (true) {
        banner("TASK 2 - Service Request Management  [Priority Queue / Min-Heap]");
        cout << "  1. Create a service request\n  2. Display active requests (priority order)\n"
             << "  3. View a request by ID\n  4. Show the next request to be handled\n"
             << "  5. Process next request (auto-assign a resource)\n  6. Complete / close a processing request\n"
             << "  7. Cancel a request\n  8. View completed / cancelled / returned requests\n  0. Back\n";
        int c = readInt("Choose (0-8): ", 0, 8);
        if (c == 0) return;
        switch (c) {
        case 1: createServiceRequestMenu(ctx); break;
        case 2: displayActiveRequests(ctx); break;
        case 3: viewRequest(ctx); break;
        case 4: showNextRequest(ctx); break;
        case 5: processNextRequest(ctx); break;
        case 6: completeRequestMenu(ctx); break;
        case 7: cancelRequestMenu(ctx); break;
        case 8: viewClosedRequests(ctx); break;
        }
        waitEnter();
    }
}
