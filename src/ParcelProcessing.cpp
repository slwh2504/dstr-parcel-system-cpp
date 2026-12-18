 
 
 
#include "ParcelProcessing.hpp"

#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

 
 
 
IdQueue::IdQueue() : frontNode(0), rearNode(0), count(0) {}

IdQueue::~IdQueue() {
    string tmp;
    while (dequeue(tmp)) {}
}

bool IdQueue::empty() const { return count == 0; }
int  IdQueue::size() const { return count; }

void IdQueue::enqueue(const string& id) {
    Node* n = new Node(id);
    if (!rearNode) frontNode = rearNode = n;
    else { rearNode->next = n; rearNode = n; }
    ++count;
}

bool IdQueue::dequeue(string& out) {
    if (!frontNode) return false;
    Node* n = frontNode;
    out = n->id;
    frontNode = frontNode->next;
    if (!frontNode) rearNode = 0;
    delete n;
    --count;
    return true;
}

bool IdQueue::peek(string& out) const {
    if (!frontNode) return false;
    out = frontNode->id;
    return true;
}

bool IdQueue::contains(const string& id) const {
    for (Node* c = frontNode; c; c = c->next) if (c->id == id) return true;
    return false;
}

bool IdQueue::removeId(const string& id) {
    Node* prev = 0;
    for (Node* c = frontNode; c; prev = c, c = c->next) {
        if (c->id == id) {
            if (prev) prev->next = c->next; else frontNode = c->next;
            if (c == rearNode) rearNode = prev;
            delete c;
            --count;
            return true;
        }
    }
    return false;
}

string IdQueue::idAt(int position) const {
    int i = 0;
    for (Node* c = frontNode; c; c = c->next, ++i) if (i == position) return c->id;
    return "";
}

void IdQueue::display(const ParcelTree& tree) const {
    cout << left << setw(5) << "No." << setw(7) << "ID" << setw(10) << "RecipID"
         << setw(21) << "Recipient" << setw(15) << "Company" << setw(24) << "Category"
         << setw(20) << "Arrival" << "Status\n" << string(110, '-') << "\n";
    int pos = 1;
    for (Node* c = frontNode; c; c = c->next, ++pos) {
        Parcel* p = tree.search(c->id);
        if (!p) { cout << left << setw(5) << pos << c->id << "  (record not found)\n"; continue; }
        cout << left << setw(5) << pos << setw(7) << p->id << setw(10) << p->recipientId
             << setw(21) << fit(p->recipientName, 20) << setw(15) << fit(p->company, 14)
             << setw(24) << fit(toStr(p->type), 23) << setw(20) << fit(p->arrival, 19)
             << toStr(p->status) << "\n";
    }
}

 
 
 
 
void syncIntake(SystemContext& ctx, Parcel* p) {
    bool shouldWait = (p->status == PS_RECEIVED || p->status == PS_PENDING);
    bool inQueue = ctx.intake.contains(p->id);
    if (shouldWait && !inQueue) ctx.intake.enqueue(p->id);
    else if (!shouldWait && inQueue) ctx.intake.removeId(p->id);
}

Parcel* askParcel(SystemContext& ctx, const string& prompt) {
    if (ctx.parcels.empty()) { cout << "  The parcel structure is empty. Register a parcel first.\n"; return 0; }
    string id = toUpper(readLine(prompt));
    if (!validParcelId(id)) { cout << "  Invalid Parcel ID format (expected P followed by 4 digits, e.g. P0001).\n"; return 0; }
    Parcel* p = ctx.parcels.search(id);
    if (!p) cout << "  Parcel " << id << " does not exist.\n";
    return p;
}

void showParcelDetails(SystemContext& ctx, Parcel* p) {
    ServiceRequest* a = ctx.requests.findActiveForParcel(p->id);
    cout << "\n  Parcel ID        : " << p->id
         << "\n  Recipient ID     : " << p->recipientId
         << "\n  Recipient Name   : " << p->recipientName
         << "\n  Delivery Company : " << p->company
         << "\n  Parcel Category  : " << toStr(p->type)
         << "\n  Arrival          : " << p->arrival
         << "\n  Status           : " << toStr(p->status)
         << "\n  Latest Service   : " << p->service
         << "\n  Active Request   : " << (a ? a->id + " (" + toStr(a->service) + ", " + toStr(a->status) + ")" : string("none"))
         << "\n  In Intake Queue  : " << (ctx.intake.contains(p->id) ? "yes" : "no") << "\n";
}

 
 
 
 
