#ifndef CUBEMAPLOADER_H
#define CUBEMAPLOADER_H
#pragma once
#include <string>
#include <vector>


class CubemapLoader {
public:
    static unsigned int loadCubemap(std::vector<std::string> faces);
};



#endif //CUBEMAPLOADER_H
