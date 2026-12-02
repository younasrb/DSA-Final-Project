#include "HajjSystem.h"
#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <sstream>

namespace {
std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(static_cast<unsigned char>(c)));
                    out += buf;
                } else {
                    out += c;
                }
                break;
        }
    }
    return out;
}

std::string pilgrimToJson(const Pilgrim& p, const HajjGraph& graph) {
    const Location* loc = graph.getLocationPtr(p.camp_location_id);
    std::ostringstream ss;
    ss << "{"
       << "\"pilgrim_id\":" << p.pilgrim_id << ","
       << "\"passport_no\":\"" << escapeJson(p.passport_no) << "\","
       << "\"full_name\":\"" << escapeJson(p.full_name) << "\","
       << "\"age\":" << p.age << ","
       << "\"gender\":\"" << std::string(1, p.gender) << "\","
       << "\"nationality\":\"" << escapeJson(p.nationality) << "\","
       << "\"blood_group\":\"" << escapeJson(p.blood_group) << "\","
       << "\"medical_condition\":\"" << escapeJson(p.medical_condition) << "\","
       << "\"risk_score\":" << p.risk_score << ","
       << "\"camp_location_id\":" << p.camp_location_id << ","
       << "\"camp_name\":\"" << escapeJson(loc ? loc->name : "Unknown") << "\","
       << "\"group_id\":\"" << escapeJson(p.group_id) << "\","
       << "\"status\":\"" << escapeJson(p.status) << "\""
       << "}";
    return ss.str();
}

std::string routeToJson(const RouteResult& r, const HajjGraph& graph, const std::string& label) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1);
    ss << "{"
       << "\"found\":" << (r.found ? "true" : "false") << ","
       << "\"label\":\"" << escapeJson(label) << "\","
       << "\"target_id\":" << r.target_id << ","
       << "\"total_cost_min\":" << r.total_cost_min << ","
       << "\"total_distance_meters\":" << static_cast<long long>(r.total_distance_meters) << ","
       << "\"path\":[";
    for (size_t i = 0; i < r.path_nodes.size(); ++i) {
        int nid = r.path_nodes[i];
        const Location* loc = graph.getLocationPtr(nid);
        ss << "{\"id\":" << nid << ",\"name\":\"" << escapeJson(loc ? loc->name : "?") << "\"}";
        if (i + 1 < r.path_nodes.size()) ss << ",";
    }
    ss << "]}";
    return ss.str();
}
} // namespace

