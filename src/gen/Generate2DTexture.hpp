#include <vector>
#include <iostream>

struct Vec3
{
    float x, y, z;
};

struct HeightMap
{
    int width;
    int height;
    std::vector<float> data;
    HeightMap(int w, int h) : width(w), height(h), data(w * h, 0.0f) {}

    float &at(int x, int y) { return data[y * width + x]; }
    float at(int x, int y) const { return data[y * width + x]; }
};

class TextureGenerator
{
public:
    float ridge_placeholder(float x, float y);
    void generate_mountain(HeightMap &hm, float scale = 2.0f);
    Vec3 compute_normal(const HeightMap &hm, int x, int y, float height_scale);
    void export_obj(const HeightMap &hm, const char *path, float cell_size = 1.0f, float height_scale = 30.0f);
};