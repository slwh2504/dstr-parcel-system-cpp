 
 
 
#include "Parcel.hpp"

#include <iomanip>
#include <iostream>

using namespace std;

static const char* const COMPANIES[6] = {
    "J&T Express", "Pos Laju", "DHL Express", "GDex", "Shopee Xpress", "Ninja Van"
};

Parcel::Parcel() : type(PT_STANDARD), status(PS_RECEIVED), service("None") {}

bool validParcel(const Parcel& p) {
    return validParcelId(p.id) &&
           validRecipientId(p.recipientId) &&
           validPersonName(p.recipientName) &&
           validFreeText(p.company, 2, 20) &&
           !p.arrival.empty();
}

void printParcelHeader() {
    cout << left << setw(7) << "ID" << setw(10) << "RecipID" << setw(21) << "Recipient"
         << setw(15) << "Company" << setw(24) << "Category" << setw(20) << "Arrival"
         << setw(22) << "Status" << "Service" << "\n";
    cout << string(128, '-') << "\n";
}

void printParcelRow(const Parcel& p) {
    cout << left << setw(7) << p.id << setw(10) << p.recipientId << setw(21) << fit(p.recipientName, 20)
         << setw(15) << fit(p.company, 14) << setw(24) << fit(toStr(p.type), 23)
         << setw(20) << fit(p.arrival, 19) << setw(22) << fit(toStr(p.status), 21)
         << p.service << "\n";
}

string chooseCompany() {
    cout << "Delivery company:\n";
    for (int i = 0; i < 6; ++i) cout << "  " << (i + 1) << ". " << COMPANIES[i] << "\n";
    cout << "  7. Other\n";
    int c = readInt("Choose (1-7): ", 1, 7);
    if (c <= 6) return COMPANIES[c - 1];
    while (true) {
        string s = readLine("Enter company name: ");
        if (validFreeText(s, 2, 20)) return s;
        cout << "  Invalid company name (2-20 characters, no commas).\n";
    }
}

ParcelType chooseParcelType() {
    cout << "Parcel type:\n";
    for (int i = 0; i < PT_COUNT; ++i) cout << "  " << (i + 1) << ". " << PARCEL_TYPE_NAMES[i] << "\n";
    return (ParcelType)(readInt("Choose (1-5): ", 1, PT_COUNT) - 1);
}
