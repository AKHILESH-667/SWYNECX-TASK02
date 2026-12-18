// shipment_queue.hpp
// ---------------------------------------------------------------
// THE QUEUE IMPLEMENTATION (Task 02 deliverable)
//
// Goal: dispatch shipments in priority order  HIGH -> MEDIUM -> LOW,
// and keep first-come-first-served (FIFO) order inside the same priority.
//
// Two STL approaches are implemented. They must give the SAME answer,
// so each one acts as a check on the other:
//
//   A) std::priority_queue  - one heap with a custom comparator
//   B) std::queue x 3       - one FIFO queue per priority level
// ---------------------------------------------------------------
#ifndef SHIPMENT_QUEUE_HPP
#define SHIPMENT_QUEUE_HPP

#include <array>
#include <queue>
#include <vector>

#include "shipment.hpp"

// ----- Approach A: std::priority_queue -------------------------
// std::priority_queue gives out the "largest" element first, where
// "largest" is decided by the comparator. The comparator answers:
//   "should a come AFTER b?"  (true = a has LOWER dispatch rank)
struct DispatchesAfter {
    bool operator()(const Shipment& a, const Shipment& b) const {
        if (a.priority != b.priority)
            return a.priority < b.priority;   // lower priority waits longer
        return a.order > b.order;             // same priority: later row waits (FIFO)
    }
};

inline std::vector<Shipment> dispatchWithPriorityQueue(const std::vector<Shipment>& input) {
    std::priority_queue<Shipment, std::vector<Shipment>, DispatchesAfter> pq;
    for (const Shipment& s : input) pq.push(s);        // each push: O(log n)

    std::vector<Shipment> result;
    result.reserve(input.size());
    while (!pq.empty()) {
        result.push_back(pq.top());                    // best shipment is on top
        pq.pop();                                      // each pop: O(log n)
    }
    return result;                                     // total: O(n log n)
}

// ----- Approach B: three std::queue (bucket per priority) ------
// std::queue is plain FIFO. We keep one queue per priority and
// always empty the High queue first, then Medium, then Low.
inline std::vector<Shipment> dispatchWithQueues(const std::vector<Shipment>& input) {
    std::array<std::queue<Shipment>, 3> buckets;       // index 0=Low, 1=Medium, 2=High
    for (const Shipment& s : input)
        buckets[static_cast<std::size_t>(s.priority)].push(s);   // O(1) each

    std::vector<Shipment> result;
    result.reserve(input.size());
    for (int level = 2; level >= 0; --level) {         // High first
        std::queue<Shipment>& q = buckets[static_cast<std::size_t>(level)];
        while (!q.empty()) {
            result.push_back(q.front());               // front = oldest waiting
            q.pop();
        }
    }
    return result;                                     // total: O(n)
}

// True when both approaches produced exactly the same dispatch order.
inline bool sameOrder(const std::vector<Shipment>& a, const std::vector<Shipment>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].id != b[i].id) return false;
    return true;
}

#endif
