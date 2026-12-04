#include "app_common.h"
#include <iostream>

int main()
{
    AppCommon common;
    const long time = common.app_common_getCurrentTime();

    std::cout << "time: " << time << std::endl;

    return 0;
}
