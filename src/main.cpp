#include "render/VulkanRender.hpp"
#include "gen/Generate2DTexture.hpp"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    WinINIT app;

    TextureGenerator textureGenerator;

    HeightMap hm(256, 256);
    textureGenerator.generate_mountain(hm, 2.0f);
    textureGenerator.export_obj(hm, "../model/mountain_0.1.obj", 1.0f, 40.0f);
    return 0;

    return app.Run(hInstance, nCmdShow);
}