 
 
 
 
#ifndef PARCEL_HPP
#define PARCEL_HPP

#include "Common.hpp"

#include <string>

struct Parcel {
    std::string id;               
    std::string recipientId;      
    std::string recipientName;
    std::string company;          
    ParcelType type;              
    std::string arrival;          
    ParcelStatus status;
    std::string service;          

    Parcel();
};

 
bool validParcel(const Parcel& p);

void printParcelHeader();
void printParcelRow(const Parcel& p);

 
std::string chooseCompany();
ParcelType chooseParcelType();

#endif
