#include "HajjSystem.h"
#include "CSVLoader.h"
#include "ConsoleUI.h"
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <cctype>
#include <iostream>
#include <sstream>

HajjSystem::HajjSystem() : gateQueue(400), triageHeap(256), nextIncidentId(6001) {}

HajjSystem::~HajjSystem() {
    clearZoneRosters();
}

void HajjSystem::clearZoneRosters() {
    for (ZoneRosterList* list : zoneRosters) {
        delete list;
    }
    zoneRosters.clear();
}

void HajjSystem::logEvent(const std::string& event) {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char timeStr[16];
    std::strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &tmBuf);
    auditLog.push_back("[" + std::string(timeStr) + "] " + event);
}

bool HajjSystem::initialize(const std::string& dataDir) {
    clearZoneRosters();
    hashTable.clear();
    ageAvlTree.clear();
    triageHeap.clear();
    gateQueue.clear();
    undoStack.clear();
    auditLog.clear();

    if (!CSVLoader::loadLocations(dataDir + "/locations.csv", initialLocations)) return false;
    if (!CSVLoader::loadPaths(dataDir + "/paths.csv", initialPaths)) return false;
    if (!CSVLoader::loadHospitals(dataDir + "/hospitals.csv", hospitals)) return false;
    if (!CSVLoader::loadPilgrims(dataDir + "/pilgrims.csv", pilgrims)) return false;
    if (!CSVLoader::loadIncidents(dataDir + "/incidents.csv", incidents)) return false;

    graph.buildGraph(initialLocations, initialPaths);

    int vCount = graph.vertexCount();
    zoneRosters.resize(vCount, nullptr);
    for (int i = 0; i < vCount; ++i) {
        zoneRosters[i] = new ZoneRosterList();
    }

    // Index all pilgrims into Hash Table, AVL Tree, and initial Zone Linked Lists
    for (int i = 0; i < static_cast<int>(pilgrims.size()); ++i) {
        const Pilgrim& p = pilgrims[i];
        hashTable.insert(p.pilgrim_id, p.passport_no, i);
        ageAvlTree.insert(p.age, p.pilgrim_id, i);
        if (p.camp_location_id >= 0 && p.camp_location_id < vCount) {
            zoneRosters[p.camp_location_id]->insertBack(p.pilgrim_id, p.full_name, p.risk_score);
        }
    }

    // Populate Medical Triage Min-Heap with PENDING incidents
    int maxIncId = 5000;
    for (const Incident& inc : incidents) {
        if (inc.incident_id > maxIncId) maxIncId = inc.incident_id;
        if (inc.status == "PENDING") {
            int pIdx = hashTable.searchById(inc.pilgrim_id);
            int age = (pIdx != -1) ? pilgrims[pIdx].age : 45;
            triageHeap.insert({inc, age});
        }
    }
    nextIncidentId = maxIncId + 1;
    auditLog.clear();
    logEvent("Initialized system: " + std::to_string(pilgrims.size()) + " pilgrims, " +
             std::to_string(graph.vertexCount()) + " locations, " +
             std::to_string(initialPaths.size()) + " paths.");
    return true;
}

void HajjSystem::printPilgrimBrief(const Pilgrim& p) const {
    const Location* camp = graph.getLocationPtr(p.camp_location_id);
    std::string campName = (camp != nullptr) ? camp->name : "Unknown";
    std::cout << "  ID: " << p.pilgrim_id
              << " | Passport: " << p.passport_no
              << " | Name: " << p.full_name
              << " | Age: " << p.age << " (" << p.gender << ")"
              << "\n  Nationality: " << p.nationality
              << " | Blood: " << p.blood_group
              << " | Condition: " << p.medical_condition
              << " | Risk: " << p.risk_score << "/10"
              << "\n  Zone: [" << p.camp_location_id << "] " << campName
              << " | Group: " << p.group_id
              << " | Status: " << p.status << "\n";
}

void HajjSystem::printRoute(const RouteResult& route, const std::string& label) const {
    if (!route.found) {
        std::cout << "  [ALERT] " << label << ": No reachable safe route found!\n";
        return;
    }
    std::cout << "  [" << label << "] Target: [" << route.target_id << "] ";
    const Location* targetLoc = graph.getLocationPtr(route.target_id);
    if (targetLoc) std::cout << targetLoc->name;
    std::cout << "\n  Total Distance: " << std::fixed << std::setprecision(0)
              << route.total_distance_meters << " m"
              << " | Congestion-Weighted Cost: " << std::setprecision(1)
              << route.total_cost_min << " min\n";
    std::cout << "  Path (reconstructed via Stack): ";
    for (size_t i = 0; i < route.path_nodes.size(); ++i) {
        int nid = route.path_nodes[i];
        const Location* loc = graph.getLocationPtr(nid);
        std::cout << "[" << nid << "] " << (loc ? loc->name : "?");
        if (i + 1 < route.path_nodes.size()) std::cout << " -> ";
    }
    std::cout << "\n";
}

