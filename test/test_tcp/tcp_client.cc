#include "app_tcp_client.h"
#include "app_tcp_protocol.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>

// 读取图片
bool load_image(
    const std::string& filename,
    std::vector<uint8_t>& image)
{
    image.clear();

    std::ifstream file(
        filename,
        std::ios::binary | std::ios::ate
    );

    if (!file.is_open())
        return false;

    std::streamoff size = file.tellg();

    if (size <= 0 ||
        size > protocol::MAX_IMAGE_SIZE)
    {
        return false;
    }

    file.seekg(0, std::ios::beg);

    image.resize(static_cast<size_t>(size));

    if (!file.read(
            reinterpret_cast<char*>(image.data()),
            size))
    {
        image.clear();
        return false;
    }

    return true;
}

int main(int argc, char* argv[])
{
    const char* server_ip =
        argc > 1 ? argv[1] : "127.0.0.1";

    TcpClient client(server_ip, 8080);

    // 建立连接
    if (!client.connect())
        return 1;

    std::string filename;
    std::vector<uint8_t> image;

    int result = 0;

    while (true)
    {
        std::cout << "Input image path (exit to quit): ";

        if (!std::getline(std::cin, filename))
            break;

        if (filename == "exit")
            break;

        if (filename.empty())
            continue;

        if (!load_image(filename, image))
        {
            std::cerr << "Load image failed\n";
            continue;
        }

        auto start =
            std::chrono::steady_clock::now();

        // 发送图片
        if (!client.send_image(image))
        {
            std::cerr << "Send image failed\n";
            result = 1;
            break;
        }

        auto end =
            std::chrono::steady_clock::now();

        double elapsed =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        std::cout << "Sent: " << filename
                  << " | Size: " << image.size()
                  << " bytes"
                  << " | Send time: " << elapsed
                  << " ms"
                  << std::endl;
    }

    client.disconnect();

    return result;
}