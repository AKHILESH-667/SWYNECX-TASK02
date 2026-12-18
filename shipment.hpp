// shipment.hpp
// ---------------------------------------------------------------
// The Shipment "model" (a small baseline of Task 01).
// Task 01's output was not supplied with this task, so, as the Learning Guide
// allows, this is a small baseline rebuilt from practice-data.csv
// and data-dictionary.csv.
// ---------------------------------------------------------------
#ifndef SHIPMENT_HPP
#define SHIPMENT_HPP

#include <cctype>
#include <cstddef>
#include <string>

// enum class = a named set of allowed values.
// The numbers matter: bigger number = more urgent. We use that when sorting.
enum class Priority { Low = 0, Medium = 1, High = 2 };

// Converts "high" / "medium" / "low" (any letter case) into a Priority.
// Returns false if the text is not one of the three allowed words.
// We do NOT guess or replace a bad value silently (Learning Guide rule).
inline bool parsePriority(const std::string& text, Priority& out) {
    std::string t;
    for (char c : text) t += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (t == "low")    { out = Priority::Low;    return true; }
    if (t == "medium") { out = Priority::Medium; return true; }
    if (t == "high")   { out = Priority::High;   return true; }
    return false;
}

inline std::string toString(Priority p) {
    switch (p) {
        case Priority::High:   return "high";
        case Priority::Medium: return "medium";
        default:               return "low";
    }
}

// One row of practice-data.csv.
struct Shipment {
    std::string id;          // shipment_id, kept as TEXT (data dictionary rule)
    std::string zone;        // zone, e.g. "A", "B", "C"
    int         weight = 0;  // weight (unit not given in the dictionary)
    Priority    priority = Priority::Low;
    int         vehicleCapacity = 0;  // vehicle_capacity (same unit as weight)
    std::size_t order = 0;   // 1-based position of the row in the input file.
                             // Used as a tie-breaker so equal priorities stay FIFO.
};

#endif