std::string HajjSystem::jsonState() const {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    ss << "{"
       << "\"summary\":{"
       << "\"pilgrims\":" << pilgrims.size() << ","
       << "\"hash_entries\":" << hashTable.size() << ","
       << "\"hash_load_factor\":" << hashTable.loadFactor() << ","
       << "\"hash_max_chain\":" << hashTable.maxChainLength() << ","
       << "\"avl_nodes\":" << ageAvlTree.size() << ","
       << "\"avl_height\":" << ageAvlTree.treeHeight() << ","
       << "\"vertices\":" << graph.vertexCount() << ","
       << "\"edges\":" << initialPaths.size() << ","
       << "\"pending_triage\":" << triageHeap.size() << ","
       << "\"gate_queue\":" << gateQueue.size() << ","
       << "\"undo_stack\":" << undoStack.size()
       << "},";

    std::vector<Location> locs = graph.getLocationsSnapshot();
    ss << "\"locations\":[";
    for (size_t i = 0; i < locs.size(); ++i) {
        const auto& l = locs[i];
        int rosterSz = (l.location_id >= 0 && l.location_id < static_cast<int>(zoneRosters.size()))
                     ? zoneRosters[l.location_id]->size() : 0;
        ss << "{"
           << "\"id\":" << l.location_id << ","
           << "\"name\":\"" << escapeJson(l.name) << "\","
           << "\"type\":\"" << escapeJson(l.zone_type) << "\","
           << "\"max_capacity\":" << l.max_capacity << ","
           << "\"current_count\":" << l.current_count << ","
           << "\"roster_count\":" << rosterSz << ","
           << "\"x\":" << l.x_coord << ","
           << "\"y\":" << l.y_coord << ","
           << "\"is_safe_exit\":" << (l.is_safe_exit ? "true" : "false")
           << "}";
        if (i + 1 < locs.size()) ss << ",";
    }
    ss << "],";

    std::vector<PathEdge> edges = graph.getUniqueEdgesSnapshot();
    ss << "\"paths\":[";
    for (size_t i = 0; i < edges.size(); ++i) {
        const auto& e = edges[i];
        ss << "{"
           << "\"path_id\":" << e.path_id << ","
           << "\"from\":" << e.from_location_id << ","
           << "\"to\":" << e.to_location_id << ","
           << "\"distance\":" << e.distance_meters << ","
           << "\"base_min\":" << e.base_walk_min << ","
           << "\"congestion\":" << e.congestion_factor << ","
           << "\"blocked\":" << (e.is_blocked ? "true" : "false") << ","
           << "\"ambulance\":" << (e.ambulance_accessible ? "true" : "false")
           << "}";
        if (i + 1 < edges.size()) ss << ",";
    }
    ss << "],";

    ss << "\"hospitals\":[";
    for (size_t i = 0; i < hospitals.size(); ++i) {
        const auto& h = hospitals[i];
        ss << "{"
           << "\"id\":" << h.hospital_id << ","
           << "\"location_id\":" << h.location_id << ","
           << "\"name\":\"" << escapeJson(h.hospital_name) << "\","
           << "\"total_beds\":" << h.total_beds << ","
           << "\"available_beds\":" << h.available_beds << ","
           << "\"ambulances\":" << h.ambulances_ready << ","
           << "\"heatstroke_unit\":" << (h.has_heatstroke_unit ? "true" : "false")
           << "}";
        if (i + 1 < hospitals.size()) ss << ",";
    }
    ss << "],";

    std::vector<TriageItem> triage = triageHeap.snapshot(15);
    ss << "\"triage\":[";
    for (size_t i = 0; i < triage.size(); ++i) {
        const auto& t = triage[i];
        const Location* loc = graph.getLocationPtr(t.incident.location_id);
        ss << "{"
           << "\"incident_id\":" << t.incident.incident_id << ","
           << "\"pilgrim_id\":" << t.incident.pilgrim_id << ","
           << "\"location_id\":" << t.incident.location_id << ","
           << "\"location_name\":\"" << escapeJson(loc ? loc->name : "Unknown") << "\","
           << "\"type\":\"" << escapeJson(t.incident.incident_type) << "\","
           << "\"severity\":" << t.incident.severity_rank << ","
           << "\"age\":" << t.pilgrim_age << ","
           << "\"time\":\"" << escapeJson(t.incident.reported_time) << "\""
           << "}";
        if (i + 1 < triage.size()) ss << ",";
    }
    ss << "],";

    std::vector<GateEntry> q = gateQueue.snapshot(25);
    ss << "\"gate_queue\":[";
    for (size_t i = 0; i < q.size(); ++i) {
        ss << "{"
           << "\"pilgrim_id\":" << q[i].pilgrim_id << ","
           << "\"name\":\"" << escapeJson(q[i].full_name) << "\","
           << "\"group_id\":\"" << escapeJson(q[i].group_id) << "\","
           << "\"target_id\":" << q[i].target_location_id
           << "}";
        if (i + 1 < q.size()) ss << ",";
    }
    ss << "],";

    ss << "\"audit_log\":[";
    int start = std::max(0, static_cast<int>(auditLog.size()) - 20);
    for (int i = start; i < static_cast<int>(auditLog.size()); ++i) {
        ss << "\"" << escapeJson(auditLog[i]) << "\"";
        if (i + 1 < static_cast<int>(auditLog.size())) ss << ",";
    }
    ss << "]}";
    return ss.str();
}

std::string HajjSystem::jsonLookupPilgrim(int id, const std::string& passport) const {
    int idx = -1;
    std::string mode;
    if (id > 0) {
        idx = hashTable.searchById(id);
        mode = "Hash Table O(1) by Pilgrim ID";
    } else if (!passport.empty()) {
        idx = hashTable.searchByPassport(passport);
        mode = "Hash Table O(1) by Passport";
    }
    if (idx == -1) {
        return "{\"found\":false,\"message\":\"Pilgrim not found in Hash Table.\"}";
    }
    return "{\"found\":true,\"method\":\"" + escapeJson(mode) + "\",\"pilgrim\":" +
           pilgrimToJson(pilgrims[idx], graph) + "}";
}

std::string HajjSystem::jsonAgeRange(int minAge, int maxAge) const {
    if (minAge > maxAge) std::swap(minAge, maxAge);
    std::vector<int> indices = ageAvlTree.rangeSearch(minAge, maxAge);
    std::ostringstream ss;
    ss << "{"
       << "\"total_matches\":" << indices.size() << ","
       << "\"avl_height\":" << ageAvlTree.treeHeight() << ","
       << "\"items\":[";
    int limit = std::min(50, static_cast<int>(indices.size()));
    for (int i = 0; i < limit; ++i) {
        ss << pilgrimToJson(pilgrims[indices[i]], graph);
        if (i + 1 < limit) ss << ",";
    }
    ss << "]}";
    return ss.str();
}

