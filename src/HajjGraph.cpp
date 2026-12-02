#include "HajjGraph.h"
#include "ConsoleUI.h"
#include "CustomStack.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>

namespace {
struct HeapPair {
    double cost;
    int vertex;
};

// Custom Binary Min-Heap for Dijkstra's priority queue (replaces std::priority_queue)
class DijkstraMinHeap {
private:
    HeapPair* arr;
    int cap;
    int sz;

    void resize() {
        int newCap = cap * 2;
        HeapPair* next = new HeapPair[newCap];
        for (int i = 0; i < sz; ++i) next[i] = arr[i];
        delete[] arr;
        arr = next;
        cap = newCap;
    }

    void heapifyUp(int idx) {
        while (idx > 0) {
            int p = (idx - 1) / 2;
            if (arr[idx].cost < arr[p].cost) {
                std::swap(arr[idx], arr[p]);
                idx = p;
            } else {
                break;
            }
        }
    }

    void heapifyDown(int idx) {
        while (true) {
            int l = 2 * idx + 1;
            int r = 2 * idx + 2;
            int smallest = idx;
            if (l < sz && arr[l].cost < arr[smallest].cost) smallest = l;
            if (r < sz && arr[r].cost < arr[smallest].cost) smallest = r;
            if (smallest != idx) {
                std::swap(arr[idx], arr[smallest]);
                idx = smallest;
            } else {
                break;
            }
        }
    }

public:
    DijkstraMinHeap(int initialCap = 128) : cap(initialCap), sz(0) {
        arr = new HeapPair[cap];
    }
    ~DijkstraMinHeap() {
        delete[] arr;
    }
    bool empty() const { return sz == 0; }
    void push(double cost, int vertex) {
        if (sz == cap) resize();
        arr[sz] = {cost, vertex};
        heapifyUp(sz);
        ++sz;
    }
    HeapPair pop() {
        HeapPair top = arr[0];
        arr[0] = arr[sz - 1];
        --sz;
        if (sz > 0) heapifyDown(0);
        return top;
    }
};

std::vector<int> reconstructPathWithStack(int targetId, const std::vector<int>& parent) {
    CustomStack<int> pathStack;
    int curr = targetId;
    while (curr != -1) {
        pathStack.push(curr);
        curr = parent[curr];
    }
    std::vector<int> ordered;
    while (!pathStack.isEmpty()) {
        ordered.push_back(pathStack.pop());
    }
    return ordered;
}
} // namespace

HajjGraph::HajjGraph() : numVertices(0), adjList(nullptr) {}

HajjGraph::~HajjGraph() {
    clearGraph();
}

void HajjGraph::clearGraph() {
    if (adjList != nullptr) {
        for (int i = 0; i < numVertices; ++i) {
            AdjNode* curr = adjList[i];
            while (curr != nullptr) {
                AdjNode* nxt = curr->next;
                delete curr;
                curr = nxt;
            }
        }
        delete[] adjList;
        adjList = nullptr;
    }
    locations.clear();
    numVertices = 0;
}

void HajjGraph::buildGraph(const std::vector<Location>& locs, const std::vector<PathEdge>& edges) {
    clearGraph();
    int maxId = -1;
    for (const auto& loc : locs) {
        if (loc.location_id > maxId) maxId = loc.location_id;
    }
    numVertices = maxId + 1;
    locations.resize(numVertices);
    for (const auto& loc : locs) {
        if (loc.location_id >= 0 && loc.location_id < numVertices) {
            locations[loc.location_id] = loc;
        }
    }

    adjList = new AdjNode*[numVertices];
    for (int i = 0; i < numVertices; ++i) {
        adjList[i] = nullptr;
    }

    for (const auto& e : edges) {
        if (e.from_location_id < 0 || e.from_location_id >= numVertices ||
            e.to_location_id < 0 || e.to_location_id >= numVertices) {
            continue;
        }
        // Undirected graph: insert both u -> v and v -> u
        adjList[e.from_location_id] = new AdjNode{
            e.to_location_id, e.path_id, e.distance_meters, e.base_walk_min,
            e.congestion_factor, e.is_blocked, e.ambulance_accessible, adjList[e.from_location_id]
        };
        adjList[e.to_location_id] = new AdjNode{
            e.from_location_id, e.path_id, e.distance_meters, e.base_walk_min,
            e.congestion_factor, e.is_blocked, e.ambulance_accessible, adjList[e.to_location_id]
        };
    }
}

