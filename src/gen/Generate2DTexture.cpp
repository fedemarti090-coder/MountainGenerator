#include "Generate2DTexture.hpp"

#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstdint>

// =========================================================================================
// ======================== hash  fbm  Ridged Noise  Domain Warping ========================
// =========================================================================================

uint32_t TextureGenerator::hash2d(int x, int y, uint32_t seed) const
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
        float n = gradient_noise_2d(x * freq, y * freq, seed + i * 1013u);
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

float fade_quintic(float t)
{
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

float lerp_f(float a, float b, float t)
{
    return a + t * (b - a);
}

float grad_dot_2d(uint32_t hash, float fx, float fy)
{
    static constexpr float kGrads[8][2] = {
        {1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}, {0.70710678f, 0.70710678f}, {-0.70710678f, 0.70710678f}, {0.70710678f, -0.70710678f}, {-0.70710678f, -0.70710678f}};

    const uint32_t idx = hash & 7u;
    return kGrads[idx][0] * fx + kGrads[idx][1] * fy;
}

float TextureGenerator::gradient_noise_2d(float x, float y, uint32_t seed) const
{
    const int xi = static_cast<int>(std::floor(x));
    const int yi = static_cast<int>(std::floor(y));

    const float xf = x - static_cast<float>(xi);
    const float yf = y - static_cast<float>(yi);

    const float u = fade_quintic(xf);
    const float v = fade_quintic(yf);

    const float n00 = grad_dot_2d(hash2d(xi, yi, seed), xf, yf);
    const float n10 = grad_dot_2d(hash2d(xi + 1, yi, seed), xf - 1.0f, yf);
    const float n01 = grad_dot_2d(hash2d(xi, yi + 1, seed), xf, yf - 1.0f);
    const float n11 = grad_dot_2d(hash2d(xi + 1, yi + 1, seed), xf - 1.0f, yf - 1.0f);

    const float nx0 = lerp_f(n00, n10, u);
    const float nx1 = lerp_f(n01, n11, u);

    return std::clamp(lerp_f(nx0, nx1, v) * 1.41421356f, -1.0f, 1.0f);
}

// =========================================================================================
// =========================================================================================
// =========================================================================================

void TextureGenerator::erode_droplets(HeightMap &hm, int iterations, uint32_t seed)
{
    const int max_steps = 48;
    const float inertia = 0.05f;
    const float min_slope = 0.01f;
    const float capacity = 4.0f;
    const float erode_speed = 0.25f;
    const float deposit_speed = 0.25f;
    const float evaporate_speed = 0.02f;
    const float gravity = 4.0f;

    uint32_t rng = seed;
    auto next_rand = [&]()
    {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float>(rng & 0x00FFFFFFu) / 16777215.0f;
    };

    for (int it = 0; it < iterations; ++it)
    {
        Droplet d;
        d.x = next_rand() * (hm.width - 2);
        d.y = next_rand() * (hm.height - 2);

        for (int step = 0; step < max_steps; ++step)
        {
            int ix = static_cast<int>(d.x);
            int iy = static_cast<int>(d.y);
            if (ix <= 0 || iy <= 0 || ix >= hm.width - 2 || iy >= hm.height - 2)
                break;

            float fx = d.x - ix;
            float fy = d.y - iy;

            float h00 = hm.at(ix, iy);
            float h10 = hm.at(ix + 1, iy);
            float h01 = hm.at(ix, iy + 1);
            float h11 = hm.at(ix + 1, iy + 1);

            float grad_x = (h10 - h00) * (1.0f - fy) + (h11 - h01) * fy;
            float grad_y = (h01 - h00) * (1.0f - fx) + (h11 - h10) * fx;

            d.dir_x = d.dir_x * inertia - grad_x * (1.0f - inertia);
            d.dir_y = d.dir_y * inertia - grad_y * (1.0f - inertia);
            float len = std::hypot(d.dir_x, d.dir_y);
            if (len < 1e-5f)
            {
                float ang = next_rand() * 6.2831853f;
                d.dir_x = std::cos(ang);
                d.dir_y = std::sin(ang);
            }
            else
            {
                d.dir_x /= len;
                d.dir_y /= len;
            }

            float new_x = d.x + d.dir_x;
            float new_y = d.y + d.dir_y;
            int nix = static_cast<int>(new_x);
            int niy = static_cast<int>(new_y);
            if (nix <= 0 || niy <= 0 || nix >= hm.width - 2 || niy >= hm.height - 2)
                break;

            float h_old = h00 * (1 - fx) * (1 - fy) + h10 * fx * (1 - fy) + h01 * (1 - fx) * fy + h11 * fx * fy;
            float nfx = new_x - nix;
            float nfy = new_y - niy;
            float nh00 = hm.at(nix, niy);
            float nh10 = hm.at(nix + 1, niy);
            float nh01 = hm.at(nix, niy + 1);
            float nh11 = hm.at(nix + 1, niy + 1);
            float h_new = nh00 * (1 - nfx) * (1 - nfy) + nh10 * nfx * (1 - nfy) + nh01 * (1 - nfx) * nfy + nh11 * nfx * nfy;
            float delta_h = h_new - h_old;

            float cap = std::max(-delta_h, min_slope) * d.speed * d.water * capacity;

            if (d.sediment > cap || delta_h > 0.0f)
            {
                float to_deposit = (delta_h > 0.0f) ? std::min(delta_h, d.sediment) : (d.sediment - cap) * deposit_speed;
                d.sediment -= to_deposit;
                hm.at(ix, iy) += to_deposit * (1.0f - fx) * (1.0f - fy);
                hm.at(ix + 1, iy) += to_deposit * fx * (1.0f - fy);
                hm.at(ix, iy + 1) += to_deposit * (1.0f - fx) * fy;
                hm.at(ix + 1, iy + 1) += to_deposit * fx * fy;
            }
            else
            {
                float to_erode = std::min((cap - d.sediment) * erode_speed, -delta_h * 0.5f);
                float weights[] = {
                    (1.0f - fx) * (1.0f - fy),
                    fx * (1.0f - fy),
                    (1.0f - fx) * fy,
                    fx * fy};
                float *heights[] = {
                    &hm.at(ix, iy),
                    &hm.at(ix + 1, iy),
                    &hm.at(ix, iy + 1),
                    &hm.at(ix + 1, iy + 1)};
                float eroded = 0.0f;
                for (int i = 0; i < 4; ++i)
                {
                    float removed = std::min(*heights[i], to_erode * weights[i]);
                    *heights[i] -= removed;
                    eroded += removed;
                }
                d.sediment += eroded;
            }

            d.speed = std::sqrt(std::max(0.0f, d.speed * d.speed + (-delta_h) * gravity));
            d.water *= (1.0f - evaporate_speed);
            d.x = new_x;
            d.y = new_y;
        }
    }
}

void TextureGenerator::erode_thermal(HeightMap &hm, int iterations, float talus, float rate)
{
    if (hm.width < 3 || hm.height < 3 || iterations <= 0)
    {
        return;
    }

    static constexpr int kDx[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
    static constexpr int kDy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    static constexpr float kDist[8] = {
        1.41421356f, 1.0f, 1.41421356f,
        1.0f, 1.0f,
        1.41421356f, 1.0f, 1.41421356f};

    std::vector<float> delta(hm.data.size(), 0.0f);

    for (int it = 0; it < iterations; ++it)
    {
        std::fill(delta.begin(), delta.end(), 0.0f);

        for (int y = 1; y < hm.height - 1; ++y)
        {
            for (int x = 1; x < hm.width - 1; ++x)
            {
                float h = hm.at(x, y);
                float max_diff = 0.0f;
                float total_diff = 0.0f;
                float diffs[8]{};

                for (int i = 0; i < 8; ++i)
                {
                    float nh = hm.at(x + kDx[i], y + kDy[i]);
                    float scaled_talus = talus * kDist[i];
                    float diff = (h - nh) - scaled_talus;
                    if (diff > 0.0f)
                    {
                        diffs[i] = diff;
                        total_diff += diff;
                        if (diff > max_diff)
                        {
                            max_diff = diff;
                        }
                    }
                }

                if (total_diff > 0.0f && max_diff > 0.0f)
                {
                    int idx = y * hm.width + x;
                    float moved = max_diff * rate * 0.5f;
                    delta[idx] -= moved;

                    for (int i = 0; i < 8; ++i)
                    {
                        if (diffs[i] > 0.0f)
                        {
                            int nidx = (y + kDy[i]) * hm.width + (x + kDx[i]);
                            delta[nidx] += moved * (diffs[i] / total_diff);
                        }
                    }
                }
            }
        }

        for (size_t i = 0; i < hm.data.size(); ++i)
        {
            hm.data[i] = std::max(0.0f, hm.data[i] + delta[i]);
        }
    }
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