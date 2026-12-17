
#include "app_runner.h"
#include "app_pool.h"
#include "app_mqtt.h"
#include "app_device.h"
#include "log.h"

#ifdef ENABLE_FACE_RECOGNITION
#include "app_tcp_server.h"
#include "app_face_recognizer.h"
#include "app_face_database.h"
#endif

#include <thread>
#include <chrono>
#include <exception>
#include <vector>
#include <cstdint>

using namespace std;

atomic<bool> AppRunner::running_ = false;

int AppRunner::run()
{
    running_ = true;

    // 注册系统退出信号处理函数
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    try
    {
        // ==================== 线程池 ====================

        ThreadPool pool(5, 100);

        // ==================== MQTT ====================

        MqttClient client(
            "ws://10.235.225.15:1883",
            "gateway_test",
            "gateway_to_remote",
            "remote_to_gateway",
            1);

        if (!client.connect())
        {
            log_error("MQTT连接失败");
            return -1;
        }

        // ==================== 设备管理 ====================

        Device device("./test_dev_file", client, pool, 1024);

        if (!device.start())
        {
            log_error("start device failed");
            client.disconnect();
            return -1;
        }

        log_info("start device success");

#ifdef ENABLE_FACE_RECOGNITION

        // ==================== 人脸识别模型 ====================

        FaceRecognizer recognizer;

        if (!recognizer.init("models/arcface.rknn"))
        {
            log_error("FaceRecognizer init failed");
            device.stop();
            client.disconnect();
            return -1;
        }

        // ==================== 人脸特征库 ====================

        FaceDatabase database;

        if (!database.load("database/face_database_onnx.txt"))
        {
            log_error("FaceDatabase load failed");
            device.stop();
            client.disconnect();
            return -1;
        }

        log_info("Registered faces: %zu", database.size());

        // ==================== TCP Server ====================

        TcpServer server("192.168.50.1", 8080);

        constexpr float threshold = 0.3f;

        // 注册人脸图像接收回调
        server.set_image_callback(
            [&](std::vector<uint8_t> jpeg)
            {
                // 默认识别结果
                FaceMatchResult result;

                try
                {
                    const auto start =
                        chrono::steady_clock::now();

                    std::vector<float> feature;

                    // JPEG 解码、预处理、NPU 推理
                    if (!recognizer.extract_jpeg(jpeg, feature))
                    {
                        log_error("Face extraction failed");
                    }
                    else
                    {
                        // 人脸特征匹配
                        result = database.match(
                            feature,
                            threshold);

                        const auto end =
                            chrono::steady_clock::now();

                        const double elapsed =
                            chrono::duration<double, std::milli>(
                                end - start).count();

                        // 输出识别结果
                        log_info(
                            "Face: %s | Similarity: %.4f | "
                            "Matched: %s | Latency: %.3f ms | "
                            "JPEG: %zu bytes",
                            result.name.c_str(),
                            result.similarity,
                            result.matched ? "Yes" : "No",
                            elapsed,
                            jpeg.size());
                    }
                }
                catch (const std::exception &e)
                {
                    log_error(
                        "Face recognition error: %s",
                        e.what());

                    result.name = "unknown";
                    result.similarity = -1.0f;
                    result.matched = false;
                }

                // 将识别结果返回 Luckfox
                // 每张图片只返回一次识别结果
                if (!server.send_result(
                        result.name,
                        result.similarity,
                        result.matched))
                {
                    log_error(
                        "Send face recognition result failed");
                }
            });

        // 启动 TCP 服务
        if (!server.start())
        {
            log_error("TCP Server start failed");
            device.stop();
            client.disconnect();
            return -1;
        }

        log_info("Face Server started: 192.168.50.1:8080");

#endif

        // ==================== 主线程等待 ====================

        while (running_)
        {
            this_thread::sleep_for(chrono::seconds(1));
        }

        // ==================== 资源释放 ====================

#ifdef ENABLE_FACE_RECOGNITION

        // 先停止 TCP 接收线程
        server.stop();

        // 再释放 RKNN 模型
        recognizer.release();

        log_info("Face Server stopped");

#endif

        device.stop();
        log_info("device stopped");

        client.disconnect();

        log_info("exit success");

        return 0;
    }
    catch (const std::exception &e)
    {
        log_error("exit failed: %s", e.what());
        return -1;
    }
}

void AppRunner::signal_handler(int signum)
{
    running_ = false;
}
