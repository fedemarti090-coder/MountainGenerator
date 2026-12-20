#include "Generate2DTexture.hpp"

#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>

// funzione momentanea procedurale
float TextureGenerator::ridge_placeholder(float x, float y)
{
    float n = std::sin(x * 3.1f) * std::cos(y * 2.7f);
    float ridge = 1.0f - std::abs(n);
    return ridge * ridge;
}

void TextureGenerator::generate_mountain(HeightMap &hm, float scale)
{
    for (int y = 0; y < hm.height; ++y)
    {
        for (int x = 0; x < hm.width; ++x)
        {
            float nx = (static_cast<float>(x) / hm.width) * scale;
            float ny = (static_cast<float>(y) / hm.height) * scale;
            float h = ridge_placeholder(nx, ny);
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