Location* HajjGraph::getLocationPtr(int locationId) {
    if (locationId < 0 || locationId >= numVertices) return nullptr;
    return &locations[locationId];
}

const Location* HajjGraph::getLocationPtr(int locationId) const {
    if (locationId < 0 || locationId >= numVertices) return nullptr;
    return &locations[locationId];
}

int HajjGraph::vertexCount() const {
    return numVertices;
}

double HajjGraph::computeDensityPenalty(int locationId) const {
    if (locationId < 0 || locationId >= numVertices) return 0.0;
    const Location& loc = locations[locationId];
    if (loc.max_capacity <= 0) return 0.0;
    double ratio = static_cast<double>(loc.current_count) / static_cast<double>(loc.max_capacity);
    if (ratio >= 0.90) return 15.0; // Severe overcrowding penalty
    if (ratio >= 0.75) return 5.0;  // Moderate crowd slowdown
    return 0.0;
}

double HajjGraph::computeEffectiveWeight(const AdjNode* edge, bool isEmergencyVehicle) const {
    const double INF = std::numeric_limits<double>::infinity();
    if (edge->is_blocked) return INF;
    if (isEmergencyVehicle && !edge->ambulance_accessible) return INF;
    return edge->base_walk_min * edge->congestion_factor + computeDensityPenalty(edge->neighbor_id);
}

bool HajjGraph::setPathBlocked(int pathId, bool blocked, bool* outPreviousState) {
    bool updated = false;
    for (int i = 0; i < numVertices; ++i) {
        AdjNode* curr = adjList[i];
        while (curr != nullptr) {
            if (curr->path_id == pathId) {
                if (!updated && outPreviousState != nullptr) {
                    *outPreviousState = curr->is_blocked;
                }
                curr->is_blocked = blocked;
                updated = true;
            }
            curr = curr->next;
        }
    }
    return updated;
}

bool HajjGraph::updatePathCongestion(int pathId, double newFactor, double* outPreviousFactor) {
    bool updated = false;
    for (int i = 0; i < numVertices; ++i) {
        AdjNode* curr = adjList[i];
        while (curr != nullptr) {
            if (curr->path_id == pathId) {
                if (!updated && outPreviousFactor != nullptr) {
                    *outPreviousFactor = curr->congestion_factor;
                }
                curr->congestion_factor = newFactor;
                updated = true;
            }
            curr = curr->next;
        }
    }
    return updated;
}

bool HajjGraph::isReachableBFS(int startId, int targetId, bool isEmergencyVehicle) const {
    if (startId < 0 || startId >= numVertices || targetId < 0 || targetId >= numVertices) {
        return false;
    }
    if (startId == targetId) return true;

    std::vector<bool> visited(numVertices, false);
    int* q = new int[numVertices];
    int front = 0, rear = 0;

    visited[startId] = true;
    q[rear++] = startId;

    bool reachable = false;
    while (front < rear) {
        int u = q[front++];
        if (u == targetId) {
            reachable = true;
            break;
        }
        AdjNode* curr = adjList[u];
        while (curr != nullptr) {
            if (!curr->is_blocked && (!isEmergencyVehicle || curr->ambulance_accessible)) {
                int v = curr->neighbor_id;
                if (!visited[v]) {
                    visited[v] = true;
                    q[rear++] = v;
                }
            }
            curr = curr->next;
        }
    }

    delete[] q;
    return reachable;
}

void HajjGraph::runDijkstraAll(int startId, bool isEmergencyVehicle, int earlyStopTargetId,
                               std::vector<double>& dist, std::vector<double>& distMeters,
                               std::vector<int>& parent) const {
    const double INF = std::numeric_limits<double>::infinity();
    dist.assign(numVertices, INF);
    distMeters.assign(numVertices, 0.0);
    parent.assign(numVertices, -1);
    std::vector<bool> visited(numVertices, false);

    DijkstraMinHeap pq(numVertices * 2);
    dist[startId] = 0.0;
    pq.push(0.0, startId);

    while (!pq.empty()) {
        HeapPair top = pq.pop();
        int u = top.vertex;
        if (visited[u]) continue;
        visited[u] = true;

        if (earlyStopTargetId != -1 && u == earlyStopTargetId) break;

        AdjNode* curr = adjList[u];
        while (curr != nullptr) {
            double w = computeEffectiveWeight(curr, isEmergencyVehicle);
            int v = curr->neighbor_id;
            if (w < INF && !visited[v] && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                distMeters[v] = distMeters[u] + curr->distance_meters;
                parent[v] = u;
                pq.push(dist[v], v);
            }
            curr = curr->next;
        }
    }
}

