#pragma once
#ifndef TEXTURE_DATA_H
#define TEXTURE_DATA_H

#include <cstdint>
#include <vector>

class TextureData {
public:
    TextureData() = default;

    TextureData(std::vector<unsigned char> data, int width, int height)
        : buffer(std::move(data)), width(width), height(height) {}

    int getWidth() const {
        return width;
    }

    int getHeight() const {
        return height;
    }

    const unsigned char* getBuffer() const {
        return buffer.data();
    }

    unsigned char* getBufferMutable() {
        return buffer.data();
    }

    size_t getSize() const {
        return buffer.size();
    }

private:
    int width = 0;
    int height = 0;
    std::vector<unsigned char> buffer;
};

#endif // TEXTURE_DATA_H
