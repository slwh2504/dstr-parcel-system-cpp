 
 
 
#include "ParcelSystem.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

SystemContext::SystemContext() : staffId("STF001"), parcelCounter(0), requestCounter(0), requestSeq(0) {}

ParcelSystem::ParcelSystem() : dataPrefix("") {}

 
 
 
 
bool ParcelSystem::openData(const string& name, ifstream& f) {
    f.open(name.c_str());
    if (f.is_open()) { dataPrefix = ""; return true; }
    f.clear();
    f.open(("data/" + name).c_str());
    if (f.is_open()) { dataPrefix = "data/"; return true; }
    return false;
}

 
 
void ParcelSystem::loadParcels() {
    ifstream f;
    if (!openData("parcels.txt", f)) { cout << "  [!] parcels.txt not found - starting with no parcels.\n"; return; }
    string line;
    getline(f, line);                                   
    int cap = 64, n = 0, bad = 0;
    Parcel* arr = new Parcel[cap];
    while (getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        string c[9];
        int k = splitCSV(line, c, 9);
        ParcelType t; ParcelStatus st;
        if (k < 7 || !parseParcelType(c[4], t) || !parseParcelStatus(c[6], st)) { ++bad; continue; }
        Parcel p;
        p.id = c[0]; p.recipientId = c[1]; p.recipientName = c[2]; p.company = c[3];
        p.type = t; p.arrival = c[5]; p.status = st;
        p.service = (k >= 8 && !c[7].empty()) ? c[7] : "None";
        if (!validParcel(p)) { ++bad; continue; }
        bool dup = false;
        for (int i = 0; i < n; ++i) if (arr[i].id == p.id) dup = true;
        if (dup) { ++bad; continue; }
        if (n == cap) {                                 
            Parcel* bigger = new Parcel[cap * 2];
            for (int i = 0; i < n; ++i) bigger[i] = arr[i];
            delete[] arr;
            arr = bigger;
            cap *= 2;
        }
        arr[n++] = p;
    }
     
    for (int i = 0; i < n; ++i) {
        int num = idNumber(arr[i].id, 1);
        if (num > ctx.parcelCounter) ctx.parcelCounter = num;
        if (arr[i].status == PS_RECEIVED || arr[i].status == PS_PENDING) ctx.intake.enqueue(arr[i].id);
    }
     
    for (int i = 1; i < n; ++i) {
        Parcel key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j].id > key.id) { arr[j + 1] = arr[j]; --j; }
        arr[j + 1] = key;
    }
    ctx.parcels.buildFromSorted(arr, n);
    delete[] arr;
    cout << "  Parcels loaded    : " << n << (bad ? "  (skipped " + to_string(bad) + " invalid)" : "")
         << "  [balanced BST, height " << ctx.parcels.height() << "]\n";
}

 
void ParcelSystem::loadResources() {
    ifstream f;
    if (!openData("resources.txt", f)) { cout << "  [!] resources.txt not found - no resources loaded.\n"; return; }
    string line;
    getline(f, line);
    int ok = 0, bad = 0;
    while (getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        string c[6];
        int n = splitCSV(line, c, 6);
        ResourceType t; ResourceStatus st;
        if (n < 5 || !parseResourceType(c[1], t) || !parseResourceStatus(c[3], st) || !isAllDigits(c[4])) { ++bad; continue; }
        if (st == RES_OCCUPIED) st = RES_AVAILABLE;     
        string err;
        if (!ctx.resources.add(t, c[2], st, atoi(c[4].c_str()), c[0], err)) { ++bad; continue; }
        ++ok;
    }
    cout << "  Resources loaded  : " << ok << (bad ? "  (skipped " + to_string(bad) + " invalid)" : "") << "\n";
}

 
 
