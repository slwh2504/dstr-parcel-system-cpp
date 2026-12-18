 
 
 


#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "Common.hpp"

#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

 
const char* const PARCEL_TYPE_NAMES[PT_COUNT] = {
    "Standard Parcel", "Large Parcel", "Fragile Parcel", "Document", "Special Handling Parcel"
};
const char* const PARCEL_STATUS_NAMES[PS_COUNT] = {
    "Received", "Pending", "Processing", "Ready for Collection", "Out for Delivery",
    "Collected", "Returned", "Missing", "Cancelled", "On Hold"
};
const char* const SERVICE_NAMES[SV_COUNT] = {
    "Recipient Collection", "Campus Delivery", "Special Handling", "Return to Sender", "Re-delivery"
};
const char* const REQUEST_STATUS_NAMES[RS_COUNT] = {
    "Pending", "Processing", "Completed", "Cancelled", "Returned"
};
const char* const RESOURCE_TYPE_NAMES[RT_COUNT] = {
    "Collection Counter", "Delivery Desk", "Special-Handling Counter", "Delivery Personnel"
};
const char* const RESOURCE_STATUS_NAMES[RES_COUNT] = {
    "Available", "Occupied", "Unavailable", "Maintenance"
};
const char* const ACTIVITY_NAMES[AT_COUNT] = {
    "Parcel Registration", "Parcel Update", "Service Request Creation", "Resource Assignment",
    "Status Change", "Collection Confirmation", "Cancellation", "Return Processing"
};

string toStr(ParcelType t)      { return PARCEL_TYPE_NAMES[t]; }
string toStr(ParcelStatus s)    { return PARCEL_STATUS_NAMES[s]; }
string toStr(ServiceType s)     { return SERVICE_NAMES[s]; }
string toStr(RequestStatus s)   { return REQUEST_STATUS_NAMES[s]; }
string toStr(ResourceType t)    { return RESOURCE_TYPE_NAMES[t]; }
string toStr(ResourceStatus s)  { return RESOURCE_STATUS_NAMES[s]; }
string toStr(ActivityType t)    { return ACTIVITY_NAMES[t]; }

 
string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] - 'A' + 'a');
    return s;
}

string toUpper(string s) {
    for (size_t i = 0; i < s.size(); ++i)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] = (char)(s[i] - 'a' + 'A');
    return s;
}

bool isDigitChar(char c)  { return c >= '0' && c <= '9'; }
bool isUpperChar(char c)  { return c >= 'A' && c <= 'Z'; }
bool isLetterChar(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

bool isAllDigits(const string& s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); ++i) if (!isDigitChar(s[i])) return false;
    return true;
}

string fit(const string& s, size_t width) {
    if (s.size() <= width) return s;
    return s.substr(0, width - 1) + "~";
}

 
static int findName(const string& s, const char* const names[], int n) {
    string t = toLower(trim(s));
    for (int i = 0; i < n; ++i) if (toLower(string(names[i])) == t) return i;
    return -1;
}

bool parseParcelType(const string& s, ParcelType& out) {
    int i = findName(s, PARCEL_TYPE_NAMES, PT_COUNT); if (i < 0) return false; out = (ParcelType)i; return true;
}
bool parseParcelStatus(const string& s, ParcelStatus& out) {
    int i = findName(s, PARCEL_STATUS_NAMES, PS_COUNT); if (i < 0) return false; out = (ParcelStatus)i; return true;
}
bool parseServiceType(const string& s, ServiceType& out) {
    int i = findName(s, SERVICE_NAMES, SV_COUNT); if (i < 0) return false; out = (ServiceType)i; return true;
}
bool parseRequestStatus(const string& s, RequestStatus& out) {
    int i = findName(s, REQUEST_STATUS_NAMES, RS_COUNT); if (i < 0) return false; out = (RequestStatus)i; return true;
}
bool parseResourceType(const string& s, ResourceType& out) {
    int i = findName(s, RESOURCE_TYPE_NAMES, RT_COUNT); if (i < 0) return false; out = (ResourceType)i; return true;
}
bool parseResourceStatus(const string& s, ResourceStatus& out) {
    int i = findName(s, RESOURCE_STATUS_NAMES, RES_COUNT); if (i < 0) return false; out = (ResourceStatus)i; return true;
}
bool parseActivityType(const string& s, ActivityType& out) {
    int i = findName(s, ACTIVITY_NAMES, AT_COUNT); if (i < 0) return false; out = (ActivityType)i; return true;
}

