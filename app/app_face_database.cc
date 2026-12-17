#include "app_face_database.h"

#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <utility>

bool FaceDatabase::load(const std::string &path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        return false;
    }

    std::vector<FaceRecord> records;
    std::string line;

    while (std::getline(file, line))
    {
        std::istringstream iss(line);
        FaceRecord record;

        if (!(iss >> record.name))
        {
            continue;
        }

        record.feature.resize(FEATURE_DIM);

        double norm = 0.0;

        for (int i = 0; i < FEATURE_DIM; ++i)
        {
            float &value = record.feature[i];

            if (!(iss >> value) || !std::isfinite(value))
            {
                return false;
            }

            norm += static_cast<double>(value) * value;
        }

        // 拒绝零向量和多余字段
        std::string extra;

        if (norm <= 0.0 || (iss >> extra))
        {
            return false;
        }

        records.push_back(std::move(record));
    }

    if (file.bad() || records.empty())
    {
        return false;
    }

    records_ = std::move(records);

    return true;
}

float FaceDatabase::cosine_similarity(
    const std::vector<float> &a,
    const std::vector<float> &b)
{
    if (a.size() != FEATURE_DIM ||
        b.size() != FEATURE_DIM)
    {
        return -1.0f;
    }

    double dot = 0.0;
    double norm_a = 0.0;
    double norm_b = 0.0;

    for (int i = 0; i < FEATURE_DIM; ++i)
    {
        if (!std::isfinite(a[i]) ||
            !std::isfinite(b[i]))
        {
            return -1.0f;
        }

        dot += static_cast<double>(a[i]) * b[i];

        norm_a += static_cast<double>(a[i]) * a[i];
        norm_b += static_cast<double>(b[i]) * b[i];
    }

    if (norm_a <= 0.0 || norm_b <= 0.0)
    {
        return -1.0f;
    }

    double similarity =
        dot / (std::sqrt(norm_a) * std::sqrt(norm_b));

    return static_cast<float>(
        std::clamp(similarity, -1.0, 1.0));
}

FaceMatchResult FaceDatabase::match(
    const std::vector<float> &feature,
    float threshold) const
{
    FaceMatchResult result;

    if (feature.size() != FEATURE_DIM ||
        records_.empty() ||
        !std::isfinite(threshold) ||
        threshold <= -1.0f ||
        threshold > 1.0f)
    {
        return result;
    }

    std::string best_name;

    for (const auto &record : records_)
    {
        float similarity = cosine_similarity(
            feature, record.feature);

        if (similarity > result.similarity)
        {
            result.similarity = similarity;
            best_name = record.name;
        }
    }

    if (!best_name.empty() &&
        result.similarity >= threshold)
    {
        result.name = best_name;
        result.matched = true;
    }

    return result;
}

std::size_t FaceDatabase::size() const
{
    return records_.size();
}