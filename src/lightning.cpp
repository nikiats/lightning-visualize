#include "lightning.h"
#include "graph.h"

#include "scene.h"

#include <cmath>

vector<BoltSegment> Bolt::getProjection(const Projection& projection)
{
    vector<BoltSegment> projectedSegments;
    vector<BoltSegment> segments = getSegments();
    for (const auto& segment : segments)
    {
        if (!projection.is_in_front(segment.points.first) ||
            !projection.is_in_front(segment.points.second))
        {
            continue;
        }

        vec2 start_screen = projection.world_to_screen(segment.points.first);
        vec2 end_screen = projection.world_to_screen(segment.points.second);
        if (start_screen[0] < 0.0 || end_screen[0] < 0.0)
        {
            continue;
        }

        BoltSegment projected;
        projected.points.first = vec3(start_screen[0], start_screen[1], 0.0);
        projected.points.second = vec3(end_screen[0], end_screen[1], 0.0);
        projected.intensity = segment.intensity;
        projectedSegments.push_back(projected);
    }
    return projectedSegments;
}

BoltSimple::BoltSimple() : BoltSimple(0.6f) {}

BoltSimple::BoltSimple(double _maxAngle) : maxAngle(_maxAngle) {}

void BoltSimple::generateSegments()
{
    segments.clear();
    random_device rd;
    mt19937 rng(rd());

    vec3 trunk_end;
    uniform_real_distribution<double> angle_dist(-maxAngle, maxAngle);
    double angle_h = angle_dist(rng);
    double angle_v = angle_dist(rng) * 0.5;
    double dx = sin(angle_h) * sin(angle_v);
    double dy = cos(angle_v);
    double dz = cos(angle_h) * sin(angle_v);
    double mag = sqrt(dx * dx + dy * dy + dz * dz);
    dx /= mag;
    dy /= mag;
    dz /= mag;

    vec3 direction(dx, dy, dz);
    double dirLen = sqrt(dirDown[0] * dirDown[0] + dirDown[1] * dirDown[1] + dirDown[2] * dirDown[2]);
    if (dirLen > 0.001)
    {
        direction = vec3(dirDown[0] / dirLen, dirDown[1] / dirLen, dirDown[2] / dirLen);
    }

    trunk_end = root + direction * length;
    BoltSegment trunk;
    trunk.points = make_pair(root, trunk_end);
    trunk.intensity = 1.0;
    segments.push_back(trunk);

    struct BranchPoint
    {
        vec3 position;
        int depth_remaining;
        double max_angle;
        double segment_length;
        double intensity;
    };

    vector<BranchPoint> current_level;
    BranchPoint initial;
    initial.position = trunk_end;
    initial.depth_remaining = depth;
    initial.max_angle = maxAngle;
    initial.segment_length = length * 0.65;
    initial.intensity = 1.0;
    current_level.push_back(initial);

    while (!current_level.empty() && current_level[0].depth_remaining > 0)
    {
        vector<BranchPoint> next_level;
        for (const auto& branch_point : current_level)
        {
            uniform_real_distribution<double> angle_dist_local(-branch_point.max_angle, branch_point.max_angle);
            uniform_real_distribution<double> prob_dist(0.0, 1.0);
            int num_branches = 2;

            for (int i = 0; i < num_branches; i++)
            {
                double branch_prob = (branch_point.depth_remaining >= 2) ? 0.85 : 0.6;
                if (prob_dist(rng) > branch_prob) continue;

                double ah = angle_dist_local(rng);
                double av = angle_dist_local(rng);
                double lx = sin(ah) * sin(av);
                double vy = cos(av);
                double lz = cos(ah) * sin(av);
                double m = sqrt(lx * lx + vy * vy + lz * lz);
                lx /= m;
                vy /= m;
                lz /= m;

                vec3 dir(lx, vy, lz);
                vec3 end_pos = branch_point.position + dir * branch_point.segment_length;

                BoltSegment segment;
                segment.points = make_pair(branch_point.position, end_pos);
                segment.intensity = branch_point.intensity * 0.8;
                segments.push_back(segment);

                if (branch_point.depth_remaining > 1)
                {
                    BranchPoint next_branch;
                    next_branch.position = end_pos;
                    next_branch.depth_remaining = branch_point.depth_remaining - 1;
                    next_branch.max_angle = branch_point.max_angle * 1.3;
                    next_branch.segment_length = branch_point.segment_length * 0.65;
                    next_branch.intensity = segment.intensity;
                    next_level.push_back(next_branch);
                }
            }
        }
        current_level = next_level;
    }
}

vector<BoltSegment> BoltSimple::getSegments()
{
    int stage = LightningController::instance()->getStage();
    vector<BoltSegment> filtered;
    for (auto& segment : segments)
    {
        if (segment.stage <= stage)
        {
            filtered.push_back(segment);
        }
    }
    return filtered;
}