std::string HajjSystem::jsonSearchText(const std::string& query) const {
    std::vector<int> matches = Algorithms::linearSearchByNameOrNationality(pilgrims, query);
    std::ostringstream ss;
    ss << "{\"total_matches\":" << matches.size() << ",\"items\":[";
    int limit = std::min(40, static_cast<int>(matches.size()));
    for (int i = 0; i < limit; ++i) {
        ss << pilgrimToJson(pilgrims[matches[i]], graph);
        if (i + 1 < limit) ss << ",";
    }
    ss << "]}";
    return ss.str();
}

std::string HajjSystem::jsonZoneRoster(int locId) const {
    const Location* loc = graph.getLocationPtr(locId);
    if (!loc || locId < 0 || locId >= static_cast<int>(zoneRosters.size())) {
        return "{\"ok\":false,\"message\":\"Invalid Location ID\"}";
    }
    std::vector<RosterItem> roster = zoneRosters[locId]->snapshot(40);
    std::ostringstream ss;
    ss << "{\"ok\":true,\"location_id\":" << locId
       << ",\"location_name\":\"" << escapeJson(loc->name) << "\""
       << ",\"total_roster\":" << zoneRosters[locId]->size()
       << ",\"items\":[";
    for (size_t i = 0; i < roster.size(); ++i) {
        ss << "{\"pilgrim_id\":" << roster[i].pilgrim_id
           << ",\"name\":\"" << escapeJson(roster[i].full_name) << "\""
           << ",\"risk\":" << roster[i].risk_score << "}";
        if (i + 1 < roster.size()) ss << ",";
    }
    ss << "]}";
    return ss.str();
}

