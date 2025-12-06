#ifndef WATER_TILE_H
#define WATER_TILE_H

    class WaterTile {
    public:
        // public static final -> static constexpr
        // Используем constexpr для констант времени компиляции
        static constexpr float TILE_SIZE = 1024.0f;

    private:
        float height;
        float x, z;

    public:
        // Конструктор
        // Используем список инициализации (через двоеточие), это эффективнее в C++
        WaterTile(float centerX, float centerZ, float height)
            : x(centerX), z(centerZ), height(height) {}

        // Геттеры
        // Обязательно помечаем как 'const', чтобы их можно было вызывать
        // у константных ссылок (const WaterTile&), которые мы использовали в Renderer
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