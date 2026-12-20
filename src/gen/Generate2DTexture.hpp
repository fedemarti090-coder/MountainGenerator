#include <vector>
#include <iostream>
#include <cstdint>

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

struct Droplet
{
    float x, y;
    float dir_x = 0.0f, dir_y = 0.0f;
    float speed = 1.0f;
    float water = 1.0f;
    float sediment = 0.0f;
};

class TextureGenerator
{
private:
    uint32_t hash2d(int x, int y, uint32_t seed) const;
    float value_noise_2d(float x, float y, uint32_t seed);
    float ridged_fbm(float x, float y, uint32_t seed, int octaves = 6);
    float smooth_step(float edge0, float edge1, float x);

public:
    void erode_droplets(HeightMap &hm, int iterations = 40000, uint32_t seed = 1337u);
    void erode_thermal(HeightMap &hm, int iterations = 5, float talus = 0.008f, float rate = 0.25f);

    float gradient_noise_2d(float x, float y, uint32_t seed) const;
    void generate_mountain(HeightMap &hm, uint32_t seed, float scale = 2.0f);
    Vec3 compute_normal(const HeightMap &hm, int x, int y, float height_scale);
    void export_obj(const HeightMap &hm, const char *path, float cell_size = 1.0f, float height_scale = 30.0f);
};