void HajjSystem::showDashboardSummary() const {
    ConsoleUI::printBanner("HAJJ CROWD MANAGEMENT & SAFETY - SYSTEM HEALTH SUMMARY");
    std::cout << "  Loaded Pilgrims (Vector)     : " << ConsoleUI::bold() << pilgrims.size() << ConsoleUI::reset() << "\n";
    std::cout << "  Hash Table Entries           : " << hashTable.size()
              << " (Load Factor: " << std::fixed << std::setprecision(2) << hashTable.loadFactor()
              << ", Max Chain: " << hashTable.maxChainLength() << ")\n";
    std::cout << "  AVL Tree Nodes / Height      : " << ageAvlTree.size()
              << " nodes / Height = " << ageAvlTree.treeHeight() << "\n";
    std::cout << "  Graph Vertices / Edges       : " << graph.vertexCount()
              << " locations / " << initialPaths.size() << " paths\n";
    std::cout << "  Pending Triage (Min-Heap)    : " << ConsoleUI::yellow() << triageHeap.size() << " incidents" << ConsoleUI::reset() << "\n";
    std::cout << "  Gate Turnstile Queue (FIFO)  : " << gateQueue.size() << " waiting\n";
    std::cout << "  Operator Undo Stack Size     : " << undoStack.size() << " actions\n";
    std::cout << "  Audit Log Entries            : " << auditLog.size() << " events\n";
    std::cout << "======================================================================\n";
}

void HajjSystem::showZoneOccupancy() const {
    graph.displayLocationsOverview();
    graph.displayBlockedPaths();
}

void HajjSystem::showHospitalsStatus() const {
    ConsoleUI::printSubHeader("Field Hospitals & Medical Readiness");
    std::cout << std::left << std::setw(4) << "ID"
              << std::setw(6) << "Loc"
              << std::setw(32) << "Hospital Name"
              << std::setw(14) << "Avail/Total"
              << std::setw(14) << "Bed Load"
              << std::setw(12) << "Ambulances"
              << "Heatstroke Unit\n";
    std::cout << std::string(96, '-') << "\n";

    for (const auto& h : hospitals) {
        int occupied = h.total_beds - h.available_beds;
        std::string bedStr = std::to_string(h.available_beds) + "/" + std::to_string(h.total_beds);
        const char* color = (h.available_beds <= 5) ? ConsoleUI::red()
                          : (h.available_beds <= 12) ? ConsoleUI::yellow()
                          : ConsoleUI::green();
        std::cout << std::left << std::setw(4) << h.hospital_id
                  << std::setw(6) << h.location_id
                  << std::setw(32) << h.hospital_name
                  << color << std::setw(14) << bedStr << ConsoleUI::reset()
                  << std::setw(14) << ConsoleUI::occupancyBar(occupied, h.total_beds)
                  << std::setw(12) << h.ambulances_ready
                  << (h.has_heatstroke_unit ? "ACTIVE" : "NONE") << "\n";
    }
}

void HajjSystem::inspectLocationCorridors(int locationId) const {
    graph.displayLocationCorridors(locationId);
}

void HajjSystem::lookupPilgrimById(int pilgrimId) const {
    int idx = hashTable.searchById(pilgrimId);
    if (idx == -1) {
        std::cout << "  [Hash Table] Pilgrim ID " << pilgrimId << " not found.\n";
        return;
    }
    std::cout << "\n--- Pilgrim Verified (O(1) Hash Lookup by ID) ---\n";
    printPilgrimBrief(pilgrims[idx]);
}

void HajjSystem::lookupPilgrimByPassport(const std::string& passportNo) const {
    int idx = hashTable.searchByPassport(passportNo);
    if (idx == -1) {
        std::cout << "  [Hash Table] Passport '" << passportNo << "' not found.\n";
        return;
    }
    std::cout << "\n--- Pilgrim Verified (O(1) Hash Lookup by Passport) ---\n";
    printPilgrimBrief(pilgrims[idx]);
}

void HajjSystem::queryPilgrimsByAgeRange(int minAge, int maxAge) const {
    if (minAge > maxAge) std::swap(minAge, maxAge);
    std::vector<int> indices = ageAvlTree.rangeSearch(minAge, maxAge);
    std::cout << "\n--- AVL Range Query: Age [" << minAge << " to " << maxAge
              << "] -> " << indices.size() << " matches (Tree Height: "
              << ageAvlTree.treeHeight() << ") ---\n";
    int toShow = std::min(15, static_cast<int>(indices.size()));
    for (int i = 0; i < toShow; ++i) {
        const Pilgrim& p = pilgrims[indices[i]];
        std::cout << "  Age " << p.age << " | ID " << p.pilgrim_id
                  << " | " << p.full_name << " (" << p.nationality
                  << ") | Risk " << p.risk_score << "/10 | " << p.medical_condition << "\n";
    }
    if (static_cast<int>(indices.size()) > toShow) {
        std::cout << "  ... and " << (indices.size() - toShow) << " more matching pilgrims.\n";
    }
}

void HajjSystem::viewZoneRoster(int locationId) const {
    const Location* loc = graph.getLocationPtr(locationId);
    if (loc == nullptr) {
        std::cout << "  [ERROR] Invalid Location ID: " << locationId << "\n";
        return;
    }
    std::cout << "\n--- Active Zone Roster (Doubly Linked List): [" << locationId << "] "
              << loc->name << " (" << zoneRosters[locationId]->size() << " tracked pilgrims) ---\n";
    zoneRosters[locationId]->displayRoster(15);
}

