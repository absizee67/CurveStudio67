#pragma once

#include "Scene.h"
#include <string>

using namespace std;

class MainWindow
{
public:
    MainWindow(Font font) : font(font) {}
    void Draw();

private:
    // шрифт, 3д
    Font font;
    CurveManager curves;
    Scene scene;
    
    int selected = -1;
    int listScroll = 0;
    int resultScroll = 0;
    int scrollId = 0;
    bool changed = true;
    float scrollGrab = 0;
    int edit = -1;
    bool fresh = false;
    string input;

    // вспомогательные методы интерфейса
    void Text(const char* str, float x, float y);
    bool Button(const char* str, Rectangle rect, bool active = false);
    double Input(const char* str, double value, int y);
    void Scroll(Rectangle rect, int count, int visible, int& offset, int id);
    // отрисовка отдельных блоков и вывод расчётов
    void DrawList();
    void DrawParams();
    void DrawResults();
    void PrintResults(const vector<const Circle*>& circles, double sum);
};
