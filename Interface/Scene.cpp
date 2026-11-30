#include "Scene.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

using namespace std;

// размер сетки и число отрезков кривой
const float gridSize = 14;
const int segments = 100;

//поле
const Vector3 ends[] = {{gridSize + 1, 0, 0}, {0, gridSize + 1, 0}, {0, 0, gridSize + 1}};
const Color colors[] = {RED, GREEN, BLUE};
const char* const names[] = {"X", "Y", "Z"};


Scene::~Scene()
{
    if (view.id)
        UnloadRenderTexture(view);
}

// удаление положения кривой
void Scene::Remove(int index)
{
    pos.erase(pos.begin() + index);
    drag = -1;
}

// камера
void Scene::MoveCamera()
{
    
    Vector3 forward = Vector3Subtract(cam.target, cam.position);
    forward.z = 0;
    forward = Vector3Normalize(forward);
    Vector3 right = Vector3CrossProduct(forward, cam.up);
    Vector3 move = {};
    
    if (IsKeyDown(KEY_W)) move = Vector3Add(move, forward);
    if (IsKeyDown(KEY_S)) move = Vector3Subtract(move, forward);
    if (IsKeyDown(KEY_D)) move = Vector3Add(move, right);
    if (IsKeyDown(KEY_A)) move = Vector3Subtract(move, right);
    // скорость
    move = Vector3Scale(Vector3Normalize(move), 6 * GetFrameTime());
    cam.position = Vector3Add(cam.position, move);
    cam.target = Vector3Add(cam.target, move);

    bool rotate = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    float wheel = GetMouseWheelMove();

   
    Vector3 offset = Vector3Subtract(cam.position, cam.target);
    float dist = Vector3Length(offset);
    float yaw = atan2(offset.y, offset.x);
    float pitch = asin(clamp(offset.z / dist, -1.0f, 1.0f));

    // вращение 
    if (rotate)
    {
        Vector2 mouse = GetMouseDelta();
        yaw -= mouse.x * 0.005f;
        pitch = clamp(pitch + mouse.y * 0.005f, -1.4f, 1.4f);
    }

    // приближение
    dist = clamp(dist * pow(0.9f, wheel), 2.0f, 100.0f);
    offset = {dist * cos(pitch) * cos(yaw),
              dist * cos(pitch) * sin(yaw), dist * sin(pitch)};
    cam.position = Vector3Add(cam.target, offset);
}

// отрисовка сетки 
void Scene::Grid()
{
    Color gray = {45, 45, 45, 255};
    for (float i = 1; i <= gridSize; ++i)
    {
        DrawLine3D({i, 0, 0}, {i, gridSize, 0}, gray);
        DrawLine3D({0, i, 0}, {gridSize, i, 0}, gray);
        DrawLine3D({i, 0, 0}, {i, 0, gridSize}, gray);
        DrawLine3D({0, 0, i}, {gridSize, 0, i}, gray);
        DrawLine3D({0, i, 0}, {0, i, gridSize}, gray);
        DrawLine3D({0, 0, i}, {0, gridSize, i}, gray);
    }
    
    for (int i = 0; i < 3; ++i)
        DrawLine3D({}, ends[i], colors[i]);
}


Vector3 Scene::Point(const Curve& curve, int i, Vector3 pos)
{
    double t = 2 * Curve::kPi * i / segments;
    Point3D p = curve.GetPoint(t);
    return Vector3Add({float(p.x), float(p.y), float(p.z)}, pos);
}

// перетаскивание 
void Scene::MoveCurve()
{
    
    Vector3 forward = Vector3Normalize(Vector3Subtract(cam.target, cam.position));
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, cam.up));
    Vector3 up = Vector3CrossProduct(right, forward);
    Vector2 mouse = GetMouseDelta();

    float scale = 0.05f;
    Vector3 move = Vector3Add(Vector3Scale(right, mouse.x), Vector3Scale(up, -mouse.y));
    pos[drag] = Vector3Add(pos[drag], Vector3Scale(move, scale));
}

// 3д отрисовка
void Scene::Draw(Rectangle rect, const CurveManager& curves, int selected)
{
    int w = int(rect.width), h = int(rect.height);
   
    if (!view.id || view.texture.width != w || view.texture.height != h)
    {
        if (view.id) UnloadRenderTexture(view);
        view = LoadRenderTexture(w, h);
    }

    // начальное положение 
    pos.resize(curves.Size(), {gridSize / 2, gridSize / 2, 1});
    // управление камерой
    bool inside = CheckCollisionPointRec(GetMousePosition(), rect);
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        drag = -1;

    if (inside && drag < 0)
    {
        MoveCamera();
        if (selected >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            drag = selected;
    }
    else if (drag >= 0)
        MoveCurve();

    // начало отрисовки
    BeginTextureMode(view);
    ClearBackground(BLACK);
    BeginMode3D(cam);
    Grid();
    // построение кривых 
    for (int i = 0; i < int(curves.Size()); ++i)
    {
        const Curve& curve = *curves.At(i);
        int n = curve.GetType() == CurveType::Helix ? 3 * segments : segments;
        // выделение кривой
        Color color = i == selected ? YELLOW : WHITE;
        Vector3 a = Point(curve, 0, pos[i]);
        for (int j = 1; j <= n; ++j)
        {
            Vector3 b = Point(curve, j, pos[i]);
            DrawLine3D(a, b, color);
            a = b;
        }
    }
    
    EndMode3D();
    Vector3 forward = Vector3Subtract(cam.target, cam.position);
    for (int i = 0; i < 3; ++i)
    {
        if (Vector3DotProduct(Vector3Subtract(ends[i], cam.position), forward) <= 0)
            continue;
        Vector2 p = GetWorldToScreenEx(ends[i], cam, w, h);
        DrawText(names[i], int(p.x), int(p.y), 20, colors[i]);
    }
    // вывод
    EndTextureMode();
    DrawTexturePro(view.texture, {0, 0, float(w), -float(h)}, rect, {0, 0}, 0, WHITE);
}
