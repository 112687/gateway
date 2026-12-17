#include "app_tcp_server.h"

#include <iostream>
#include <fstream>
#include <string>
#include <vector>

// 保存图片
bool save_image(
    const std::string& filename,
    const std::vector<uint8_t>& image)
{
    std::ofstream file(filename, std::ios::binary);

    if (!file.is_open())
        return false;

    file.write(
        reinterpret_cast<const char*>(image.data()),
        image.size()
    );

    file.close();

    return file.good();
}

int main(int argc, char* argv[])
{
    const char* ip =
        argc > 1 ? argv[1] : "0.0.0.0";

    size_t image_count = 0;

    TcpServer server(ip, 8080);

    // 注册图片接收回调
    server.set_image_callback(
        [&image_count](std::vector<uint8_t> image)
        {
            std::string filename =
                "received_" +
                std::to_string(++image_count) +
                ".jpg";

            if (!save_image(filename, image))
            {
                std::cerr << "Save image failed\n";
                return;
            }

            std::cout << "Received: " << filename
                      << " | Size: " << image.size()
                      << " bytes"
                      << std::endl;
        }
    );

    // 启动服务端
    if (!server.start())
    {
        std::cerr << "Start TCP server failed\n";
        return 1;
    }

    std::cout << "Input exit to stop server\n";

    std::string command;

    while (std::getline(std::cin, command))
    {
        if (command == "exit")
            break;
    }

    // 停止服务端
    server.stop();

    return 0;
}