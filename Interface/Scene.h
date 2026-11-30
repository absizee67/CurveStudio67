#pragma once

#include "raylib.h"
#include <vector>
#include "../Core/CurveManager.h"

using namespace std;

class Scene
{
public:
    ~Scene();
    void Draw(Rectangle rect, const CurveManager& curves, int selected);
    void Remove(int index);

private:
    // положение камеры
    Camera3D cam = {{21, -17, 17}, {5, 5, 5}, {0, 0, 1}, 45, CAMERA_PERSPECTIVE};
    //фигур
    RenderTexture2D view = {};
    vector<Vector3> pos;
    int drag = -1;

    
    void MoveCamera();
    void Grid();
    Vector3 Point(const Curve& curve, int i, Vector3 pos);
    void MoveCurve();
};