RouteResult HajjGraph::findSafestRoute(int startId, int targetId, bool isEmergencyVehicle) const {
    RouteResult res{false, targetId, 0.0, 0.0, {}};
    if (startId < 0 || startId >= numVertices || targetId < 0 || targetId >= numVertices) {
        return res;
    }

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist, distMeters;
    std::vector<int> parent;
    runDijkstraAll(startId, isEmergencyVehicle, targetId, dist, distMeters, parent);

    if (dist[targetId] < INF) {
        res.found = true;
        res.total_cost_min = dist[targetId];
        res.total_distance_meters = distMeters[targetId];
        res.path_nodes = reconstructPathWithStack(targetId, parent);
    }
    return res;
}

RouteResult HajjGraph::findNearestHospital(int startId, const std::vector<Hospital>& hospitals,
                                           bool isEmergencyVehicle, int& outHospitalIndex) const {
    RouteResult res{false, -1, 0.0, 0.0, {}};
    outHospitalIndex = -1;
    if (startId < 0 || startId >= numVertices) return res;

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist, distMeters;
    std::vector<int> parent;
    runDijkstraAll(startId, isEmergencyVehicle, -1, dist, distMeters, parent);

    double bestCost = INF;
    int bestLoc = -1;
    for (int i = 0; i < static_cast<int>(hospitals.size()); ++i) {
        if (hospitals[i].available_beds <= 0) continue;
        int hLoc = hospitals[i].location_id;
        if (hLoc >= 0 && hLoc < numVertices && dist[hLoc] < bestCost) {
            bestCost = dist[hLoc];
            bestLoc = hLoc;
            outHospitalIndex = i;
        }
    }

    if (bestLoc != -1) {
        res.found = true;
        res.target_id = bestLoc;
        res.total_cost_min = bestCost;
        res.total_distance_meters = distMeters[bestLoc];
        res.path_nodes = reconstructPathWithStack(bestLoc, parent);
    }
    return res;
}

RouteResult HajjGraph::findNearestSafeExit(int startId) const {
    RouteResult res{false, -1, 0.0, 0.0, {}};
    if (startId < 0 || startId >= numVertices) return res;

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist, distMeters;
    std::vector<int> parent;
    runDijkstraAll(startId, false, -1, dist, distMeters, parent);

    double bestCost = INF;
    int bestLoc = -1;
    for (int i = 0; i < numVertices; ++i) {
        if (locations[i].is_safe_exit && dist[i] < bestCost) {
            bestCost = dist[i];
            bestLoc = i;
        }
    }

    if (bestLoc != -1) {
        res.found = true;
        res.target_id = bestLoc;
        res.total_cost_min = bestCost;
        res.total_distance_meters = distMeters[bestLoc];
        res.path_nodes = reconstructPathWithStack(bestLoc, parent);
    }
    return res;
}

void HajjGraph::displayBlockedPaths() const {
    ConsoleUI::printSubHeader("Currently Blocked Paths");
    std::vector<int> seenIds;
    bool any = false;
    for (int i = 0; i < numVertices; ++i) {
        AdjNode* curr = adjList[i];
        while (curr != nullptr) {
            if (curr->is_blocked) {
                bool seen = false;
                for (int id : seenIds) {
                    if (id == curr->path_id) { seen = true; break; }
                }
                if (!seen) {
                    seenIds.push_back(curr->path_id);
                    std::cout << "  " << ConsoleUI::red() << "[BLOCKED]" << ConsoleUI::reset()
                              << " Path #" << curr->path_id << ": "
                              << locations[i].name << " <-> "
                              << locations[curr->neighbor_id].name << "\n";
                    any = true;
                }
            }
            curr = curr->next;
        }
    }
    if (!any) std::cout << "  " << ConsoleUI::green() << "(All corridors are currently open)" << ConsoleUI::reset() << "\n";
}