void ParcelSystem::loadRequests() {
    ifstream f;
    if (!openData("requests.txt", f)) { cout << "  [!] requests.txt not found - no requests loaded.\n"; return; }
    string line;
    getline(f, line);
    int ok = 0, bad = 0;
    while (getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        string c[9];
        int n = splitCSV(line, c, 9);
        ServiceType sv; RequestStatus rs;
        if (n < 5 || !validRequestId(c[0]) || !validParcelId(c[1]) || !parseServiceType(c[2], sv) ||
            !parseRequestStatus(c[4], rs) || ctx.requests.find(c[0])) { ++bad; continue; }
        Parcel* p = ctx.parcels.search(c[1]);
         
         
        bool terminal = rs == RS_COMPLETED || rs == RS_CANCELLED || rs == RS_RETURNED;
        if (!p && !terminal) { ++bad; continue; }
        ServiceRequest r;
        r.id = c[0]; r.parcelId = c[1];
        r.recipientId = p ? p->recipientId : (n >= 7 ? c[6] : "");
        r.recipientName = p ? p->recipientName : (n >= 8 ? c[7] : "");
        r.service = sv; r.reqTime = c[3]; r.status = rs; r.seq = ++ctx.requestSeq;
        if (n >= 6) r.resourceId = c[5];
        ServiceRequest* rq = ctx.requests.add(r);
        if (p && p->service == "None") p->service = toStr(sv);    
        int num = idNumber(r.id, 1);
        if (num > ctx.requestCounter) ctx.requestCounter = num;
        if (rs == RS_PENDING) ctx.heap.insert(rq);
        else if (rs == RS_PROCESSING) {
            Resource* res = (n >= 6) ? ctx.resources.find(c[5]) : 0;
            if (res && res->status == RES_AVAILABLE) {
                res->status = RES_OCCUPIED; res->currentRequest = r.id; res->currentParcel = r.parcelId;
                rq->resourceId = res->id;
            } else { rq->status = RS_PENDING; ctx.heap.insert(rq); }    
        }
        ++ok;
    }
    cout << "  Requests loaded   : " << ok << (bad ? "  (skipped " + to_string(bad) + " invalid)" : "") << "\n";
}

 
void ParcelSystem::loadActivities() {
    ifstream f;
    if (!openData("activities.txt", f)) { cout << "  [i] activities.txt not found - starting with an empty history.\n"; return; }
    string line;
    getline(f, line);
    int ok = 0, bad = 0;
    while (getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;
        string c[12];
        int k = splitCSV(line, c, 12);
        ActivityType t;
        if (k < 9 || c[0].size() != 5 || c[0][0] != 'A' || !isAllDigits(c[0].substr(1)) ||
            !validParcelId(c[1]) || !parseActivityType(c[4], t)) { ++bad; continue; }
        Activity a;
        a.id = c[0]; a.parcelId = c[1]; a.requestId = c[2]; a.resourceId = c[3]; a.type = t;
        a.time = c[5]; a.prev = c[6]; a.next = c[7]; a.staffId = c[8];
        a.field = (k >= 10) ? c[9] : "";
        a.reversed = (k >= 11 && toLower(c[10]) == "yes");
        ctx.history.addLoaded(a);
        ++ok;
    }
    cout << "  Activities loaded : " << ok << (bad ? "  (skipped " + to_string(bad) + " invalid)" : "") << "\n";
}

void ParcelSystem::loadData() {
    cout << "\n  Loading data files...\n";
    loadParcels();        
    loadResources();      
    loadRequests();
    loadActivities();
}

 
 
 
static void writeParcel(ofstream& f, const Parcel& p) {
    f << p.id << ',' << p.recipientId << ',' << p.recipientName << ',' << p.company << ','
      << toStr(p.type) << ',' << p.arrival << ',' << toStr(p.status) << ',' << p.service << '\n';
}