int splitCSV(const string& line, string out[], int maxFields) {
    int n = 0;
    string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') {
            if (n < maxFields) out[n++] = trim(cur);
            cur.clear();
        } else cur += line[i];
    }
    if (n < maxFields) out[n++] = trim(cur);
    return n;
}

 
string makeId(const string& prefix, int number, int width) {
    ostringstream os;
    os << prefix << setw(width) << setfill('0') << number;
    return os.str();
}

int idNumber(const string& id, size_t prefixLen) {
    if (id.size() <= prefixLen) return 0;
    return atoi(id.substr(prefixLen).c_str());
}

 
bool validParcelId(const string& s) {
    if (s.size() != 5 || s[0] != 'P') return false;
    for (int i = 1; i < 5; ++i) if (!isDigitChar(s[i])) return false;
    return true;
}

bool validRequestId(const string& s) {
    if (s.size() != 5 || s[0] != 'R') return false;
    for (int i = 1; i < 5; ++i) if (!isDigitChar(s[i])) return false;
    return true;
}

bool validResourceId(const string& s) {
    if (s.size() != 4) return false;
    return isUpperChar(s[0]) && isUpperChar(s[1]) && isDigitChar(s[2]) && isDigitChar(s[3]);
}

bool validRecipientId(const string& s) {
    if (s.size() != 8) return false;
    if (!isUpperChar(s[0]) || !isUpperChar(s[1])) return false;
    for (int i = 2; i < 8; ++i) if (!isDigitChar(s[i])) return false;
    return true;
}

bool validPersonName(const string& s) {
    if (s.size() < 2 || s.size() > 40) return false;
    bool hasLetter = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (isLetterChar(c)) hasLetter = true;
        else if (!(c == ' ' || c == '.' || c == '\'' || c == '-' || c == '/' || c == '@')) return false;
    }
    return hasLetter;
}

bool validFreeText(const string& s, size_t minLen, size_t maxLen) {
    if (s.size() < minLen || s.size() > maxLen) return false;
    for (size_t i = 0; i < s.size(); ++i) if (s[i] == ',') return false;    
    return true;
}

 
string nowString() {
    time_t t = time(0);
    tm* lt = localtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", lt);
    return string(buf);
}

 
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        cout << "\n[Input closed. Exiting system.]\n";
        exit(0);
    }
    return trim(s);
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        if (isAllDigits(s) && s.size() <= 6) {
            int v = atoi(s.c_str());
            if (v >= lo && v <= hi) return v;
        }
        cout << "  Invalid input. Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

bool confirmAction(const string& prompt) {
    string s = toLower(readLine(prompt + " (y/n): "));
    return s == "y" || s == "yes";
}

void waitEnter() { readLine("\nPress Enter to continue..."); }

void banner(const string& title) {
    cout << "\n" << string(70, '=') << "\n  " << title << "\n" << string(70, '=') << "\n";
}

 
bool isFinalParcelStatus(ParcelStatus s) {
    return s == PS_COLLECTED || s == PS_RETURNED || s == PS_CANCELLED;
}

 
bool validParcelTransition(ParcelStatus from, ParcelStatus to) {
    switch (from) {
    case PS_RECEIVED:
        return to == PS_PENDING || to == PS_PROCESSING || to == PS_ON_HOLD || to == PS_MISSING || to == PS_CANCELLED;
    case PS_PENDING:
        return to == PS_PROCESSING || to == PS_ON_HOLD || to == PS_MISSING || to == PS_CANCELLED;
    case PS_PROCESSING:
        return to == PS_PENDING || to == PS_READY || to == PS_OUT_FOR_DELIVERY || to == PS_RETURNED ||
               to == PS_ON_HOLD || to == PS_MISSING || to == PS_CANCELLED;
    case PS_READY:
        return to == PS_PROCESSING || to == PS_PENDING || to == PS_COLLECTED || to == PS_RETURNED ||
               to == PS_ON_HOLD || to == PS_MISSING || to == PS_CANCELLED;
    case PS_OUT_FOR_DELIVERY:
        return to == PS_PROCESSING || to == PS_PENDING || to == PS_COLLECTED || to == PS_RETURNED ||
               to == PS_ON_HOLD || to == PS_MISSING || to == PS_CANCELLED;
    case PS_ON_HOLD:
        return to == PS_PENDING || to == PS_PROCESSING || to == PS_MISSING || to == PS_CANCELLED || to == PS_RETURNED;
    case PS_MISSING:
        return to == PS_ON_HOLD;
    default:
        return false;    
    }
}
