#ifndef HAJJ_GRAPH_H
#define HAJJ_GRAPH_H

#include "Models.h"
#include <vector>

struct AdjNode {
    int neighbor_id;
    int path_id;
    double distance_meters;
    double base_walk_min;
    double congestion_factor;
    bool is_blocked;
    bool ambulance_accessible;
    AdjNode* next;
};

struct RouteResult {
    bool found;
    int target_id;
    double total_cost_min;
    double total_distance_meters;
    std::vector<int> path_nodes; // Ordered start -> target
};

// Weighted Undirected Graph using an Adjacency List.
// Computes congestion-aware evacuation routes using Dijkstra's Algorithm + custom Min-Heap,
// reverses parent[] with CustomStack, and verifies connectivity with BFS.
class HajjGraph {
private:
    int numVertices;
    std::vector<Location> locations;
    AdjNode** adjList;

    void clearGraph();
    double computeEffectiveWeight(const AdjNode* edge, bool isEmergencyVehicle) const;
    double computeDensityPenalty(int locationId) const;
    void runDijkstraAll(int startId, bool isEmergencyVehicle, int earlyStopTargetId,
                        std::vector<double>& dist, std::vector<double>& distMeters,
                        std::vector<int>& parent) const;

public:
    HajjGraph();
    ~HajjGraph();

    HajjGraph(const HajjGraph&) = delete;
    HajjGraph& operator=(const HajjGraph&) = delete;

    void buildGraph(const std::vector<Location>& locs, const std::vector<PathEdge>& edges);
    Location* getLocationPtr(int locationId);
    const Location* getLocationPtr(int locationId) const;
    int vertexCount() const;

    bool setPathBlocked(int pathId, bool blocked, bool* outPreviousState = nullptr);
    bool updatePathCongestion(int pathId, double newFactor, double* outPreviousFactor = nullptr);

    bool isReachableBFS(int startId, int targetId, bool isEmergencyVehicle) const;
    RouteResult findSafestRoute(int startId, int targetId, bool isEmergencyVehicle) const;
    RouteResult findNearestHospital(int startId, const std::vector<Hospital>& hospitals,
                                    bool isEmergencyVehicle, int& outHospitalIndex) const;
    RouteResult findNearestSafeExit(int startId) const;

    void displayBlockedPaths() const;
    void displayLocationsOverview() const;
    void displayLocationCorridors(int locationId) const;
    std::vector<Location> getLocationsSnapshot() const;
    std::vector<PathEdge> getUniqueEdgesSnapshot() const;
};

#endif