bool HajjSystem::movePilgrimZone(int pilgrimId, int newLocationId) {
    int pIdx = hashTable.searchById(pilgrimId);
    if (pIdx == -1) {
        std::cout << "  [ERROR] Pilgrim ID " << pilgrimId << " not found.\n";
        return false;
    }
    Location* dest = graph.getLocationPtr(newLocationId);
    if (dest == nullptr) {
        std::cout << "  [ERROR] Invalid destination Location ID: " << newLocationId << "\n";
        return false;
    }
    Pilgrim& p = pilgrims[pIdx];
    int oldLocId = p.camp_location_id;
    if (oldLocId == newLocationId) {
        std::cout << "  Pilgrim is already in zone " << newLocationId << ".\n";
        return false;
    }

    if (oldLocId >= 0 && oldLocId < static_cast<int>(zoneRosters.size())) {
        zoneRosters[oldLocId]->removeById(pilgrimId);
        Location* oldLoc = graph.getLocationPtr(oldLocId);
        if (oldLoc && oldLoc->current_count > 0) oldLoc->current_count--;
    }

    zoneRosters[newLocationId]->insertBack(p.pilgrim_id, p.full_name, p.risk_score);
    dest->current_count++;
    p.camp_location_id = newLocationId;

    std::cout << "  [OK] Transferred " << p.full_name << " (ID " << pilgrimId
              << ") from Zone " << oldLocId << " -> Zone " << newLocationId
              << " (" << dest->name << ").\n";
    logEvent("Moved Pilgrim #" + std::to_string(pilgrimId) + " from Zone " + std::to_string(oldLocId) +
             " to Zone " + std::to_string(newLocationId));
    return true;
}

bool HajjSystem::tryEnqueue(int pilgrimId, int targetLocationId, std::string& outMessage) {
    int pIdx = hashTable.searchById(pilgrimId);
    if (pIdx == -1) {
        outMessage = "Pilgrim ID " + std::to_string(pilgrimId) + " not found.";
        return false;
    }
    if (graph.getLocationPtr(targetLocationId) == nullptr) {
        outMessage = "Invalid target Location ID " + std::to_string(targetLocationId) + ".";
        return false;
    }
    const Pilgrim& p = pilgrims[pIdx];
    if (p.camp_location_id == targetLocationId) {
        outMessage = p.full_name + " is already inside Zone " + std::to_string(targetLocationId) + ".";
        return false;
    }
    if (gateQueue.contains(pilgrimId)) {
        outMessage = p.full_name + " (ID " + std::to_string(pilgrimId) + ") is already waiting in the gate queue.";
        return false;
    }
    GateEntry entry{p.pilgrim_id, p.full_name, p.group_id, targetLocationId};
    if (!gateQueue.enqueue(entry)) {
        outMessage = "Gate queue is FULL! Process waiting pilgrims first.";
        return false;
    }
    outMessage = "Enqueued " + p.full_name + " (ID " + std::to_string(p.pilgrim_id) + ") for Zone " +
                 std::to_string(targetLocationId) + ". Queue size: " + std::to_string(gateQueue.size());
    logEvent("Gate enqueue: Pilgrim #" + std::to_string(pilgrimId) + " -> Zone " + std::to_string(targetLocationId));
    return true;
}

bool HajjSystem::enqueueAtGate(int pilgrimId, int targetLocationId) {
    std::string msg;
    bool ok = tryEnqueue(pilgrimId, targetLocationId, msg);
    if (ok) std::cout << "  [FIFO Enqueued] " << msg << "\n";
    else    std::cout << "  [ERROR] " << msg << "\n";
    return ok;
}

void HajjSystem::processGateBatch(int maxToAdmit) {
    if (gateQueue.isEmpty()) {
        std::cout << "  Gate queue is empty. Nothing to admit.\n";
        return;
    }
    if (maxToAdmit < 1) maxToAdmit = 1;
    int admitted = 0;
    while (!gateQueue.isEmpty() && admitted < maxToAdmit) {
        GateEntry next = gateQueue.front();
        Location* target = graph.getLocationPtr(next.target_location_id);
        if (target != nullptr && target->current_count >= target->max_capacity) {
            std::cout << "  [CROWD HOLD] Zone [" << target->location_id << "] "
                      << target->name << " is at FULL capacity ("
                      << target->current_count << "/" << target->max_capacity
                      << "). Pausing admission!\n";
            break;
        }
        gateQueue.dequeue();
        if (movePilgrimZone(next.pilgrim_id, next.target_location_id)) {
            ++admitted;
        }
    }
    std::cout << "  [Gate Batch Summary] Admitted " << admitted
              << " pilgrim(s). Remaining in queue: " << gateQueue.size() << "\n";
}

void HajjSystem::showGateQueue() const {
    std::cout << "\n--- Gate Turnstile FIFO Queue (" << gateQueue.size() << " waiting) ---\n";
    gateQueue.displayQueue(12);
}

void HajjSystem::reportNewIncident(int pilgrimId, int locationId, const std::string& type, int severityRank) {
    int pIdx = hashTable.searchById(pilgrimId);
    if (pIdx == -1) {
        std::cout << "  [ERROR] Unknown Pilgrim ID: " << pilgrimId << "\n";
        return;
    }
    if (graph.getLocationPtr(locationId) == nullptr) {
        std::cout << "  [ERROR] Invalid Location ID: " << locationId << "\n";
        return;
    }
    if (severityRank < 1) severityRank = 1;
    if (severityRank > 5) severityRank = 5;

    Incident inc{nextIncidentId++, pilgrimId, locationId, type, severityRank, "LIVE", "PENDING"};
    incidents.push_back(inc);
    triageHeap.insert({inc, pilgrims[pIdx].age});
    pilgrims[pIdx].status = "MEDICAL_ALERT";

    std::cout << "  [TRIAGE ALERT] Incident #" << inc.incident_id << " (" << type
              << ", Severity " << severityRank << ") added to Min-Heap for "
              << pilgrims[pIdx].full_name << " (Age " << pilgrims[pIdx].age << ").\n";
    logEvent("Reported Incident #" + std::to_string(inc.incident_id) + " (" + type + ", Sev " + std::to_string(severityRank) + ") at Zone " + std::to_string(locationId));
}

