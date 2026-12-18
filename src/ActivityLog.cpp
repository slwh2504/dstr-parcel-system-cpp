 
 
 
#include "ActivityLog.hpp"

#include "ParcelProcessing.hpp"
#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

Activity::Activity() : type(AT_REGISTRATION), reversed(false), link(0) {}

 
bool isReversible(const Activity& a) {
    switch (a.type) {
    case AT_REQUEST_CREATION:
    case AT_RESOURCE_ASSIGNMENT: return true;
    case AT_STATUS_CHANGE:       return a.field == "simple";
    case AT_PARCEL_UPDATE:       return a.field == "name" || a.field == "company";
    default:                     return false;    
    }
}

void printActivityHeader() {
    cout << left << setw(7) << "ID" << setw(7) << "Parcel" << setw(7) << "Req" << setw(6) << "Res"
         << setw(26) << "Activity" << setw(20) << "Date/Time" << setw(22) << "Previous"
         << setw(22) << "New" << setw(8) << "Staff" << "Undone\n" << string(130, '-') << "\n";
}

void printActivityRow(const Activity& a) {
    cout << left << setw(7) << a.id << setw(7) << a.parcelId << setw(7) << (a.requestId.empty() ? "-" : a.requestId)
         << setw(6) << (a.resourceId.empty() ? "-" : a.resourceId) << setw(26) << fit(toStr(a.type), 25)
         << setw(20) << fit(a.time, 19) << setw(22) << fit(a.prev, 21) << setw(22) << fit(a.next, 21)
         << setw(8) << a.staffId << (a.reversed ? "yes" : "no") << "\n";
}

 
 
 
ActivityLog::ActivityLog() : head(0), tail(0), top(0), count(0), seq(0) {}

ActivityLog::~ActivityLog() {
    while (top) { StackNode* s = top; top = top->next; delete s; }
    while (head) { Activity* a = head; head = head->link; delete a; }
}

int  ActivityLog::size() const { return count; }
bool ActivityLog::empty() const { return count == 0; }

Activity* ActivityLog::record(ActivityType t, const string& parcelId, const string& requestId,
                              const string& resourceId, const string& prev, const string& next,
                              const string& staff, const string& field) {
    Activity* a = new Activity();
    a->id = makeId("A", ++seq, 4);
    a->parcelId = parcelId; a->requestId = requestId; a->resourceId = resourceId;
    a->type = t; a->time = nowString(); a->prev = prev; a->next = next;
    a->staffId = staff; a->field = field;
    if (!tail) head = tail = a; else { tail->link = a; tail = a; }
    top = new StackNode(a, top);                   
    ++count;
    return a;
}

Activity* ActivityLog::addLoaded(const Activity& src) {
    Activity* a = new Activity(src);
    a->link = 0;
    int num = idNumber(a->id, 1);
    if (num > seq) seq = num;                      
    if (!tail) head = tail = a; else { tail->link = a; tail = a; }
    if (!a->reversed) top = new StackNode(a, top);    
    ++count;
    return a;
}

Activity* ActivityLog::first() const { return head; }

Activity* ActivityLog::find(const string& id) const {
    for (Activity* a = head; a; a = a->link) if (a->id == id) return a;
    return 0;
}

bool ActivityLog::hasAnyForParcel(const string& parcelId) const {
    for (Activity* a = head; a; a = a->link) if (a->parcelId == parcelId) return true;
    return false;
}

Activity* ActivityLog::latestForParcel(const string& parcelId) const {
    for (StackNode* s = top; s; s = s->next) if (s->a->parcelId == parcelId) return s->a;
    return 0;
}

Activity* ActivityLog::peekTop() const { return top ? top->a : 0; }

void ActivityLog::markReversed(Activity* target) {
    target->reversed = true;
    StackNode* aux = 0;
    while (top) {
        StackNode* s = top;
        top = top->next;                            
        if (s->a == target) { delete s; break; }
        s->next = aux; aux = s;                     
    }
    while (aux) {                                   
        StackNode* s = aux;
        aux = aux->next;
        s->next = top; top = s;
    }
}

int ActivityLog::displayRecent(int limit) const {
    printActivityHeader();
    int c = 0;
    for (StackNode* s = top; s && c < limit; s = s->next, ++c) printActivityRow(*s->a);
    return c;
}

int ActivityLog::displayTrace(const string& parcelId) const {
    printActivityHeader();
    int c = 0;
    for (Activity* a = head; a; a = a->link)
        if (a->parcelId == parcelId) { printActivityRow(*a); ++c; }
    return c;
}

 
 
 
void logActivity(SystemContext& ctx, ActivityType t, const string& parcelId, const string& requestId,
                 const string& resourceId, const string& prev, const string& next, const string& field) {
    ctx.history.record(t, parcelId, requestId, resourceId, prev, next, ctx.staffId, field);
}

static void showRecentActivities(SystemContext& ctx) {
    banner("Recent Activities (newest first)");
    if (ctx.history.empty()) { cout << "  No activity history yet.\n"; return; }
    ctx.history.displayRecent(10);
}

static void traceParcel(SystemContext& ctx) {
    banner("Parcel Activity Trace");
    if (ctx.history.empty()) { cout << "  No activity history yet.\n"; return; }
    string id = toUpper(readLine("Parcel ID: "));
    if (!validParcelId(id)) { cout << "  Invalid Parcel ID format.\n"; return; }
    if (!ctx.history.hasAnyForParcel(id)) { cout << "  No activity history exists for parcel " << id << ".\n"; return; }
    int n = ctx.history.displayTrace(id);
    cout << "\n  " << n << " activit" << (n == 1 ? "y" : "ies") << " in processing order (oldest first).\n";
    Activity* last = ctx.history.latestForParcel(id);
    if (last) cout << "  Most recent (not undone): " << last->id << " - " << toStr(last->type) << ": " << last->prev << " -> " << last->next << "\n";
    Parcel* p = ctx.parcels.search(id);
    cout << "  Current parcel status: " << (p ? toStr(p->status) : string("(record removed)")) << "\n";
}