void registerParcel(SystemContext& ctx) {
    banner("Register New Parcel");
    Parcel p;
    string id = toUpper(readLine("Parcel ID (format P####, leave blank to auto-generate): "));
    if (id.empty()) {
        do { id = makeId("P", ++ctx.parcelCounter, 4); } while (ctx.parcels.search(id));
    } else {
        if (!validParcelId(id)) { cout << "  Registration rejected: invalid Parcel ID format.\n"; return; }
        if (ctx.parcels.search(id)) { cout << "  Registration rejected: duplicate Parcel ID " << id << ".\n"; return; }
    }
    string rid = toUpper(readLine("Recipient ID (e.g. TP012345 / ST000123): "));
    if (!validRecipientId(rid)) { cout << "  Registration rejected: invalid recipient information (Recipient ID).\n"; return; }
    string name = readLine("Recipient name: ");
    if (!validPersonName(name)) { cout << "  Registration rejected: invalid or missing Recipient Name.\n"; return; }
    string company = chooseCompany();
    ParcelType type = chooseParcelType();

    p.id = id; p.recipientId = rid; p.recipientName = name; p.company = company;
    p.type = type; p.arrival = nowString(); p.status = PS_RECEIVED; p.service = "None";
    if (!validParcel(p)) { cout << "  Registration rejected: incomplete parcel information.\n"; return; }
    if (!ctx.parcels.insert(p)) { cout << "  Registration rejected: duplicate record.\n"; return; }
    ctx.intake.enqueue(p.id);
    logActivity(ctx, AT_REGISTRATION, p.id, "", "", "None", toStr(p.status));

    cout << "\n  *** PARCEL REGISTRATION RECORD ***\n";
    showParcelDetails(ctx, ctx.parcels.search(id));
    cout << "  Parcel added to the intake queue (position " << ctx.intake.size() << ").\n";
}

 
void searchParcel(SystemContext& ctx) {
    banner("Search / View Parcel");
    Parcel* p = askParcel(ctx, "Enter Parcel ID: ");
    if (p) showParcelDetails(ctx, p);
}

static void displayPendingParcels(SystemContext& ctx) {
    banner("Pending Parcels (Intake Queue, front = next to process)");
    if (ctx.intake.empty()) { cout << "  No parcels are waiting to be processed.\n"; return; }
    ctx.intake.display(ctx.parcels);
    cout << "\n  Parcels waiting: " << ctx.intake.size() << "\n";
}

 
static bool applyParcelStatusOp(SystemContext& ctx, Parcel* p, ParcelStatus to, ActivityType type) {
    if (isFinalParcelStatus(p->status)) {
        cout << "  Invalid operation: parcel " << p->id << " is already " << toStr(p->status) << " (completed).\n";
        return false;
    }
    if (!validParcelTransition(p->status, to)) {
        cout << "  Invalid operation: a parcel cannot change from " << toStr(p->status) << " to " << toStr(to) << ".\n";
        return false;
    }
    ServiceRequest* act = ctx.requests.findActiveForParcel(p->id);
    string actId = act ? act->id : "";
    if (act) {
        retireRequest(ctx, act, RS_CANCELLED);
        cout << "  Active request " << actId << " was cancelled and its resource released.\n";
    }
    ParcelStatus prev = p->status;
    p->status = to;
    syncIntake(ctx, p);
    logActivity(ctx, type, p->id, actId, "", toStr(prev), toStr(to), act ? "noundo" : "simple");
    return true;
}

 
static void processNextParcel(SystemContext& ctx) {
    banner("Sort and Process Next Incoming Parcel");
    if (ctx.intake.empty()) { cout << "  Cannot process: the collection of waiting parcels is empty.\n"; return; }
    string id; ctx.intake.peek(id);
    Parcel* p = ctx.parcels.search(id);
    if (!p) { ctx.intake.dequeue(id); cout << "  Queue entry " << id << " had no record and was discarded.\n"; return; }
    if (isFinalParcelStatus(p->status)) {
        ctx.intake.dequeue(id);
        cout << "  Parcel " << id << " is already " << toStr(p->status) << " (completed). Removed from the queue.\n";
        return;
    }
    cout << "  Next parcel in queue:\n";
    showParcelDetails(ctx, p);
    int suggest = (p->type == PT_SPECIAL) ? 3 : 1;
    cout << "\n  Route this parcel:\n"
         << "    1. Prepare for recipient collection\n"
         << "    2. Assign for campus delivery\n"
         << "    3. Send for special handling\n"
         << "    4. Process for return to sender\n"
         << "    5. Place on hold for investigation\n"
         << "    0. Leave in queue\n"
         << "  (suggested for a " << toStr(p->type) << ": option " << suggest << ")\n";
    int c = readInt("Choose (0-5): ", 0, 5);
    if (c == 0) { cout << "  Parcel left at the front of the queue.\n"; return; }
    ctx.intake.dequeue(id);
    if (c == 5) {
        if (!applyParcelStatusOp(ctx, p, PS_ON_HOLD, AT_STATUS_CHANGE)) syncIntake(ctx, p);
        else cout << "  Parcel " << p->id << " placed On Hold for investigation.\n";
        return;
    }
    ServiceType sv = (c == 1) ? SV_COLLECTION : (c == 2) ? SV_DELIVERY : (c == 3) ? SV_SPECIAL : SV_RETURN;
    ServiceRequest* rq = createRequest(ctx, p, sv);
    if (!rq) { syncIntake(ctx, p); return; }
    cout << "\n  Parcel routed. Service request created:\n";
    printRequestHeader(false); printRequestRow(*rq, -1);
    cout << "  Parcel status is now: " << toStr(p->status) << "\n";
}

