# Parcel System (C++ Data Structures)

A console application in C++ for a parcel service, written for the Data Structures module at Asia Pacific University (APU). All the data structures are implemented by hand, without the C++ standard containers for the core logic.

## What it does
- **Parcel intake, sorting and processing** (Task 1): parcel records stored in a binary search tree, with an intake queue
- **Service requests and resources** (Task 2): a priority heap for service requests and a circular queue for resources
- **Activity history**: a stack-based activity log
- Data is loaded from and saved to text files (`data/`)

## Structure
```
src/   ParcelTree, IdQueue, RequestHeap, RequestStore, ResourceManager, CircularQueue, ActivityLog, ParcelSystem, main.cpp ...
data/  parcels.txt, requests.txt, resources.txt, activities.txt (sample data)
```

## Build and run
```
g++ -std=c++17 src/*.cpp -o ParcelSystem
./ParcelSystem        # run from the folder that contains the .txt files (copy them next to the program, or run with data/ as the working directory)
```

## Notes
- Individual assignment. The sample data is fictional.
