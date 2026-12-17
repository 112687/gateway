#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include <opencv2/core.hpp>
#include "rknn_api.h"

class FaceRecognizer
{
public:
    FaceRecognizer() = default;

    ~FaceRecognizer();

    FaceRecognizer(const FaceRecognizer &) = delete;

    FaceRecognizer &operator=(
        const FaceRecognizer &) = delete;

    // 初始化 RKNN 模型
    bool init(const std::string &model_path);

    // 释放模型资源
    void release();

    // 从 BGR 人脸图像提取特征
    bool extract(
        const cv::Mat &face,
        std::vector<float> &feature);

    // 从 JPEG 数据提取特征
    bool extract_jpeg(
        const std::vector<uint8_t> &jpeg,
        std::vector<float> &feature);

private:
    // 图像预处理
    bool preprocess(
        const cv::Mat &face,
        std::vector<float> &input);

    // RKNN 推理
    bool inference(
        std::vector<float> &input,
        std::vector<float> &feature);

    // L2 归一化
    static bool normalize(
        std::vector<float> &feature);

private:
    static constexpr int INPUT_WIDTH = 112;
    static constexpr int INPUT_HEIGHT = 112;
    static constexpr int INPUT_CHANNEL = 3;
    static constexpr int FEATURE_DIM = 128;

    rknn_context ctx_ = 0;

    bool initialized_ = false;
};