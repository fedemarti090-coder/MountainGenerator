#include "Generate2DTexture.hpp"

#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstdint>

uint32_t TextureGenerator::hash2d(int x, int y, uint32_t seed)
{
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

float TextureGenerator::value_noise_2d(float x, float y, uint32_t seed)
{
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float xf = x - xi;
    float yf = y - yi;

    float u = xf * xf * (3.0f - 2.0f * xf);
    float v = yf * yf * (3.0f - 2.0f * yf);

    auto rand01 = [&](int ix, int iy)
    {
        return (hash2d(ix, iy, seed) & 0x00FFFFFFu) / 16777215.0f * 2.0f - 1.0f;
    };

    float n00 = rand01(xi, yi);
    float n10 = rand01(xi + 1, yi);
    float n01 = rand01(xi, yi + 1);
    float n11 = rand01(xi + 1, yi + 1);

    float nx0 = n00 + u * (n10 - n00);
    float nx1 = n01 + u * (n11 - n01);
    return nx0 + v * (nx1 - nx0);
}

float TextureGenerator::ridged_fbm(float x, float y, uint32_t seed, int octaves)
{
    float sum = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    float weight = 1.0f;
    float norm = 0.0f;

    for (int i = 0; i < octaves; ++i)
    {
        float n = value_noise_2d(x * freq, y * freq, seed + i * 1013u);
        float ridge = 1.0f - std::abs(n);
        ridge = ridge * ridge * weight;
        weight = std::clamp(ridge * 1.8f, 0.0f, 1.0f);

        sum += ridge * amp;
        norm += amp;
        freq *= 2.05f;
        amp *= 0.5f;
    }

    return (norm > 0.0f) ? (sum / norm) : 0.0f;
}

float TextureGenerator::smooth_step(float edge0, float edge1, float x)
{
    float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

void TextureGenerator::generate_mountain(HeightMap &hm, uint32_t seed, float scale)
{
    const float warp_amp = 0.35f;

    for (int y = 0; y < hm.height; ++y)
    {
        for (int x = 0; x < hm.width; ++x)
        {
            float u = static_cast<float>(x) / hm.width;
            float v = static_cast<float>(y) / hm.height;

            float nx = u * scale;
            float ny = v * scale;

            float wx = value_noise_2d(nx * 0.7f, ny * 0.7f, seed + 4219u) * warp_amp;
            float wy = value_noise_2d(nx * 0.7f, ny * 0.7f, seed + 8831u) * warp_amp;

            float h = ridged_fbm(nx + wx, ny + wy, seed, 6);

            float dx = (u - 0.5f) * 2.0f;
            float dy = (v - 0.5f) * 2.0f;
            float dist = std::sqrt(dx * dx + dy * dy);
            float mask = 1.0f - smooth_step(0.45f, 1.0f, dist);

            h = std::pow(h, 1.15f) * mask;
            hm.at(x, y) = std::clamp(h, 0.0f, 1.0f);
        }
    }
}

Vec3 TextureGenerator::compute_normal(const HeightMap &hm, int x, int y, float height_scale)
{
    int xL = std::max(0, x - 1);
    int xR = std::min(hm.width - 1, x + 1);
    int yD = std::max(0, y - 1);
    int yU = std::min(hm.height - 1, y + 1);

    float hL = hm.at(xL, y) * height_scale;
    float hR = hm.at(xR, y) * height_scale;
    float hD = hm.at(x, yD) * height_scale;
    float hU = hm.at(x, yU) * height_scale;

    Vec3 n{hL - hR, 2.0f, hD - hU};
    float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
    if (len > 0.0f)
    {
        n.x /= len;
        n.y /= len;
        n.z /= len;
    }
    return n;
}

void TextureGenerator::export_obj(const HeightMap &hm, const char *path, float cell_size, float height_scale)
{
    std::ofstream out(path);
    if (!out.is_open())
    {
        return;
    }

    // Vertex
    for (int y = 0; y < hm.height; ++y)
    {
        for (int x = 0; x < hm.width; ++x)
        {
            float vx = x * cell_size;
            float vy = hm.at(x, y) * height_scale;
            float vz = y * cell_size;
            out << "v " << vx << " " << vy << " " << vz << "\n";
        }
    }

    // Normali
    for (int y = 0; y < hm.height; ++y)
    {
        for (int x = 0; x < hm.width; ++x)
        {
            Vec3 n = compute_normal(hm, x, y, height_scale);
            out << "vn " << n.x << " " << n.y << " " << n.z << "\n";
        }
    }

    // Face
    for (int y = 0; y < hm.height - 1; ++y)
    {
        for (int x = 0; x < hm.width - 1; ++x)
        {
            int i0 = y * hm.width + x + 1;
            int i1 = i0 + 1;
            int i2 = (y + 1) * hm.width + x + 1;
            int i3 = i2 + 1;

            out << "f " << i0 << "//" << i0 << " " << i2 << "//" << i2 << " " << i1 << "//" << i1 << "\n";
            out << "f " << i1 << "//" << i1 << " " << i2 << "//" << i2 << " " << i3 << "//" << i3 << "\n";
        }
    }
}