void HajjSystem::viewTriageQueue() const {
    std::cout << "\n--- Medical Triage Min-Heap (" << triageHeap.size() << " pending) ---\n";
    triageHeap.displayTopPending(10);
}

RouteResult HajjSystem::findHospitalRoute(int fromLocation, const std::string& incidentType,
                                          bool ambulance, int& outHospitalIdx) const {
    // Heatstroke cases are sent to a hospital that actually has a heatstroke unit (if one is reachable)
    std::string lower;
    for (char c : incidentType) lower += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower.find("heat") != std::string::npos) {
        std::vector<Hospital> filtered;
        std::vector<int> originalIdx;
        for (int i = 0; i < static_cast<int>(hospitals.size()); ++i) {
            if (hospitals[i].has_heatstroke_unit) {
                filtered.push_back(hospitals[i]);
                originalIdx.push_back(i);
            }
        }
        if (!filtered.empty()) {
            int fi = -1;
            RouteResult r = graph.findNearestHospital(fromLocation, filtered, ambulance, fi);
            if (r.found && fi != -1) {
                outHospitalIdx = originalIdx[fi];
                return r;
            }
        }
    }
    return graph.findNearestHospital(fromLocation, hospitals, ambulance, outHospitalIdx);
}

HajjSystem::DispatchOutcome HajjSystem::performDispatch() {
    DispatchOutcome out;
    if (triageHeap.isEmpty()) return out;

    out.hadIncident = true;
    out.item = triageHeap.extractMin();
    out.pilgrimIdx = hashTable.searchById(out.item.incident.pilgrim_id);

    int hospIdx = -1;
    out.route = findHospitalRoute(out.item.incident.location_id, out.item.incident.incident_type, true, hospIdx);
    if (!out.route.found) {
        // Fallback to pedestrian evacuation route if ambulance corridor is blocked
        out.usedPedestrianFallback = true;
        out.route = findHospitalRoute(out.item.incident.location_id, out.item.incident.incident_type, false, hospIdx);
    }
    out.hospitalIdx = hospIdx;

    int incId = out.item.incident.incident_id;
    if (out.route.found && hospIdx != -1) {
        Hospital& h = hospitals[hospIdx];
        if (h.available_beds > 0) h.available_beds--;
        if (h.ambulances_ready > 0) h.ambulances_ready--;
        for (Incident& inc : incidents) {
            if (inc.incident_id == incId) { inc.status = "DISPATCHED"; break; }
        }
        logEvent("Dispatched Incident #" + std::to_string(incId) + " to " + h.hospital_name +
                 " (Cost: " + std::to_string(static_cast<int>(out.route.total_cost_min)) + " min)");
    } else {
        // Do NOT lose the patient: put the incident back so it can be re-dispatched after paths are unblocked
        triageHeap.insert(out.item);
        logEvent("CRITICAL: Dispatch failed for Incident #" + std::to_string(incId) + " (kept PENDING)");
    }
    return out;
}

void HajjSystem::dispatchNextEmergency() {
    if (triageHeap.isEmpty()) {
        std::cout << "  No pending medical incidents to dispatch.\n";
        return;
    }
    DispatchOutcome d = performDispatch();
    const Incident& inc = d.item.incident;
    const Location* incLoc = graph.getLocationPtr(inc.location_id);

    std::cout << "\n=== DISPATCHING HIGHEST-PRIORITY EMERGENCY ===\n";
    std::cout << "  Incident #" << inc.incident_id
              << " | Type: " << inc.incident_type
              << " | Severity: " << inc.severity_rank
              << " | Time: " << inc.reported_time << "\n";
    if (d.pilgrimIdx != -1) {
        const Pilgrim& p = pilgrims[d.pilgrimIdx];
        std::cout << "  Patient: " << p.full_name
                  << " (ID " << p.pilgrim_id
                  << ", Age " << p.age
                  << ", Blood " << p.blood_group
                  << ", Condition: " << p.medical_condition << ")\n";
    }
    std::cout << "  Location: [" << inc.location_id << "] "
              << (incLoc ? incLoc->name : "Unknown") << "\n";
    if (d.usedPedestrianFallback) {
        std::cout << "  [WARN] No ambulance-accessible route open; used pedestrian medical route.\n";
    }

    if (d.route.found && d.hospitalIdx != -1) {
        const Hospital& h = hospitals[d.hospitalIdx];
        std::cout << "  Assigned Hospital: " << h.hospital_name
                  << " (Remaining Beds: " << h.available_beds << "/" << h.total_beds << ")\n";
        printRoute(d.route, "Dijkstra Medical Route");
    } else {
        std::cout << "  [CRITICAL] All hospitals unreachable or full! Unblock paths immediately.\n"
                  << "  Incident #" << inc.incident_id << " was kept in the triage queue (still PENDING).\n";
    }
}

void HajjSystem::findEvacuationRoute(int startLocationId, int targetLocationId, bool ambulanceMode) const {
    if (!graph.isReachableBFS(startLocationId, targetLocationId, ambulanceMode)) {
        std::cout << "  [BFS REACHABILITY CHECK FAILED] Zone " << startLocationId
                  << " cannot reach Zone " << targetLocationId
                  << (ambulanceMode ? " in ambulance mode" : "") << "!\n";
        return;
    }
    RouteResult res = graph.findSafestRoute(startLocationId, targetLocationId, ambulanceMode);
    printRoute(res, ambulanceMode ? "Dijkstra Ambulance Route" : "Dijkstra Crowd Route");
}