enum FieldKind { F_NAME, F_COMPANY };

static void editParcelField(SystemContext& ctx, Parcel* p, FieldKind k) {
    if (isFinalParcelStatus(p->status)) {
        cout << "  Invalid operation: parcel " << p->id << " is already " << toStr(p->status) << " and cannot be edited.\n";
        return;
    }
    if (k == F_NAME) {
        string v = readLine("New recipient name: ");
        if (!validPersonName(v)) { cout << "  Update rejected: invalid recipient name.\n"; return; }
        if (v == p->recipientName) { cout << "  No change: the name is identical.\n"; return; }
        string old = p->recipientName;
        p->recipientName = v;
        ctx.requests.updateRecipientName(p->id, v);
        logActivity(ctx, AT_PARCEL_UPDATE, p->id, "", "", old, v, "name");
    } else {
        string v = chooseCompany();
        if (v == p->company) { cout << "  No change: the company is identical.\n"; return; }
        string old = p->company;
        p->company = v;
        logActivity(ctx, AT_PARCEL_UPDATE, p->id, "", "", old, v, "company");
    }
    cout << "  Parcel updated.\n";
    showParcelDetails(ctx, p);
}

 
void updateParcel(SystemContext& ctx) {
    banner("Update Parcel / Report Condition");
    Parcel* p = askParcel(ctx, "Enter Parcel ID to update: ");
    if (!p) return;
    showParcelDetails(ctx, p);
    cout << "\n    1. Edit recipient name\n    2. Edit delivery company\n    3. Report parcel as MISSING\n"
         << "    4. Place parcel ON HOLD\n    5. Resume (On Hold -> Pending, or Missing -> On Hold when found)\n"
         << "    6. CANCEL parcel\n    0. Back\n";
    int c = readInt("Choose (0-6): ", 0, 6);
    switch (c) {
    case 1: editParcelField(ctx, p, F_NAME); break;
    case 2: editParcelField(ctx, p, F_COMPANY); break;
    case 3:
        if (applyParcelStatusOp(ctx, p, PS_MISSING, AT_STATUS_CHANGE)) cout << "  Parcel " << p->id << " reported Missing.\n";
        break;
    case 4:
        if (applyParcelStatusOp(ctx, p, PS_ON_HOLD, AT_STATUS_CHANGE)) cout << "  Parcel " << p->id << " placed On Hold.\n";
        break;
    case 5:
        if (p->status == PS_ON_HOLD) {
            if (applyParcelStatusOp(ctx, p, PS_PENDING, AT_STATUS_CHANGE)) cout << "  Parcel resumed: Pending (back in the intake queue).\n";
        } else if (p->status == PS_MISSING) {
            if (applyParcelStatusOp(ctx, p, PS_ON_HOLD, AT_STATUS_CHANGE)) cout << "  Parcel found: now On Hold for verification.\n";
        } else cout << "  Invalid operation: only On Hold or Missing parcels can be resumed.\n";
        break;
    case 6:
        if (isFinalParcelStatus(p->status)) {
            cout << "  Invalid operation: parcel is already " << toStr(p->status) << ".\n";
        } else if (confirmAction("Cancel parcel " + p->id + "?")) {
            if (applyParcelStatusOp(ctx, p, PS_CANCELLED, AT_CANCELLATION)) cout << "  Parcel " << p->id << " cancelled.\n";
        }
        break;
    default: break;
    }
}

 
void removeParcel(SystemContext& ctx) {
    banner("Remove Parcel Record");
    if (ctx.parcels.empty()) { cout << "  Cannot delete: the parcel structure is empty.\n"; return; }
    string id = toUpper(readLine("Enter Parcel ID to remove: "));
    if (!validParcelId(id)) { cout << "  Invalid Parcel ID format.\n"; return; }
    Parcel* p = ctx.parcels.search(id);
    if (!p) { cout << "  Cannot delete: parcel " << id << " does not exist.\n"; return; }
    if (!isFinalParcelStatus(p->status)) {
        cout << "  Invalid operation: parcel " << id << " is still " << toStr(p->status)
             << ". Only Collected, Returned or Cancelled records may be removed.\n";
        return;
    }
    if (!confirmAction("Permanently remove " + id + " (" + toStr(p->status) + ")?")) { cout << "  Cancelled.\n"; return; }
    ParcelStatus last = p->status;
    ctx.parcels.remove(id);
    const char* kinds[3] = { "leaf node", "node with one child", "node with two children (replaced by in-order successor)" };
    cout << "  Parcel " << id << " removed. BST case handled: " << kinds[ctx.parcels.removeCase()] << ".\n";
    logActivity(ctx, AT_PARCEL_UPDATE, id, "", "", toStr(last), "Removed", "noundo");
}

