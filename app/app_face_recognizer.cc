#include "app_face_recognizer.h"

#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>

#include <fstream>
#include <iostream>
#include <cmath>
#include <limits>
#include <utility>

FaceRecognizer::~FaceRecognizer()
{
    release();
}

bool FaceRecognizer::init(
    const std::string &model_path)
{
    release();

    std::ifstream file(
        model_path,
        std::ios::binary | std::ios::ate);

    if (!file)
    {
        std::cerr << "Open RKNN model failed\n";
        return false;
    }

    const auto size = file.tellg();

    if (size <= 0 ||
        size > std::numeric_limits<uint32_t>::max())
    {
        return false;
    }

    std::vector<uint8_t> model(
        static_cast<std::size_t>(size));

    file.seekg(0, std::ios::beg);

    if (!file.read(
            reinterpret_cast<char *>(model.data()),
            static_cast<std::streamsize>(size)))
    {
        return false;
    }

    int ret = rknn_init(
        &ctx_,
        model.data(),
        static_cast<uint32_t>(model.size()),
        0,
        nullptr);

    if (ret != RKNN_SUCC)
    {
        std::cerr << "rknn_init failed: "
                  << ret << '\n';

        ctx_ = 0;
        return false;
    }

    initialized_ = true;

    // 查询输入输出数量
    rknn_input_output_num io_num{};

    ret = rknn_query(
        ctx_,
        RKNN_QUERY_IN_OUT_NUM,
        &io_num,
        sizeof(io_num));

    if (ret != RKNN_SUCC ||
        io_num.n_input != 1 ||
        io_num.n_output != 1)
    {
        release();
        return false;
    }

    // 查询输入属性
    rknn_tensor_attr input_attr{};
    input_attr.index = 0;

    ret = rknn_query(
        ctx_,
        RKNN_QUERY_INPUT_ATTR,
        &input_attr,
        sizeof(input_attr));

    if (ret != RKNN_SUCC ||
        input_attr.n_elems !=
            INPUT_WIDTH * INPUT_HEIGHT * INPUT_CHANNEL)
    {
        release();
        return false;
    }

    // 查询输出属性
    rknn_tensor_attr output_attr{};
    output_attr.index = 0;

    ret = rknn_query(
        ctx_,
        RKNN_QUERY_OUTPUT_ATTR,
        &output_attr,
        sizeof(output_attr));

    if (ret != RKNN_SUCC ||
        output_attr.n_elems != FEATURE_DIM)
    {
        release();
        return false;
    }

    std::cout << "ArcFace RKNN initialized\n";
    std::cout << "Input elements: "
              << input_attr.n_elems << '\n';
    std::cout << "Output elements: "
              << output_attr.n_elems << '\n';

    return true;
}

void FaceRecognizer::release()
{
    if (initialized_)
    {
        rknn_destroy(ctx_);
    }

    ctx_ = 0;
    initialized_ = false;
}


bool FaceRecognizer::preprocess(
    const cv::Mat &face,
    std::vector<float> &input)
{
    if (face.empty() || face.type() != CV_8UC3)
    {
        return false;
    }

    cv::Mat resized;
    cv::Mat rgb;
    cv::Mat normalized;

    // Resize: 112 × 112
    cv::resize(
        face,
        resized,
        cv::Size(INPUT_WIDTH, INPUT_HEIGHT));

    // BGR -> RGB
    cv::cvtColor(
        resized,
        rgb,
        cv::COLOR_BGR2RGB);

    // (pixel - 127.5) / 128.0
    rgb.convertTo(
        normalized,
        CV_32FC3,
        1.0 / 128.0,
        -127.5 / 128.0);

    // HWC -> CHW
    const int channel_size =
        INPUT_WIDTH * INPUT_HEIGHT;

    input.resize(
        INPUT_CHANNEL * channel_size);

    for (int h = 0; h < INPUT_HEIGHT; ++h)
    {
        const auto *row =
            normalized.ptr<cv::Vec3f>(h);

        for (int w = 0; w < INPUT_WIDTH; ++w)
        {
            for (int c = 0; c < INPUT_CHANNEL; ++c)
            {
                input[c * channel_size +
                      h * INPUT_WIDTH + w] = row[w][c];
            }
        }
    }

    return true;
}