void HajjGraph::displayLocationsOverview() const {
    ConsoleUI::printSubHeader("Hajj Zone Occupancy & Crowd Density Dashboard");
    std::cout << std::left << std::setw(4) << "ID"
              << std::setw(35) << "Location Name"
              << std::setw(13) << "Type"
              << std::setw(12) << "Count/Cap"
              << std::setw(15) << "Density Bar"
              << "Status\n";
    std::cout << std::string(92, '-') << "\n";

    for (int i = 0; i < numVertices; ++i) {
        const auto& loc = locations[i];
        double pct = (loc.max_capacity > 0)
            ? (100.0 * loc.current_count / loc.max_capacity)
            : 0.0;
        const char* color = ConsoleUI::green();
        std::string alert = "NORMAL";
        if (pct >= 90.0) {
            color = ConsoleUI::red();
            alert = "CRITICAL (>90%)";
        } else if (pct >= 75.0) {
            color = ConsoleUI::yellow();
            alert = "WARNING (>75%)";
        }

        std::string occStr = std::to_string(loc.current_count) + "/" + std::to_string(loc.max_capacity);
        std::cout << std::left << std::setw(4) << loc.location_id
                  << std::setw(35) << loc.name
                  << std::setw(13) << loc.zone_type
                  << std::setw(12) << occStr
                  << color << std::setw(15) << ConsoleUI::occupancyBar(loc.current_count, loc.max_capacity)
                  << alert << ConsoleUI::reset() << "\n";
    }
}

void HajjGraph::displayLocationCorridors(int locationId) const {
    if (locationId < 0 || locationId >= numVertices) {
        std::cout << "  [ERROR] Invalid Location ID.\n";
        return;
    }
    ConsoleUI::printSubHeader("Adjacency List Corridors from [" + std::to_string(locationId) + "] " + locations[locationId].name);
    std::cout << std::left << std::setw(8) << "PathID"
              << std::setw(34) << "Neighbor Zone"
              << std::setw(10) << "Dist(m)"
              << std::setw(10) << "Base(min)"
              << std::setw(8) << "Cong."
              << std::setw(10) << "EffCost"
              << std::setw(10) << "Ambulance"
              << "State\n";
    std::cout << std::string(98, '-') << "\n";

    AdjNode* curr = adjList[locationId];
    if (curr == nullptr) {
        std::cout << "  (No connected paths)\n";
        return;
    }
    while (curr != nullptr) {
        double eff = computeEffectiveWeight(curr, false);
        std::ostringstream effSs;
        if (curr->is_blocked || eff == std::numeric_limits<double>::infinity()) effSs << "INF";
        else effSs << std::fixed << std::setprecision(1) << eff;
        std::string effStr = effSs.str();
        std::cout << std::left << std::setw(8) << curr->path_id
                  << std::setw(34) << ("[" + std::to_string(curr->neighbor_id) + "] " + locations[curr->neighbor_id].name)
                  << std::setw(10) << static_cast<int>(curr->distance_meters)
                  << std::setw(10) << std::fixed << std::setprecision(1) << curr->base_walk_min
                  << std::setw(8) << curr->congestion_factor
                  << std::setw(10) << effStr
                  << std::setw(10) << (curr->ambulance_accessible ? "YES" : "NO")
                  << (curr->is_blocked ? (std::string(ConsoleUI::red()) + "BLOCKED" + ConsoleUI::reset())
                                       : (std::string(ConsoleUI::green()) + "OPEN" + ConsoleUI::reset()))
                  << "\n";
        curr = curr->next;
    }
}

std::vector<Location> HajjGraph::getLocationsSnapshot() const {
    return locations;
}

std::vector<PathEdge> HajjGraph::getUniqueEdgesSnapshot() const {
    std::vector<PathEdge> edges;
    std::vector<int> seenIds;
    for (int i = 0; i < numVertices; ++i) {
        AdjNode* curr = adjList[i];
        while (curr != nullptr) {
            bool seen = false;
            for (int id : seenIds) {
                if (id == curr->path_id) { seen = true; break; }
            }
            if (!seen) {
                seenIds.push_back(curr->path_id);
                edges.push_back({
                    curr->path_id,
                    i,
                    curr->neighbor_id,
                    curr->distance_meters,
                    curr->base_walk_min,
                    curr->congestion_factor,
                    curr->is_blocked,
                    curr->ambulance_accessible
                });
            }
            curr = curr->next;
        }
    }
    return edges;
}
