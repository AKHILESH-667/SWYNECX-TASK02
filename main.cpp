// main.cpp  -  command line program
// Usage:  ./build/shipment_queue <input.csv> <output.csv>
//
// Exit codes (so a test script can check them):
//   0 = success            1 = wrong command-line usage
//   2 = input file missing / empty / wrong header
//   3 = file OK but no valid shipment rows
//   4 = internal error (the two queue approaches disagreed)
#include <fstream>
#include <iomanip>
#include <iostream>

#include "csv_loader.hpp"
#include "shipment_queue.hpp"

static bool writeOutput(const std::string& path, const std::vector<Shipment>& list) {
    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << "dispatch_position,shipment_id,zone,weight,priority,vehicle_capacity,original_row\n";
    std::size_t pos = 1;
    for (const Shipment& s : list)
        out << pos++ << ',' << s.id << ',' << s.zone << ',' << s.weight << ','
            << toString(s.priority) << ',' << s.vehicleCapacity << ',' << s.order << '\n';
    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input.csv> <output.csv>\n";
        return 1;
    }
    const std::string inPath = argv[1], outPath = argv[2];

    // 1. LOAD + VALIDATE
    LoadResult data = loadShipments(inPath);
    if (!data.opened)   { std::cerr << "ERROR: cannot open input file: " << inPath << "\n"; return 2; }
    if (data.empty)     { std::cerr << "ERROR: input file is empty: " << inPath << "\n"; return 2; }
    if (!data.headerOk) { std::cerr << "ERROR: header must be exactly: shipment_id,zone,weight,priority,vehicle_capacity\n"; return 2; }

    std::cout << "Rows read: " << data.rowsRead
              << " | Valid: " << data.shipments.size()
              << " | Rejected: " << data.errors.size() << "\n";
    for (const std::string& e : data.errors) std::cerr << "REJECTED " << e << "\n";

    if (data.shipments.empty()) { std::cerr << "ERROR: no valid shipments to process\n"; return 3; }

    // 2. SORT BY PRIORITY with both STL approaches
    std::vector<Shipment> byHeap    = dispatchWithPriorityQueue(data.shipments);
    std::vector<Shipment> byBuckets = dispatchWithQueues(data.shipments);

    // 3. CROSS-CHECK: the two answers must be identical
    if (!sameOrder(byHeap, byBuckets)) { std::cerr << "ERROR: cross-check FAILED\n"; return 4; }
    std::cout << "Cross-check: PASS (priority_queue and 3x queue give the same order)\n\n";

    // 4. SHOW + SAVE
    std::cout << std::left << std::setw(5) << "Pos" << std::setw(15) << "Shipment"
              << std::setw(6) << "Zone" << std::setw(8) << "Weight"
              << std::setw(9) << "Priority" << "Capacity\n";
    std::size_t pos = 1;
    for (const Shipment& s : byHeap)
        std::cout << std::setw(5) << pos++ << std::setw(15) << s.id << std::setw(6) << s.zone
                  << std::setw(8) << s.weight << std::setw(9) << toString(s.priority)
                  << s.vehicleCapacity << "\n";

    if (!writeOutput(outPath, byHeap)) { std::cerr << "ERROR: cannot write output file: " << outPath << "\n"; return 2; }
    std::cout << "\nSaved: " << outPath << "\n";
    return 0;
}