bool FaceRecognizer::inference(
    std::vector<float> &input,
    std::vector<float> &feature)
{
    if (!initialized_)
    {
        return false;
    }

    rknn_input rknn_input_data{};

    rknn_input_data.index = 0;
    rknn_input_data.type = RKNN_TENSOR_FLOAT32;
    rknn_input_data.fmt = RKNN_TENSOR_NCHW;
    rknn_input_data.size =
        input.size() * sizeof(float);

    rknn_input_data.buf = input.data();
    rknn_input_data.pass_through = 0;

    // 设置输入
    int ret = rknn_inputs_set(
        ctx_,
        1,
        &rknn_input_data);

    if (ret != RKNN_SUCC)
    {
        std::cerr << "rknn_inputs_set failed: "
                  << ret << '\n';

        return false;
    }

    // NPU 推理
    ret = rknn_run(ctx_, nullptr);

    if (ret != RKNN_SUCC)
    {
        std::cerr << "rknn_run failed: "
                  << ret << '\n';

        return false;
    }

    // 获取 FLOAT32 输出
    rknn_output output{};

    output.index = 0;
    output.want_float = 1;
    output.is_prealloc = 0;

    // 提前分配特征空间
    std::vector<float> result(FEATURE_DIM);

    ret = rknn_outputs_get(
        ctx_,
        1,
        &output,
        nullptr);

    if (ret != RKNN_SUCC)
    {
        std::cerr << "rknn_outputs_get failed: "
                  << ret << '\n';

        return false;
    }

    if (!output.buf ||
        output.size < FEATURE_DIM * sizeof(float))
    {
        rknn_outputs_release(ctx_, 1, &output);
        return false;
    }

    const float *data =
        static_cast<const float *>(output.buf);

    for (int i = 0; i < FEATURE_DIM; ++i)
    {
        result[i] = data[i];
    }

    // 释放 RKNN 输出缓冲区
    rknn_outputs_release(ctx_, 1, &output);

    feature = std::move(result);

    return true;
}


bool FaceRecognizer::normalize(
    std::vector<float> &feature)
{
    double norm = 0.0;

    for (float value : feature)
    {
        if (!std::isfinite(value))
        {
            return false;
        }

        norm += static_cast<double>(value) * value;
    }

    norm = std::sqrt(norm);

    if (norm <= 1e-12)
    {
        return false;
    }

    for (float &value : feature)
    {
        value = static_cast<float>(value / norm);
    }

    return true;
}

bool FaceRecognizer::extract(
    const cv::Mat &face,
    std::vector<float> &feature)
{
    feature.clear();

    if (!initialized_)
    {
        return false;
    }

    std::vector<float> input;

    try
    {
        if (!preprocess(face, input))
        {
            return false;
        }

        if (!inference(input, feature))
        {
            return false;
        }

        if (!normalize(feature))
        {
            feature.clear();
            return false;
        }

        return true;
    }
    catch (const cv::Exception &e)
    {
        std::cerr << e.what() << '\n';
        feature.clear();
        return false;
    }
}

bool FaceRecognizer::extract_jpeg(
    const std::vector<uint8_t> &jpeg,
    std::vector<float> &feature)
{
    feature.clear();

    if (jpeg.empty())
    {
        return false;
    }

    try
    {
        cv::Mat face = cv::imdecode(
            jpeg,
            cv::IMREAD_COLOR);

        if (face.empty())
        {
            return false;
        }

        return extract(face, feature);
    }
    catch (const cv::Exception &e)
    {
        std::cerr << e.what() << '\n';
        return false;
    }
}