#pragma once
#include <vector>
#include <unordered_map>

#include "math3d.h"
#include "lightning.h"

class BoltGraph {
private:
    std::vector<vec3> vertices;
    std::vector<std::vector<double>> adjacency_matrix;

    int findOrAddVertex(const vec3& point);

public:
    double epsilon;
    bool pointsEqual(const vec3& a, const vec3& b, double eps) const;
    BoltGraph(double tolerance = 1e-6);
    void buildGraph(const std::vector<BoltSegment>& segments);

    const std::vector<vec3>& getVertices() const;
    const std::vector<std::vector<double>>& getAdjacencyMatrix() const;
    size_t getVertexCount() const;
    double getEdgeIntensity(const vec3& a, const vec3& b) const;
    void printGraphInfo() const;
};

class BoltBFS {
private:
    const BoltGraph& graph;

public:
    BoltBFS(const BoltGraph& boltGraph);
    std::vector<int> calculateDistances(const vec3& startPoint);
    std::unordered_map<int, int> calculateDistancesMap(const vec3& startPoint);
};