static void reviewActivity(SystemContext& ctx) {
    banner("Review One Activity");
    string id = toUpper(readLine("Activity ID (e.g. A0001): "));
    Activity* a = ctx.history.find(id);
    if (!a) { cout << "  Invalid activity selection: " << id << " does not exist.\n"; return; }
    printActivityHeader(); printActivityRow(*a);
    cout << "  Reversible type: " << (isReversible(*a) ? "yes" : "no") << "   Already reversed: " << (a->reversed ? "yes" : "no") << "\n";
}

 
static bool performUndo(SystemContext& ctx, Activity* a, Parcel* p, string& err) {
    ParcelStatus prevSt;
    switch (a->type) {
    case AT_PARCEL_UPDATE: {
        if (a->field == "name") {
            if (p->recipientName != a->next) { err = "the recipient name has changed since this activity."; return false; }
            p->recipientName = a->prev;
            ctx.requests.updateRecipientName(p->id, a->prev);
        } else {
            if (p->company != a->next) { err = "the delivery company has changed since this activity."; return false; }
            p->company = a->prev;
        }
        return true;
    }
    case AT_REQUEST_CREATION: {
        ServiceRequest* rq = ctx.requests.find(a->requestId);
        if (!rq || rq->status != RS_PENDING) { err = "the request has already been processed or changed."; return false; }
        if (toStr(p->status) != a->next) { err = "the parcel status has changed since this activity."; return false; }
        if (!parseParcelStatus(a->prev, prevSt)) { err = "the stored previous status is invalid."; return false; }
        retireRequest(ctx, rq, RS_CANCELLED);
        p->service = a->field;
        p->status = prevSt;
        syncIntake(ctx, p);
        return true;
    }
    case AT_RESOURCE_ASSIGNMENT: {
        ServiceRequest* rq = ctx.requests.find(a->requestId);
        Resource* r = ctx.resources.find(a->resourceId);
        if (!rq || rq->status != RS_PROCESSING || rq->resourceId != a->resourceId || !r || r->currentRequest != rq->id) {
            err = "the assignment is no longer active."; return false;
        }
        if (toStr(p->status) != a->next) { err = "the parcel status has changed since this activity."; return false; }
        if (!parseParcelStatus(a->prev, prevSt)) { err = "the stored previous status is invalid."; return false; }
        ctx.resources.release(r, false);
        rq->status = RS_PENDING;
        rq->resourceId = "";
        ctx.heap.insert(rq);
        p->status = prevSt;
        return true;
    }
    case AT_STATUS_CHANGE: {
        if (toStr(p->status) != a->next) { err = "the parcel status has changed since this activity."; return false; }
        if (isFinalParcelStatus(p->status)) { err = "the parcel is already completed."; return false; }
        if (!parseParcelStatus(a->prev, prevSt)) { err = "the stored previous status is invalid."; return false; }
        p->status = prevSt;
        syncIntake(ctx, p);
        return true;
    }
    default:
        err = "this type of activity cannot be reversed.";
        return false;
    }
}

static void undoActivity(SystemContext& ctx) {
    banner("Undo Latest Activity of a Parcel");
    if (ctx.history.empty()) { cout << "  No activity history exists. Nothing to undo.\n"; return; }
    string pid = toUpper(readLine("Parcel ID: "));
    if (!validParcelId(pid)) { cout << "  Invalid Parcel ID format.\n"; return; }
    if (!ctx.history.hasAnyForParcel(pid)) { cout << "  No activity history exists for parcel " << pid << ".\n"; return; }
    Activity* a = ctx.history.latestForParcel(pid);
    if (!a) { cout << "  Every recorded activity of parcel " << pid << " has already been reversed.\n"; return; }
    cout << "  Latest activity:\n"; printActivityHeader(); printActivityRow(*a);
    if (!isReversible(*a)) {
        cout << "  This activity cannot be reversed (" << toStr(a->type)
             << (a->field == "noundo" ? " - it had side effects on requests/resources" : " is final") << ").\n";
        return;
    }
    Parcel* p = ctx.parcels.search(pid);
    if (!p) { cout << "  The parcel record no longer exists - cannot reverse.\n"; return; }
    if (!confirmAction("Reverse this activity?")) { cout << "  Cancelled.\n"; return; }
    string err;
    if (!performUndo(ctx, a, p, err)) { cout << "  Cannot reverse: " << err << "\n"; return; }
    ctx.history.markReversed(a);
    cout << "  Activity " << a->id << " reversed.  Current parcel status: " << toStr(p->status) << "\n";
}

void runActivityMenu(SystemContext& ctx) {
    while (true) {
        banner("TASK 4 - Parcel Activity & Record Management  [Stack]");
        cout << "  1. Display recent activities\n  2. Activity trace for a parcel\n  3. Review one activity by ID\n"
             << "  4. Undo the latest activity of a parcel\n  0. Back\n";
        int c = readInt("Choose (0-4): ", 0, 4);
        if (c == 0) return;
        switch (c) {
        case 1: showRecentActivities(ctx); break;
        case 2: traceParcel(ctx); break;
        case 3: reviewActivity(ctx); break;
        case 4: undoActivity(ctx); break;
        }
        waitEnter();
    }
}
