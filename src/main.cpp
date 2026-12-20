#include "render/VulkanRender.hpp"
#include "gen/Generate2DTexture.hpp"

#include <shellapi.h>
#include <cstdint>
#include <cwchar>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)pCmdLine;
    (void)nCmdShow;

    WinINIT app;
    TextureGenerator gen;

    uint32_t seed = 23u;

    int argc = 0;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv != nullptr)
    {
        if (argc >= 2)
        {
            wchar_t *end = nullptr;
            unsigned long parsed = std::wcstoul(argv[1], &end, 10);
            if (end != argv[1] && *end == L'\0')
            {
                seed = static_cast<uint32_t>(parsed);
            }
        }
        LocalFree(argv);
    }

    HeightMap hm(256, 256);
    gen.generate_mountain(hm, seed, 4.0f);
    gen.erode_droplets(hm, 20000, seed);
    gen.erode_thermal(hm, 8, 0.012f, 0.2f);
    gen.export_obj(hm, "../model/mountain_0.6.obj", 1.0f, 40.0f);
    return 0;

    // return app.Run(hInstance, nCmdShow);
}