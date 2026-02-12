//Shared Data Model (Immutable)

#pragma once
#include <vector>

struct FrameData
{
    std::vector<float> values;
    bool valid = true;
};

// UI only consume immutable snapshot to avoid race conditions.
