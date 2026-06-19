#include <cmath>
#include <iostream>
#include <queue>
#include <map>

#include "graph.h"

bool BoltGraph::pointsEqual(const vec3& a, const vec3& b, double eps) const {
    return std::abs(a[0] - b[0]) < eps &&
        std::abs(a[1] - b[1]) < eps &&
        std::abs(a[2] - b[2]) < eps;
}

int BoltGraph::findOrAddVertex(const vec3& point) {
    for (size_t i = 0; i < vertices.size(); ++i) {
        if (pointsEqual(vertices[i], point, epsilon)) {
            return static_cast<int>(i);
        }
    }

    vertices.push_back(point);
    return static_cast<int>(vertices.size() - 1);
}

BoltGraph::BoltGraph(double tolerance) : epsilon(tolerance) {}

void BoltGraph::buildGraph(const std::vector<BoltSegment>& segments) {
    std::vector<int> vertex_indices;

    for (const auto& segment : segments) {
        int idx1 = findOrAddVertex(segment.points.first);
        int idx2 = findOrAddVertex(segment.points.second);
        vertex_indices.push_back(idx1);
        vertex_indices.push_back(idx2);
    }

    size_t n = vertices.size();
    adjacency_matrix.resize(n, std::vector<double>(n, 0.0));

    for (size_t i = 0; i < segments.size(); ++i) {
        int idx1 = vertex_indices[i * 2];
        int idx2 = vertex_indices[i * 2 + 1];

        adjacency_matrix[idx1][idx2] = segments[i].intensity;
        adjacency_matrix[idx2][idx1] = segments[i].intensity;
    }
}

const std::vector<vec3>& BoltGraph::getVertices() const {
    return vertices;
}

const std::vector<std::vector<double>>& BoltGraph::getAdjacencyMatrix() const {
    return adjacency_matrix;
}

size_t BoltGraph::getVertexCount() const {
    return vertices.size();
}

double BoltGraph::getEdgeIntensity(const vec3& a, const vec3& b) const {
    int idx1 = -1, idx2 = -1;

    for (size_t i = 0; i < vertices.size(); ++i) {
        if (pointsEqual(vertices[i], a, epsilon)) idx1 = static_cast<int>(i);
        if (pointsEqual(vertices[i], b, epsilon)) idx2 = static_cast<int>(i);
        if (idx1 != -1 && idx2 != -1) break;
    }

    if (idx1 == -1 || idx2 == -1) return 0.0;
    return adjacency_matrix[idx1][idx2];
}

void BoltGraph::printGraphInfo() const {
    std::cout << "Graph contains " << vertices.size() << " vertices:\n";
    for (size_t i = 0; i < vertices.size(); ++i) {
        std::cout << "Vertex " << i << ": ("
            << vertices[i][0] << ", "
            << vertices[i][1] << ", "
            << vertices[i][2] << ")\n";
    }

    std::cout << "\nAdjacency matrix:\n";
    for (size_t i = 0; i < adjacency_matrix.size(); ++i) {
        for (size_t j = 0; j < adjacency_matrix[i].size(); ++j) {
            if (adjacency_matrix[i][j] > 0) {
                std::cout << "Edge " << i << " - " << j
                    << ": intensity = " << adjacency_matrix[i][j] << "\n";
            }
        }
    }
}

BoltBFS::BoltBFS(const BoltGraph& boltGraph) : graph(boltGraph) {}

std::vector<int> BoltBFS::calculateDistances(const vec3& startPoint) {
    const auto& vertices = graph.getVertices();
    const auto& adjacency_matrix = graph.getAdjacencyMatrix();

    std::vector<int> distances(vertices.size(), -1);
    std::vector<bool> visited(vertices.size(), false);
    std::queue<int> queue;

    int startIndex = -1;
    for (size_t i = 0; i < vertices.size(); ++i) {
        if (graph.getEdgeIntensity(vertices[i], startPoint) > 0) {
            startIndex = static_cast<int>(i);
            break;
        }
    }

    if (startIndex == -1) {
        std::cout << "Starting point not found in the graph!" << std::endl;
        return distances;
    }

    distances[startIndex] = 0;
    visited[startIndex] = true;
    queue.push(startIndex);

    while (!queue.empty()) {
        int current = queue.front();
        queue.pop();

        for (size_t neighbor = 0; neighbor < vertices.size(); ++neighbor) {
            if (adjacency_matrix[current][neighbor] > 0 && !visited[neighbor]) {
                visited[neighbor] = true;
                distances[neighbor] = distances[current] + 1;
                queue.push(neighbor);
            }
        }
    }

    return distances;
}

std::unordered_map<int, int> BoltBFS::calculateDistancesMap(const vec3& startPoint) {
    auto distances = calculateDistances(startPoint);
    std::unordered_map<int, int> result;
    const auto& vertices = graph.getVertices();

    for (size_t i = 0; i < distances.size(); ++i) {
        if (distances[i] != -1) {
            result[static_cast<int>(i)] = distances[i];
        }
    }

    return result;
}
