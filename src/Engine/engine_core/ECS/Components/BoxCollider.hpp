#pragma once
#include <unordered_set>

struct BoxCollider
{
    float positionX = 0.0f;
    float positionY = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    std::unordered_set<int> _unaffectedLayers;
};
