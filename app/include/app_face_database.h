#pragma once

#include <string>
#include <vector>

struct FaceRecord
{
    std::string name;
    std::vector<float> feature;
};

struct FaceMatchResult
{
    std::string name = "unknown";
    float similarity = -1.0f;
    bool matched = false;
};

class FaceDatabase
{
public:
    static constexpr int FEATURE_DIM = 128;

    bool load(const std::string &path);

    FaceMatchResult match(
        const std::vector<float> &feature,
        float threshold) const;

    std::size_t size() const;

private:
    static float cosine_similarity(
        const std::vector<float> &a,
        const std::vector<float> &b);

    std::vector<FaceRecord> records_;
};