#ifndef WATER_TILE_H
#define WATER_TILE_H

    class WaterTile {
    public:
        static constexpr float TILE_SIZE = 1024.0f;

    private:
        float height;
        float x, z;

    public:
        WaterTile(float centerX, float centerZ, float height)
            : x(centerX), z(centerZ), height(height) {}

        float getHeight() const {
            return height;
        }

        float getX() const {
            return x;
        }

        float getZ() const {
            return z;
        }
    };

#endif // WATER_TILE_H