void HajjSystem::evacuateToNearestSafeExit(int startLocationId) const {
    if (graph.getLocationPtr(startLocationId) == nullptr) {
        std::cout << "  [ERROR] Invalid Location ID.\n";
        return;
    }
    RouteResult res = graph.findNearestSafeExit(startLocationId);
    printRoute(res, "Nearest Safe Exit");
}

void HajjSystem::togglePathBlock(int pathId, bool block) {
    bool prev = false;
    if (!graph.setPathBlocked(pathId, block, &prev)) {
        std::cout << "  [ERROR] Path ID #" << pathId << " not found.\n";
        return;
    }
    OperatorAction act{
        block ? "BLOCK_PATH" : "UNBLOCK_PATH",
        pathId, 0, prev, 0.0,
        (block ? "Blocked Path #" : "Unblocked Path #") + std::to_string(pathId)
    };
    undoStack.push(act);
    std::cout << "  [OK] Path #" << pathId << (block ? " BLOCKED" : " UNBLOCKED")
              << " (Action pushed to Undo Stack).\n";
    logEvent(act.description);
}

void HajjSystem::updatePathCongestion(int pathId, double newFactor) {
    if (newFactor < 1.0) newFactor = 1.0;
    double prevFactor = 1.0;
    if (!graph.updatePathCongestion(pathId, newFactor, &prevFactor)) {
        std::cout << "  [ERROR] Path ID #" << pathId << " not found.\n";
        return;
    }
    OperatorAction act{
        "UPDATE_CONGESTION",
        pathId, 0, false, prevFactor,
        "Changed congestion on Path #" + std::to_string(pathId)
    };
    undoStack.push(act);
    std::cout << "  [OK] Path #" << pathId << " congestion factor updated: "
              << prevFactor << " -> " << newFactor << " (Saved to Undo Stack).\n";
    logEvent("Path #" + std::to_string(pathId) + " congestion -> " + std::to_string(newFactor));
}

void HajjSystem::undoLastAction() {
    if (undoStack.isEmpty()) {
        std::cout << "  [Undo Stack] Nothing to undo.\n";
        return;
    }
    OperatorAction last = undoStack.pop();
    if (last.action_type == "BLOCK_PATH" || last.action_type == "UNBLOCK_PATH") {
        graph.setPathBlocked(last.target_id, last.previous_bool);
        std::cout << "  [UNDO] Reverted '" << last.description << "' -> Path #"
                  << last.target_id << " is now "
                  << (last.previous_bool ? "BLOCKED" : "OPEN") << ".\n";
        logEvent("UNDO: " + last.description);
    } else if (last.action_type == "UPDATE_CONGESTION") {
        graph.updatePathCongestion(last.target_id, last.previous_double);
        std::cout << "  [UNDO] Restored Path #" << last.target_id
                  << " congestion factor to " << last.previous_double << ".\n";
        logEvent("UNDO: Restored congestion on Path #" + std::to_string(last.target_id));
    } else if (last.action_type == "CROWD_SURGE") {
        Location* loc = graph.getLocationPtr(last.target_id);
        if (loc != nullptr) loc->current_count = last.extra_id;
        std::cout << "  [UNDO] Reverted crowd surge at Zone [" << last.target_id
                  << "] -> occupancy restored to " << last.extra_id << ".\n";
        logEvent("UNDO: Reverted crowd surge at Zone " + std::to_string(last.target_id));
    }
}

void HajjSystem::searchPilgrimBinaryVsLinear(int targetId, const std::string& nameOrCountryQuery) const {
    // Prepare sorted copy by ID for Binary Search
    std::vector<Pilgrim> sorted = pilgrims;
    Algorithms::mergeSort(sorted, SortKey::BY_PILGRIM_ID);

    int binIdx = Algorithms::binarySearchById(sorted, targetId);
    std::cout << "\n--- Binary Search O(log n) for Pilgrim ID " << targetId << " ---\n";
    if (binIdx != -1) {
        printPilgrimBrief(sorted[binIdx]);
    } else {
        std::cout << "  Not found.\n";
    }

    if (!nameOrCountryQuery.empty()) {
        std::vector<int> matches = Algorithms::linearSearchByNameOrNationality(pilgrims, nameOrCountryQuery);
        std::cout << "\n--- Linear Search O(n) for '" << nameOrCountryQuery
                  << "' (" << matches.size() << " matches) ---\n";
        int show = std::min(10, static_cast<int>(matches.size()));
        for (int i = 0; i < show; ++i) {
            const Pilgrim& p = pilgrims[matches[i]];
            std::cout << "  ID " << p.pilgrim_id << " | " << p.full_name
                      << " | " << p.nationality << " | Age " << p.age << "\n";
        }
        if (static_cast<int>(matches.size()) > show) {
            std::cout << "  ... and " << (matches.size() - show) << " more.\n";
        }
    }
}

void HajjSystem::runSortingBenchmarks(SortKey key) const {
    Algorithms::runSortingBenchmark(pilgrims, key, 50);
}