vector<BoltSegment> BoltLSystem::getSegments()
{
    int stage = LightningController::instance()->getStage();
    vector<BoltSegment> filtered;
    for (auto& segment : segments)
    {
        if (segment.stage <= stage)
        {
            filtered.push_back(segment);
        }
    }
    return filtered;
}

LightningController* LightningController::_instance = nullptr;

LightningController::LightningController()
{
    bolt = make_shared<BoltLSystem>();
    stage = 0;
    maxStage = 1;
    stageStep = 10;
    apocenter = 0.2;
}

void LightningController::setMaxSegmentsStage(int _stageMaxSegments) {
    stageMaxSegments = _stageMaxSegments;

    int framesCount = SceneSettings::instance().getFrames();

    maxStage = static_cast<int>(stageMaxSegments / apocenter);

    if (framesCount > 1) {
        stageStep = maxStage / (framesCount - 1);
        if (stageStep < 1) stageStep = 1;

        maxStage = stageStep * (framesCount - 1);
    }
    else {
        stageStep = maxStage;
    }
}

LightningController* LightningController::instance()
{
    if (_instance == nullptr)
    {
        _instance = new LightningController();
    }
    return _instance;
}

Bolt::Bolt()
{
    root = vec3(0.0, 0.0, 0.0);
    dirDown = vec3(0.0, 1.0, 0.0);
    length = 10.0;
    depth = 6;
}

BoltLSystem::BoltLSystem() : Bolt(), maxOffset(length / 2.3), branchProbability(0.95) {}

void BoltLSystem::generateSegments()
{
    segments.clear();
    vec3 endPoint = root + dirDown * length;

    generateRecursively(root, endPoint, 0, 1.0);

    BoltGraph graph;
    graph.buildGraph(segments);

    BoltBFS bfs(graph);

    auto distances = bfs.calculateDistances(root);
    const auto& vertices = graph.getVertices();
    int maxStage = 0;
    for (auto& segment : segments)
    {
        int dist1 = -1;
        int dist2 = -1;
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            if (graph.pointsEqual(vertices[i], segment.points.first, graph.epsilon))
            {
                dist1 = distances[i];
                break;
            }
        }
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            if (graph.pointsEqual(vertices[i], segment.points.second, graph.epsilon))
            {
                dist2 = distances[i];
                break;
            }
        }
        segment.stage = max(dist1, dist2);
        maxStage = max(maxStage, segment.stage);
    }

    LightningController::instance()->setMaxSegmentsStage(maxStage);
}

void BoltLSystem::generateRecursively(const vec3& start, const vec3& end, int currentDepth, double intensity)
{
    if (currentDepth >= depth)
    {
        BoltSegment finalSegment;
        finalSegment.points = make_pair(start, end);
        finalSegment.intensity = intensity;
        segments.push_back(finalSegment);
        return;
    }

    vec3 midpoint = (start + end) * 0.5;
    vec3 direction = end - start;
    double segmentLength = direction.length();

    if (segmentLength < 0.001)
        return;

    direction.normalize();

    static std::random_device rd;
    static std::mt19937 gen(rd());

    double currentMaxOffset = maxOffset * pow(0.5, currentDepth);
    std::uniform_real_distribution<> offsetDist(-currentMaxOffset, currentMaxOffset);
    std::uniform_real_distribution<> angleDist(0.0, 2.0 * M_PI);
    std::uniform_real_distribution<> branchDist(0.0, 1.0);

    vec3 perpendicular1, perpendicular2;

    if (std::abs(direction[0]) < 0.9)
        perpendicular1 = vec3(1.0, 0.0, 0.0).cross(direction);
    else
        perpendicular1 = vec3(0.0, 1.0, 0.0).cross(direction);

    perpendicular1.normalize();
    perpendicular2 = direction.cross(perpendicular1);
    perpendicular2.normalize();

    double angle = angleDist(gen);
    double magnitude = offsetDist(gen);
    vec3 offset = (perpendicular1 * cos(angle) + perpendicular2 * sin(angle)) * magnitude;
    vec3 displacedMidpoint = midpoint + offset;

    generateRecursively(start, displacedMidpoint, currentDepth + 1, intensity);
    generateRecursively(displacedMidpoint, end, currentDepth + 1, intensity);

    if (branchDist(gen) < branchProbability && currentDepth < depth - 1)
    {
        vec3 branchDirection = (perpendicular1 * cos(angle + M_PI / 4) +
            perpendicular2 * sin(angle + M_PI / 4)).normalize();

        double branchAngle = angleDist(gen) * 0.3;
        vec3 randomComponent = (perpendicular1 * cos(branchAngle) +
            perpendicular2 * sin(branchAngle)).normalize();
        branchDirection = (branchDirection + randomComponent * 0.3).normalize();

        double branchLength = segmentLength * 0.7 * pow(0.65, currentDepth);
        vec3 branchEnd = displacedMidpoint + branchDirection * branchLength;

        generateRecursively(displacedMidpoint, branchEnd, currentDepth + 1, intensity * 0.5);
    }
}