static void viewByStatus(SystemContext& ctx) {
    banner("Parcel Records by Status");
    for (int i = 0; i < PS_COUNT; ++i) cout << "  " << (i + 1) << ". " << PARCEL_STATUS_NAMES[i] << "\n";
    int c = readInt("Choose a status (1-10): ", 1, PS_COUNT);
    int n = ctx.parcels.displayByStatus((ParcelStatus)(c - 1));
    if (n == 0) cout << "  No parcels with status " << PARCEL_STATUS_NAMES[c - 1] << ".\n";
    else cout << "\n  " << n << " record(s).\n";
}

void runParcelProcessingMenu(SystemContext& ctx) {
    while (true) {
        banner("TASK 1 - Parcel Intake, Sorting and Processing  [Queue]");
        cout << "  1. Register a new parcel\n  2. Display all parcel records\n  3. Search / view a parcel\n"
             << "  4. List pending parcels (intake queue)\n  5. Sort and process next parcel\n"
             << "  6. Update parcel / report missing, hold, cancel\n  7. Remove a parcel record\n"
             << "  8. View parcels by status (completed / missing / returned ...)\n  0. Back\n";
        int c = readInt("Choose (0-8): ", 0, 8);
        if (c == 0) return;
        switch (c) {
        case 1: registerParcel(ctx); break;
        case 2:
            banner("All Parcel Records (sorted by Parcel ID)");
            if (ctx.parcels.empty()) cout << "  The parcel structure is empty.\n";
            else { ctx.parcels.displayInOrder(); cout << "\n  Total: " << ctx.parcels.size() << " parcel(s)\n"; }
            break;
        case 3: searchParcel(ctx); break;
        case 4: displayPendingParcels(ctx); break;
        case 5: processNextParcel(ctx); break;
        case 6: updateParcel(ctx); break;
        case 7: removeParcel(ctx); break;
        case 8: viewByStatus(ctx); break;
        }
        waitEnter();
    }
}