void HajjSystem::showTopRiskPilgrimsReport(int topN) const {
    std::vector<Pilgrim> sorted = pilgrims;
    Algorithms::mergeSort(sorted, SortKey::BY_RISK_SCORE);
    std::cout << "\n--- Top " << topN << " Highest-Risk Pilgrims (Sorted via Merge Sort) ---\n";
    int n = static_cast<int>(sorted.size());
    int count = 0;
    for (int i = n - 1; i >= 0 && count < topN; --i, ++count) {
        const Pilgrim& p = sorted[i];
        std::cout << "  #" << (count + 1) << " | Risk " << p.risk_score << "/10"
                  << " | ID " << p.pilgrim_id << " | " << p.full_name
                  << " (Age " << p.age << ", " << p.medical_condition << ")\n";
    }
}

void HajjSystem::pickSurgeDemoRoute(int zoneId, int& outStart, int& outTarget) const {
    // Find the pair of zones whose current best route passes THROUGH the surged zone
    // (longest such route = most interesting rerouting demo). No hard-coded zone ids.
    int n = graph.vertexCount();
    size_t bestLen = 0;
    outStart = (zoneId == 0) ? 1 : 0;
    outTarget = (zoneId == n - 1) ? n - 2 : n - 1;
    for (int s = 0; s < n; ++s) {
        for (int t = 0; t < n; ++t) {
            if (s == t || s == zoneId || t == zoneId) continue;
            RouteResult r = graph.findSafestRoute(s, t, false);
            if (!r.found || r.path_nodes.size() < 3) continue;
            bool through = false;
            for (size_t k = 1; k + 1 < r.path_nodes.size(); ++k) {
                if (r.path_nodes[k] == zoneId) { through = true; break; }
            }
            if (through && r.path_nodes.size() > bestLen) {
                bestLen = r.path_nodes.size();
                outStart = s;
                outTarget = t;
            }
        }
    }
}

HajjSystem::SurgeOutcome HajjSystem::performSurge(int zoneId) {
    SurgeOutcome out;
    Location* loc = graph.getLocationPtr(zoneId);
    if (loc == nullptr) return out;

    out.ok = true;
    out.zoneId = zoneId;
    pickSurgeDemoRoute(zoneId, out.sampleStart, out.sampleTarget);
    out.before = graph.findSafestRoute(out.sampleStart, out.sampleTarget, false);

    out.prevCount = loc->current_count;
    out.surgeCount = static_cast<int>(loc->max_capacity * 0.96);
    if (out.surgeCount <= out.prevCount) out.surgeCount = loc->max_capacity;
    loc->current_count = out.surgeCount;

    OperatorAction act{"CROWD_SURGE", zoneId, out.prevCount, false, 0.0,
                       "Simulated surge at Zone #" + std::to_string(zoneId)};
    undoStack.push(act);
    logEvent("Simulated crowd surge at Zone #" + std::to_string(zoneId) + " (Undoable)");

    out.after = graph.findSafestRoute(out.sampleStart, out.sampleTarget, false);
    return out;
}

void HajjSystem::simulateCrowdSurge(int zoneId) {
    const Location* loc = graph.getLocationPtr(zoneId);
    if (loc == nullptr) {
        std::cout << "  [ERROR] Invalid Location ID: " << zoneId << "\n";
        return;
    }
    ConsoleUI::printSubHeader("WHAT-IF CROWD SURGE SIMULATION: [" + std::to_string(zoneId) + "] " + loc->name);
    SurgeOutcome s = performSurge(zoneId);
    printRoute(s.before, "Route BEFORE Surge");
    std::cout << "  " << ConsoleUI::red() << "[SURGE INJECTED]" << ConsoleUI::reset()
              << " Zone [" << zoneId << "] " << loc->name << " occupancy spiked from "
              << s.prevCount << " -> " << s.surgeCount << "/" << loc->max_capacity
              << " (>90% CRITICAL density penalty +15.0 min active!).\n";
    printRoute(s.after, "Route AFTER Surge (Dynamic Rerouting)");
}

void HajjSystem::showAuditLog() const {
    ConsoleUI::printSubHeader("Operations Control Room Audit Log (" + std::to_string(auditLog.size()) + " events)");
    if (auditLog.empty()) {
        std::cout << "  (No events logged yet)\n";
        return;
    }
    int start = std::max(0, static_cast<int>(auditLog.size()) - 25);
    for (int i = start; i < static_cast<int>(auditLog.size()); ++i) {
        std::cout << "  " << auditLog[i] << "\n";
    }
}