std::string HajjSystem::jsonGateEnqueue(int pid, int locId) {
    std::string msg;
    bool ok = tryEnqueue(pid, locId, msg);
    return std::string("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":\"" + escapeJson(msg) + "\"}";
}

std::string HajjSystem::jsonGateAdmit(int batch) {
    if (gateQueue.isEmpty()) return "{\"ok\":false,\"message\":\"Gate Queue is empty.\"}";
    if (batch < 1) batch = 1;
    int before = gateQueue.size();
    processGateBatch(batch);
    int admitted = before - gateQueue.size();
    bool held = (admitted == 0);
    return std::string("{\"ok\":") + (held ? "false" : "true") + ",\"message\":\"" +
           (held ? "Admission paused: target zone is at FULL capacity. "
                 : "Admitted " + std::to_string(admitted) + " pilgrim(s) in FIFO order. ") +
           "Remaining: " + std::to_string(gateQueue.size()) + ".\"}";
}

std::string HajjSystem::jsonReportIncident(int pid, int locId, const std::string& type, int sev) {
    if (hashTable.searchById(pid) == -1) return "{\"ok\":false,\"message\":\"Pilgrim ID not found.\"}";
    if (!graph.getLocationPtr(locId)) return "{\"ok\":false,\"message\":\"Invalid Location ID.\"}";
    reportNewIncident(pid, locId, type.empty() ? "Heatstroke" : type, sev);
    return "{\"ok\":true,\"message\":\"Incident added to Medical Triage Min-Heap.\"}";
}

std::string HajjSystem::jsonDispatchNext() {
    if (triageHeap.isEmpty()) {
        return "{\"ok\":false,\"message\":\"No pending incidents in Min-Heap.\"}";
    }
    DispatchOutcome d = performDispatch();
    bool dispatched = d.route.found && d.hospitalIdx != -1;
    std::string hospName = dispatched ? hospitals[d.hospitalIdx].hospital_name : "NONE";

    std::ostringstream ss;
    ss << "{\"ok\":" << (dispatched ? "true" : "false")
       << ",\"incident_id\":" << d.item.incident.incident_id
       << ",\"type\":\"" << escapeJson(d.item.incident.incident_type) << "\""
       << ",\"severity\":" << d.item.incident.severity_rank
       << ",\"patient\":\"" << escapeJson(d.pilgrimIdx != -1 ? pilgrims[d.pilgrimIdx].full_name : "Unknown") << "\""
       << ",\"hospital\":\"" << escapeJson(hospName) << "\""
       << ",\"route\":" << routeToJson(d.route, graph, d.usedPedestrianFallback ? "Pedestrian Medical Route (ambulance blocked)" : "Ambulance Dispatch Route")
       << "}";
    return ss.str();
}

std::string HajjSystem::jsonRoute(int startId, int targetId, bool ambulance, bool nearestExit) const {
    if (!graph.getLocationPtr(startId)) {
        return "{\"ok\":false,\"message\":\"Invalid Start Location ID.\"}";
    }
    RouteResult r;
    std::string label;
    if (nearestExit) {
        r = graph.findNearestSafeExit(startId);
        label = "Dijkstra Nearest Safe Exit";
    } else {
        if (!graph.getLocationPtr(targetId)) {
            return "{\"ok\":false,\"message\":\"Invalid Destination Location ID.\"}";
        }
        r = graph.findSafestRoute(startId, targetId, ambulance);
        label = ambulance ? "Dijkstra Ambulance Route" : "Dijkstra Safest Crowd Route";
    }
    return "{\"ok\":" + std::string(r.found ? "true" : "false") + ",\"route\":" + routeToJson(r, graph, label) + "}";
}

std::string HajjSystem::jsonToggleBlock(int pathId, bool block) {
    bool prev = false;
    if (!graph.setPathBlocked(pathId, block, &prev)) {
        return "{\"ok\":false,\"message\":\"Path ID not found.\"}";
    }
    OperatorAction act{block ? "BLOCK_PATH" : "UNBLOCK_PATH", pathId, 0, prev, 0.0,
                       (block ? "Blocked Path #" : "Unblocked Path #") + std::to_string(pathId)};
    undoStack.push(act);
    logEvent(act.description);
    return "{\"ok\":true,\"message\":\"" + escapeJson(act.description) + " (Saved to Undo Stack).\"}";
}

std::string HajjSystem::jsonSetCongestion(int pathId, double factor) {
    if (factor < 1.0) factor = 1.0;
    double prev = 1.0;
    if (!graph.updatePathCongestion(pathId, factor, &prev)) {
        return "{\"ok\":false,\"message\":\"Path ID not found.\"}";
    }
    OperatorAction act{"UPDATE_CONGESTION", pathId, 0, false, prev,
                       "Congestion Path #" + std::to_string(pathId)};
    undoStack.push(act);
    logEvent("Path #" + std::to_string(pathId) + " congestion -> " + std::to_string(factor));
    return "{\"ok\":true,\"message\":\"Updated Path #" + std::to_string(pathId) + " congestion factor.\"}";
}

std::string HajjSystem::jsonCrowdSurge(int zoneId) {
    if (!graph.getLocationPtr(zoneId)) return "{\"ok\":false,\"message\":\"Invalid Zone ID.\"}";
    SurgeOutcome s = performSurge(zoneId);
    const Location* loc = graph.getLocationPtr(zoneId);
    std::ostringstream ss;
    ss << "{\"ok\":true,"
       << "\"zone_id\":" << zoneId << ","
       << "\"zone_name\":\"" << escapeJson(loc->name) << "\","
       << "\"prev_count\":" << s.prevCount << ","
       << "\"surge_count\":" << s.surgeCount << ","
       << "\"max_capacity\":" << loc->max_capacity << ","
       << "\"before_route\":" << routeToJson(s.before, graph, "Before Surge") << ","
       << "\"after_route\":" << routeToJson(s.after, graph, "After Surge (Rerouted)")
       << "}";
    return ss.str();
}

std::string HajjSystem::jsonUndo() {
    if (undoStack.isEmpty()) {
        return "{\"ok\":false,\"message\":\"Undo Stack is empty.\"}";
    }
    undoLastAction();
    return "{\"ok\":true,\"message\":\"Reverted last operator action from Stack.\"}";
}

std::string HajjSystem::jsonBenchmark(int keyInt) const {
    SortKey key = SortKey::BY_AGE;
    std::string keyLabel = "Age";
    if (keyInt == 1) { key = SortKey::BY_PILGRIM_ID; keyLabel = "Pilgrim ID"; }
    else if (keyInt == 3) { key = SortKey::BY_RISK_SCORE; keyLabel = "Risk Score"; }

    std::vector<BenchmarkRow> rows = Algorithms::computeSortingBenchmark(pilgrims, key, 40);
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(1);
    ss << "{\"n\":" << pilgrims.size() << ",\"key\":\"" << keyLabel << "\",\"rows\":[";
    for (size_t i = 0; i < rows.size(); ++i) {
        ss << "{"
           << "\"algorithm\":\"" << escapeJson(rows[i].algorithm) << "\","
           << "\"random_us\":" << rows[i].random_us << ","
           << "\"sorted_us\":" << rows[i].sorted_us << ","
           << "\"reverse_us\":" << rows[i].reverse_us << ","
           << "\"verified\":" << (rows[i].verified ? "true" : "false")
           << "}";
        if (i + 1 < rows.size()) ss << ",";
    }
    ss << "]}";
    return ss.str();
}

std::string HajjSystem::jsonExportReport() {
    bool ok = exportProfessionalReport("reports");
    if (!ok) return "{\"ok\":false,\"message\":\"Failed to export reports.\"}";
    return "{\"ok\":true,\"message\":\"Exported reports/safety_report.txt, reports/high_risk_pilgrims.csv, and reports/operations_audit.log.\"}";
}
