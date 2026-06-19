#pragma once

#include <vector>
#include <cstring>
#include <cstdlib>

using namespace std;

class FramesBuffer
{
public:
    vector<unsigned char*> frames;

    void addFrame(const unsigned char* frameData, size_t size)
    {
        unsigned char* copy = (unsigned char*)malloc(size * 3);
        if (copy == nullptr) return;

        memcpy(copy, frameData, size * 3);
        frames.push_back(copy);
    }

    vector<unsigned char*>& getFrames()
    {
        return frames;
    }

    void clear()
    {
        for (auto ptr : frames)
            free(ptr);
        frames.clear();
    }

    ~FramesBuffer()
    {
        for (auto ptr : frames)
            free(ptr);
    }
};