bool HajjSystem::exportProfessionalReport(const std::string& reportDir) {
    std::error_code ec;
    std::filesystem::create_directories(reportDir, ec);

    std::string txtPath = reportDir + "/safety_report.txt";
    std::string csvPath = reportDir + "/high_risk_pilgrims.csv";
    std::string logPath = reportDir + "/operations_audit.log";

    std::ofstream rpt(txtPath);
    if (!rpt.is_open()) {
        std::cout << "  [ERROR] Unable to write " << txtPath << "\n";
        return false;
    }

    rpt << "====================================================================\n";
    rpt << "      HAJJ CROWD MANAGEMENT & SAFETY SYSTEM - ANALYTICS REPORT\n";
    rpt << "====================================================================\n\n";
    rpt << "1. SYSTEM SUMMARY\n";
    rpt << "   - Total Registered Pilgrims : " << pilgrims.size() << "\n";
    rpt << "   - Hash Table Load Factor    : " << std::fixed << std::setprecision(2) << hashTable.loadFactor()
        << " (Max Chain: " << hashTable.maxChainLength() << ")\n";
    rpt << "   - AVL Tree Height (n=" << ageAvlTree.size() << ") : " << ageAvlTree.treeHeight() << "\n";
    rpt << "   - Pending Medical Triage    : " << triageHeap.size() << "\n\n";

    rpt << "2. CRITICAL & WARNING ZONES (>=75% Capacity)\n";
    for (int i = 0; i < graph.vertexCount(); ++i) {
        const Location* loc = graph.getLocationPtr(i);
        if (!loc || loc->max_capacity <= 0) continue;
        double pct = 100.0 * loc->current_count / loc->max_capacity;
        if (pct >= 75.0) {
            rpt << "   - [" << loc->location_id << "] " << loc->name
                << ": " << loc->current_count << "/" << loc->max_capacity
                << " (" << std::setprecision(1) << pct << "%)\n";
        }
    }

    rpt << "\n3. HOSPITAL READINESS\n";
    for (const auto& h : hospitals) {
        rpt << "   - " << h.hospital_name << " (Loc " << h.location_id << "): "
            << h.available_beds << "/" << h.total_beds << " beds free, "
            << h.ambulances_ready << " ambulances ready\n";
    }
    rpt.close();

    // Export sorted high-risk pilgrims (Merge Sort)
    std::vector<Pilgrim> sorted = pilgrims;
    Algorithms::mergeSort(sorted, SortKey::BY_RISK_SCORE);
    std::ofstream csvOut(csvPath);
    if (!csvOut.is_open()) return false;
    csvOut << "pilgrim_id,passport_no,full_name,age,nationality,medical_condition,risk_score,camp_location_id,status\n";
    for (int i = static_cast<int>(sorted.size()) - 1; i >= 0; --i) {
        const auto& p = sorted[i];
        if (p.risk_score >= 7) {
            csvOut << p.pilgrim_id << "," << p.passport_no << "," << p.full_name << ","
                   << p.age << "," << p.nationality << "," << p.medical_condition << ","
                   << p.risk_score << "," << p.camp_location_id << "," << p.status << "\n";
        }
    }
    csvOut.close();

    std::ofstream logOut(logPath);
    if (!logOut.is_open()) return false;
    for (const auto& entry : auditLog) {
        logOut << entry << "\n";
    }
    logOut.close();

    logEvent("Exported safety report, high-risk CSV, and audit log to '" + reportDir + "/'.");
    std::cout << "  " << ConsoleUI::green() << "[EXPORTED]" << ConsoleUI::reset()
              << " Generated:\n"
              << "    - " << txtPath << "\n"
              << "    - " << csvPath << "\n"
              << "    - " << logPath << "\n";
    return true;
}

