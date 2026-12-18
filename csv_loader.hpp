// csv_loader.hpp
// ---------------------------------------------------------------
// Reads a shipments CSV file and validates every row.
// Bad rows are REJECTED and REPORTED - never silently fixed.
// ---------------------------------------------------------------
#ifndef CSV_LOADER_HPP
#define CSV_LOADER_HPP

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "shipment.hpp"

// Everything the loader found, in one object.
struct LoadResult {
    bool opened   = false;   // could the file be opened?
    bool empty    = false;   // file exists but has no content
    bool headerOk = false;   // header line is exactly the expected 5 fields
    std::size_t rowsRead = 0;            // data rows seen (blank lines skipped)
    std::vector<Shipment>   shipments;   // rows that passed validation
    std::vector<std::string> errors;     // one message per rejected row
};

// Remove spaces, tabs and the Windows '\r' from both ends of a string.
inline std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    std::size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    std::size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// Split "a,b,c" into {"a","b","c"}. (No quoted fields - see README limitations.)
inline std::vector<std::string> splitComma(const std::string& line) {
    std::vector<std::string> parts;
    std::string cur;
    std::stringstream ss(line);
    while (std::getline(ss, cur, ',')) parts.push_back(trim(cur));
    if (!line.empty() && line.back() == ',') parts.push_back("");  // trailing empty field
    return parts;
}

// Whole-text integer check: "12" ok, "12abc" NOT ok, "" NOT ok.
inline bool parseInt(const std::string& text, int& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    errno = 0;
    long v = std::strtol(text.c_str(), &end, 10);
    if (errno != 0 || *end != '\0' || v < INT_MIN || v > INT_MAX) return false;
    out = static_cast<int>(v);
    return true;
}

inline LoadResult loadShipments(const std::string& path) {
    LoadResult r;
    std::ifstream in(path);
    if (!in.is_open()) return r;          // opened stays false
    r.opened = true;

    // ---- 1. find the header line (first non-blank line) ----
    std::string line;
    bool gotHeader = false;
    std::size_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (lineNo == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);  // remove UTF-8 BOM
        if (!trim(line).empty()) { gotHeader = true; break; }
    }
    if (!gotHeader) { r.empty = true; return r; }

    const std::vector<std::string> expected =
        {"shipment_id", "zone", "weight", "priority", "vehicle_capacity"};
    r.headerOk = (splitComma(line) == expected);
    if (!r.headerOk) return r;

    // ---- 2. read and validate each data row ----
    std::set<std::string> seenIds;        // to detect duplicate shipment_id
    while (std::getline(in, line)) {
        ++lineNo;
        if (trim(line).empty()) continue; // ignore blank lines
        ++r.rowsRead;

        auto fail = [&](const std::string& why) {
            r.errors.push_back("line " + std::to_string(lineNo) + ": " + why);
        };

        std::vector<std::string> f = splitComma(line);
        if (f.size() != 5) { fail("expected 5 fields but found " + std::to_string(f.size())); continue; }

        Shipment s;
        s.id = f[0];
        s.zone = f[1];
        s.order = r.rowsRead;

        if (s.id.empty())   { fail("shipment_id is empty"); continue; }
        if (s.zone.empty()) { fail("zone is empty for " + s.id); continue; }
        if (!parseInt(f[2], s.weight) || s.weight <= 0)
            { fail("weight '" + f[2] + "' must be a whole number > 0 (" + s.id + ")"); continue; }
        if (!parsePriority(f[3], s.priority))
            { fail("priority '" + f[3] + "' must be low, medium or high (" + s.id + ")"); continue; }
        if (!parseInt(f[4], s.vehicleCapacity) || s.vehicleCapacity <= 0)
            { fail("vehicle_capacity '" + f[4] + "' must be a whole number > 0 (" + s.id + ")"); continue; }
        if (s.weight > s.vehicleCapacity)
            { fail("weight " + std::to_string(s.weight) + " is more than vehicle_capacity " +
                   std::to_string(s.vehicleCapacity) + " (" + s.id + ")"); continue; }
        if (!seenIds.insert(s.id).second)
            { fail("duplicate shipment_id " + s.id); continue; }

        r.shipments.push_back(s);
    }
    return r;
}

#endif
