#include "raylib.h"
#include "../Interface/MainWindow.h"

int main()
{
    // 
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1200, 750, "CurveStudio");
    SetWindowMinSize(1200, 750);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    // шрифт
    Font font = LoadFontEx("C:/Windows/Fonts/arial.ttf", 24, nullptr, 1100);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    {
        // создание интерфейса
        MainWindow window(font);
        while (!WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground({21, 23, 28, 255});
            window.Draw();
            EndDrawing();
        }
    }

    
    UnloadFont(font);
    CloseWindow();
    return 0;
}