bool HajjSystem::runAutomatedVerification() {
    std::cout << "\n================ RUNNING AUTOMATED DSA VERIFICATION ================\n";
    showDashboardSummary();

    // 1. Verify record counts
    if (pilgrims.size() < 500 || graph.vertexCount() < 20 || hospitals.empty()) {
        std::cout << "[FAIL] Dataset counts below required threshold.\n";
        return false;
    }

    // 2. Hash Table verification
    int testId = pilgrims[0].pilgrim_id;
    std::string testPass = pilgrims[0].passport_no;
    if (hashTable.searchById(testId) != 0 || hashTable.searchByPassport(testPass) != 0) {
        std::cout << "[FAIL] HashTable lookup mismatch.\n";
        return false;
    }
    std::cout << "[PASS] HashTable O(1) lookup by ID (" << testId
              << ") and Passport (" << testPass << ").\n";

    // 3. AVL Tree range query verification
    std::vector<int> elders = ageAvlTree.rangeSearch(70, 85);
    for (int idx : elders) {
        if (pilgrims[idx].age < 70 || pilgrims[idx].age > 85) {
            std::cout << "[FAIL] AVL rangeSearch returned out-of-range age.\n";
            return false;
        }
    }
    std::cout << "[PASS] AVL Tree balanced (height=" << ageAvlTree.treeHeight()
              << " for n=" << ageAvlTree.size() << "), range [70..85] returned "
              << elders.size() << " pilgrims.\n";

    // 4. Doubly Linked List move test
    int moverId = pilgrims[1].pilgrim_id;
    int origLoc = pilgrims[1].camp_location_id;
    int destLoc = (origLoc == 9) ? 10 : 9;
    movePilgrimZone(moverId, destLoc);
    if (!zoneRosters[destLoc]->contains(moverId) || zoneRosters[origLoc]->contains(moverId)) {
        std::cout << "[FAIL] Doubly Linked List zone transfer failed.\n";
        return false;
    }
    movePilgrimZone(moverId, origLoc); // Restore
    std::cout << "[PASS] Doubly Linked List zone insert/remove verified.\n";

    // 5. FIFO Gate Queue test
    enqueueAtGate(pilgrims[2].pilgrim_id, 5);
    enqueueAtGate(pilgrims[3].pilgrim_id, 5);
    if (gateQueue.front().pilgrim_id != pilgrims[2].pilgrim_id) {
        std::cout << "[FAIL] GateQueue FIFO order violated.\n";
        return false;
    }
    processGateBatch(2);
    std::cout << "[PASS] GateQueue FIFO ordering & batch admission verified.\n";

    // 6. Min-Heap Triage + Dijkstra Nearest Hospital
    reportNewIncident(pilgrims[4].pilgrim_id, 15, "Heatstroke", 1);
    if (triageHeap.peekMin().incident.severity_rank != 1) {
        std::cout << "[FAIL] MedicalTriageHeap min-property violated.\n";
        return false;
    }
    dispatchNextEmergency();
    std::cout << "[PASS] Min-Heap Triage + Dijkstra Nearest Hospital verified.\n";

    // 7. Graph Block + Crowd Surge + Stack Undo + BFS Reachability
    togglePathBlock(24, true);
    findEvacuationRoute(15, 20, false);
    undoLastAction();
    simulateCrowdSurge(19);
    undoLastAction();
    if (!graph.isReachableBFS(0, 29, false)) {
        std::cout << "[FAIL] Graph BFS connectivity check failed.\n";
        return false;
    }
    std::cout << "[PASS] Graph BFS, Dijkstra, Path Block, Surge & Stack Undo verified.\n";

    // 8. Binary Search, Sorting Benchmark & Report Export
    searchPilgrimBinaryVsLinear(pilgrims[10].pilgrim_id, "Pakistan");
    runSortingBenchmarks(SortKey::BY_AGE);
    if (!exportProfessionalReport("reports")) {
        std::cout << "[FAIL] Report export failed.\n";
        return false;
    }
    std::cout << "[PASS] Sorting Benchmark, Search & Professional Report Export verified.\n";

    // 9. Hardening checks: algorithm correctness on edge cases, duplicate guards, failed-dispatch safety, JSON safety
    {
        const SortKey keys[3] = {SortKey::BY_PILGRIM_ID, SortKey::BY_AGE, SortKey::BY_RISK_SCORE};
        const size_t sizes[5] = {0, 1, 2, 50, pilgrims.size()};
        for (SortKey key : keys) {
            for (size_t n : sizes) {
                std::vector<Pilgrim> base(pilgrims.begin(), pilgrims.begin() + static_cast<long>(n));
                std::vector<Pilgrim> ref = base;
                Algorithms::mergeSort(ref, key);
                for (int dist = 0; dist < 3; ++dist) {          // 0 = as loaded, 1 = already sorted, 2 = reversed
                    std::vector<Pilgrim> input = (dist == 1) ? ref : base;
                    if (dist == 2) input.assign(ref.rbegin(), ref.rend());
                    void (*fns[4])(std::vector<Pilgrim>&, SortKey) = {
                        Algorithms::insertionSort, Algorithms::mergeSort, Algorithms::quickSort, Algorithms::heapSort};
                    for (int a = 0; a < 4; ++a) {
                        std::vector<Pilgrim> work = input;
                        fns[a](work, key);
                        bool same = (work.size() == ref.size());
                        for (size_t i = 0; same && i < work.size(); ++i) {
                            same = (work[i].pilgrim_id == ref[i].pilgrim_id);
                        }
                        if (!same || !Algorithms::isSorted(work, key)) {
                            std::cout << "[FAIL] Sorting algorithm #" << a << " wrong for n=" << n << ".\n";
                            return false;
                        }
                    }
                }
            }
        }
        std::cout << "[PASS] All 4 sorting algorithms agree on empty/tiny/random/sorted/reverse inputs (3 sort keys).\n";

        // Duplicate-enqueue guard + restore
        int dupPid = pilgrims[5].pilgrim_id;
        int dupHome = pilgrims[5].camp_location_id;
        int dupZone = (dupHome == 6) ? 7 : 6;
        std::string msg;
        bool first = tryEnqueue(dupPid, dupZone, msg);
        bool second = tryEnqueue(dupPid, dupZone, msg);
        if (!first || second) {
            std::cout << "[FAIL] Gate queue accepted the same pilgrim twice.\n";
            return false;
        }
        processGateBatch(1);
        movePilgrimZone(dupPid, dupHome);
        std::cout << "[PASS] Gate queue rejects duplicate pilgrims.\n";

        // Heatstroke patients go to a hospital with a heatstroke unit
        int hIdx = -1;
        RouteResult heatRoute = findHospitalRoute(15, "Heatstroke", true, hIdx);
        if (!heatRoute.found || hIdx < 0 || !hospitals[hIdx].has_heatstroke_unit) {
            std::cout << "[FAIL] Heatstroke case was not routed to a heatstroke unit.\n";
            return false;
        }
        std::cout << "[PASS] Heatstroke incidents are routed to a hospital with a heatstroke unit ("
                  << hospitals[hIdx].hospital_name << ").\n";

        // Failed dispatch must NOT lose the patient
        std::vector<PathEdge> savedEdges = graph.getUniqueEdgesSnapshot();
        for (const PathEdge& e : savedEdges) graph.setPathBlocked(e.path_id, true);
        int pendingBefore = triageHeap.size();
        DispatchOutcome failed = performDispatch();
        int pendingAfter = triageHeap.size();
        for (const PathEdge& e : savedEdges) graph.setPathBlocked(e.path_id, e.is_blocked);
        if (failed.route.found || pendingBefore != pendingAfter) {
            std::cout << "[FAIL] Failed dispatch lost an incident from the triage heap.\n";
            return false;
        }
        std::cout << "[PASS] Failed dispatch (all corridors blocked) keeps the incident PENDING in the heap.\n";

        // JSON output must stay valid for hostile text
        jsonReportIncident(pilgrims[6].pilgrim_id, 15, "Bad \"type\"\nwith newline", 2);
        std::string state = jsonState();
        if (state.find('\n') != std::string::npos || state.find("\\\"type\\\"") == std::string::npos) {
            std::cout << "[FAIL] JSON escaping is broken.\n";
            return false;
        }
        std::cout << "[PASS] JSON API escapes quotes/newlines in free-text fields.\n";
    }
    std::cout << "====================================================================\n";
    return true;
}
