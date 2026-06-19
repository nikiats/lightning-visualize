#pragma once

#include <vector>
#include <utility>
#include <cmath>
#include <random>
#include <memory>
#include <math.h>
#include "math3d.h"
#include "projection.h"

class SceneSettings;

using namespace std;

struct BoltSegment
{
    pair<vec3, vec3> points;
    double intensity;
    int stage;
};

class Bolt
{
protected:
    vec3 root;
    vec3 dirDown;
    double length;
    int depth;
    virtual void generateSegments() = 0;
public:
    Bolt();
    virtual ~Bolt() = default;
    void generate() { this->generateSegments(); };
    virtual vector<BoltSegment> getSegments() = 0;
    void setRoot(const vec3& _root) { root = _root; }
    void setDirDown(const vec3& _dirDown) { dirDown = _dirDown; }
    void setLength(double _length) { length = _length; }
    void setDepth(int _depth) { depth = _depth; }
    vector<BoltSegment> getProjection(const Projection& projection);
};

class BoltLSystem : public Bolt
{
private:
    double maxOffset;
    double branchProbability;
    vector<BoltSegment> segments;

    void generateRecursively(const vec3& start,
        const vec3& end,
        int currentDepth,
        double intensity);

protected:
    void generateSegments() override;

public:
    BoltLSystem();
    void setMaxOffset(double _maxOffset) { maxOffset = _maxOffset; }
    void setBranchProbability(double _prob) { branchProbability = _prob; }
    vector<BoltSegment> getSegments() override;
};

class BoltSimple : public Bolt
{
private:
    double maxAngle;
    vector<BoltSegment> segments;
protected:
    void generateSegments() override;
public:
    BoltSimple();
    BoltSimple(double _maxAngle);
    void setMaxAngle(double _maxAngle) { maxAngle = _maxAngle; }
    vector<BoltSegment> getSegments() override;
};

class LightningController
{
private:
    static LightningController* _instance;
    int stageMaxSegments;
    int maxStage;
    int stage;
    int stageStep;
    double apocenter;
    
    double flashIntensity;
    double lightningIntensity;
    bool lightningGenerated = false;

public:
    LightningController();

    static LightningController* instance();

    shared_ptr<Bolt> bolt;

    double getFlashIntensity() { return flashIntensity; }
    double getLightningIntensity() { return lightningIntensity; }

    void resetStage() {
        stage = 0; flashIntensity = 0; lightningIntensity = 0;
    }

    void incrementStage() 
    {
        stage += stageStep;
        updateIntensities();
    }

    bool getLightningGenerated()
    {
        return lightningGenerated;
    }

    void generate()
    {
        bolt->generate();
        lightningGenerated = true;
    }

    void updateIntensities()
    {
        // Нормализуем stage к диапазону [0, 1]
        double progress = (maxStage > 0) ? static_cast<double>(stage) / maxStage : 0.0;

        if (progress > 1.0) progress = 1.0; // Защита от переполнения

        // Определяем точку пика (когда все сегменты появились)
        double peakPoint = static_cast<double>(stageMaxSegments) / maxStage;

        if (progress <= peakPoint)
        {
            // Фаза нарастания
            flashIntensity = progress / peakPoint;
            lightningIntensity = 1.0;
        }
        else
        {
            // Фаза затухания
            double decayProgress = (progress - peakPoint) / (1.0 - peakPoint);
            flashIntensity = 1.0 - decayProgress;
            lightningIntensity = 1.0 - decayProgress;
        }

        // Гарантируем диапазон [0, 1]
        if (flashIntensity < 0) flashIntensity = 0;
        if (flashIntensity > 1) flashIntensity = 1;
        if (lightningIntensity < 0) lightningIntensity = 0;
        if (lightningIntensity > 1) lightningIntensity = 1;
    }


    void setMaxSegmentsStage(int _stageMaxSegments);
    int getMaxSegmentsStage() { return stageMaxSegments; }

    int getMaxStage() { return maxStage; }
    void setMaxStage(int _maxStage) { maxStage = _maxStage; }

    int getStage() { return stage; }
    void setStage(int _stage) { stage = _stage; }

    void setStep(int _step) { stageStep = _step; }
    int getStep() { return stageStep; }
};