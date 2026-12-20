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

struct MountainLayerParams
{
    float scale = 4.0f;
    float warp_amp = 0.35f;
    float ridge_weight = 0.42f;
    float detail_weight = 0.12f;
    float falloff_start = 0.58f;
    float falloff_end = 1.25f;
    float terrace_strength = 0.0f; // 0.0 = disattivato, ~0.15-0.35 = stratificato
    int terrace_steps = 8;
};

class TextureGenerator
{
private:
    uint32_t hash2d(int x, int y, uint32_t seed) const;
    float value_noise_2d(float x, float y, uint32_t seed);
    float ridged_fbm(float x, float y, uint32_t seed, int octaves = 6);
    float smooth_step(float edge0, float edge1, float x);
    float fbm_classic(float x, float y, uint32_t seed, int octaves = 4);
    float terrace_curve(float h, int steps, float strength);
    float gradient_noise_2d_impl(float x, float y, uint32_t seed) const;

public:
    void erode_droplets(HeightMap &hm, int iterations = 40000, uint32_t seed = 1337u);
    void erode_thermal(HeightMap &hm, int iterations = 8, float talus = 0.012f, float rate = 0.2f);

    float gradient_noise_2d(float x, float y, uint32_t seed) const;
    void generate_mountain(HeightMap &hm, uint32_t seed, float scale = 4.0f,
                           float falloff_start = 0.58f, float falloff_end = 1.25f);
    Vec3 compute_normal(const HeightMap &hm, int x, int y, float height_scale);
    void export_obj(const HeightMap &hm, const char *path, float cell_size = 1.0f, float height_scale = 30.0f);
};