bool ParcelSystem::saveData() {
    bool ok = true;

     
    {
        ofstream f((dataPrefix + "parcels.txt").c_str());
        if (!f.is_open()) { cout << "  [!] Could not write parcels.txt\n"; ok = false; }
        else {
            f << "ParcelID,RecipientID,RecipientName,DeliveryCompany,ParcelType,ArrivalDateTime,Status,Service\n";
            for (int i = 0; i < ctx.intake.size(); ++i) {
                Parcel* p = ctx.parcels.search(ctx.intake.idAt(i));
                if (p) writeParcel(f, *p);
            }
            int n = ctx.parcels.size();
            if (n > 0) {
                Parcel* arr = new Parcel[n];
                ctx.parcels.copyInOrder(arr);
                for (int i = 0; i < n; ++i) if (!ctx.intake.contains(arr[i].id)) writeParcel(f, arr[i]);
                delete[] arr;
            }
        }
    }

     
    {
        ofstream f((dataPrefix + "requests.txt").c_str());
        if (!f.is_open()) { cout << "  [!] Could not write requests.txt\n"; ok = false; }
        else {
            f << "RequestID,ParcelID,ServiceType,RequestDateTime,Status,ResourceID,RecipientID,RecipientName\n";
            for (int i = 0; i < ctx.requests.size(); ++i) {
                ServiceRequest* r = ctx.requests.at(i);
                f << r->id << ',' << r->parcelId << ',' << toStr(r->service) << ',' << r->reqTime << ','
                  << toStr(r->status) << ',' << r->resourceId << ',' << r->recipientId << ','
                  << r->recipientName << '\n';
            }
        }
    }

     
    {
        ofstream f((dataPrefix + "resources.txt").c_str());
        if (!f.is_open()) { cout << "  [!] Could not write resources.txt\n"; ok = false; }
        else {
            f << "ResourceID,ResourceType,Location,Status,TransactionsHandled\n";
            for (int i = 0; i < ctx.resources.size(); ++i) {
                Resource* r = ctx.resources.at(i);
                f << r->id << ',' << toStr(r->type) << ',' << r->location << ',' << toStr(r->status) << ',' << r->handled << '\n';
            }
        }
    }

     
    {
        ofstream f((dataPrefix + "activities.txt").c_str());
        if (!f.is_open()) { cout << "  [!] Could not write activities.txt\n"; ok = false; }
        else {
            f << "ActivityID,ParcelID,RequestID,ResourceID,ActivityType,DateTime,PreviousStatus,NewStatus,StaffID,Field,Reversed\n";
            for (Activity* a = ctx.history.first(); a; a = a->link)
                f << a->id << ',' << a->parcelId << ',' << a->requestId << ',' << a->resourceId << ',' << toStr(a->type) << ','
                  << a->time << ',' << a->prev << ',' << a->next << ',' << a->staffId << ',' << a->field << ','
                  << (a->reversed ? "yes" : "no") << '\n';
        }
    }

    if (ok) cout << "  Data saved to parcels.txt, requests.txt, resources.txt and activities.txt.\n";
    return ok;
}

 
 
 
void ParcelSystem::dashboard() {
    banner("System Dashboard");
    cout << "  Parcel records (BST)        : " << ctx.parcels.size() << "  (tree height " << ctx.parcels.height() << ")\n"
         << "  Waiting in intake queue     : " << ctx.intake.size() << "\n"
         << "  Active requests (heap)      : " << ctx.heap.size() << "\n"
         << "  Requests  Completed/Cancelled/Returned/Processing: "
         << ctx.requests.countByStatus(RS_COMPLETED) << "/" << ctx.requests.countByStatus(RS_CANCELLED) << "/"
         << ctx.requests.countByStatus(RS_RETURNED) << "/" << ctx.requests.countByStatus(RS_PROCESSING) << "\n"
         << "  Resources Available/Occupied/Unavailable/Maintenance: "
         << ctx.resources.countByStatus(RES_AVAILABLE) << "/" << ctx.resources.countByStatus(RES_OCCUPIED) << "/"
         << ctx.resources.countByStatus(RES_UNAVAILABLE) << "/" << ctx.resources.countByStatus(RES_MAINTENANCE) << "\n"
         << "  Activities logged           : " << ctx.history.size() << "\n\n  Parcels by status:\n";
    for (int i = 0; i < PS_COUNT; ++i) {
        int c = ctx.parcels.countByStatus((ParcelStatus)i);
        if (c) cout << "    " << left << setw(22) << PARCEL_STATUS_NAMES[i] << c << "\n";
    }
}

 
 
 
void ParcelSystem::run() {
    banner("SMART CAMPUS PARCEL COLLECTION & DELIVERY MANAGEMENT SYSTEM (APU)");
    while (true) {
        string s = toUpper(readLine("Enter Staff ID (3-10 letters/digits, press Enter for STF001): "));
        if (s.empty()) break;
        bool ok = s.size() >= 3 && s.size() <= 10;
        for (size_t i = 0; ok && i < s.size(); ++i) if (!isLetterChar(s[i]) && !isDigitChar(s[i])) ok = false;
        if (ok) { ctx.staffId = s; break; }
        cout << "  Invalid Staff ID.\n";
    }
    loadData();
    while (true) {
        banner("MAIN MENU   (Staff: " + ctx.staffId + ")");
        cout << "  1. Task 1 - Parcel Intake, Sorting and Processing\n"
             << "  2. Task 2 - Parcel Service and Collection Management\n"
             << "  3. Task 3 - Collection Counter and Delivery Resources\n"
             << "  4. Task 4 - Parcel Activity and Record Management\n"
             << "  5. Task 5 - Parcel Category Organisation (BST)\n"
             << "  6. System dashboard\n  7. Save data now\n  0. Exit\n";
        int c = readInt("Choose (0-7): ", 0, 7);
        switch (c) {
        case 1: runParcelProcessingMenu(ctx); break;
        case 2: runServiceMenu(ctx); break;
        case 3: runResourceMenu(ctx); break;
        case 4: runActivityMenu(ctx); break;
        case 5: runParcelTreeMenu(ctx); break;
        case 6: dashboard(); waitEnter(); break;
        case 7: saveData(); waitEnter(); break;
        case 0:
            if (confirmAction("Exit the system?")) {
                if (confirmAction("Save changes to the CSV files before exiting?")) saveData();
                else cout << "  Changes were NOT saved.\n";
                cout << "\n  Goodbye.\n";
                return;
            }
            break;
        }
    }
}
