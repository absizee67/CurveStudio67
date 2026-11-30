#include "MainWindow.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstdio>

using namespace std;


const Color panel = {30, 33, 40, 255};
const Color button = {44, 49, 59, 255};
const Color accent = {58, 105, 169, 255};
const Color text = {225, 229, 236, 255};
const Color line = {104, 114, 132, 255};
const int rows = 3;
const float listHeight = rows * 26 - 2;

// отрисовка текста
void MainWindow::Text(const char* str, float x, float y)
{
    DrawTextEx(font, str, {x, y}, 16, 0.5f, text);
}

// кнопка
bool MainWindow::Button(const char* str, Rectangle rect, bool active)
{
    DrawRectangleRec(rect, active ? accent : button);
    Vector2 size = MeasureTextEx(font, str, 16, 0.5f);
    Text(str, rect.x + (rect.width - size.x) / 2, rect.y + (rect.height - size.y) / 2);
    return CheckCollisionPointRec(GetMousePosition(), rect) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// поле ввода числового параметра
double MainWindow::Input(const char* str, double value, int y)
{
    Rectangle rect = {138, float(y), 136, 24};
    
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(GetMousePosition(), rect))
        {
            edit = y;
            input = TextFormat("%.10g", value);
            fresh = true;
        }
        else if (edit == y)
            edit = -1;
    }

    if (edit == y)
    {
        // ввод цифр
        for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
        {
            bool digit = c >= '0' && c <= '9';
            if (!digit && c != '.' && c != ',')
                continue;
            if (fresh) input.clear();
            fresh = false;
            if (input.size() < 10) input += char(c == ',' ? '.' : c);
        }
        // удаление
        if (IsKeyPressed(KEY_BACKSPACE))
        {
            if (fresh) input.clear();
            else if (!input.empty()) input.pop_back();
            fresh = false;
        }
        // сохранение
        if (IsKeyPressed(KEY_ENTER))
        {
            char* end;
            double n = strtod(input.c_str(), &end);
            bool valid = end != input.c_str() && *end == '\0' &&
                         isfinite(n) && n >= Curve::kMinPositiveValue;
            if (valid && !fresh && value != n)
            {
                value = n;
                changed = true;
            }
            if (valid) edit = -1;
        }
        if (IsKeyPressed(KEY_ESCAPE)) edit = -1;
    }

    // отрисовка поля 
    Text(str, 28, rect.y + 3);
    DrawRectangleRec(rect, edit == y ? accent : button);
    const char* number = edit == y ? input.c_str() : TextFormat("%.10g", value);
    BeginScissorMode(int(rect.x), int(rect.y), int(rect.width), int(rect.height));
    Text(number, rect.x + 5, rect.y + 3);
    EndScissorMode();
    return value;
}

// прокрутка
void MainWindow::Scroll(Rectangle rect, int count, int visible, int& offset, int id)
{
    // отграничение
    int limit = max(0, count - visible);
    Vector2 mouse = GetMousePosition();
    if (CheckCollisionPointRec(mouse, rect))
        offset -= int(GetMouseWheelMove());
    offset = clamp(offset, 0, limit);
    if (limit == 0)
    {
        if (scrollId == id) scrollId = 0;
        return;
    }

    // ползунок
    Rectangle bar = {rect.x + rect.width - 10, rect.y, 10, rect.height};
    float h = max(16.0f, bar.height * visible / count);
    float range = bar.height - h;
    Rectangle thumb = {bar.x, bar.y + range * offset / limit, bar.width, h};
    
    if (CheckCollisionPointRec(mouse, bar) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        scrollId = id;
        scrollGrab = CheckCollisionPointRec(mouse, thumb) ? mouse.y - thumb.y : h / 2;
    }
    if (scrollId == id)
    {
        float part = clamp((mouse.y - bar.y - scrollGrab) / range, 0.0f, 1.0f);
        offset = int(part * limit);
        thumb.y = bar.y + range * offset / limit;
    }
    DrawRectangleRec(bar, button);
    DrawRectangleRec(thumb, accent);
}

// списки кривых
void MainWindow::DrawList()
{
    Text("Кривые", 28, 68);
    int count = int(curves.Size());
    Scroll({28, 90, 246, listHeight}, count, rows, listScroll, 1);
    float w = count > rows ? 230 : 246;
    // отрисовка
    for (int i = listScroll; i < count && i < listScroll + rows; ++i)
    {
        const char* name = TextFormat("%s #%d", curves.At(i)->GetDefaultName().c_str(), i + 1);
        if (Button(name, {28, 90.0f + (i - listScroll) * 26, w, 24}, selected == i))
            selected = i;
    }

    
    DrawLine(28, 174, 274, 174, line);
    Text("Добавить", 28, 182);
    if (Button("Окружность", {28, 202, 246, 22}))
        curves.AddCircle(1.0);
    if (Button("Эллипс", {28, 228, 246, 22}))
        curves.AddEllipse(2.0, 1.0);
    if (Button("Спираль", {28, 254, 246, 22}))
        curves.AddHelix(1.0, 1.0);
    if (Button("Случайные", {28, 280, 246, 22}))
        curves.GenerateRandom(5);
    // выбор кривой
    if (int(curves.Size()) != count)
    {
        changed = true;
        selected = int(curves.Size()) - 1;
        listScroll = max(0, selected - rows + 1);
    }
}


void MainWindow::DrawParams()
{
    Text("Параметры", 28, 322);
    Curve* curve = selected >= 0 ? curves.At(selected) : nullptr;
    if (!curve)
    {
        Text("Кривая не выбрана", 28, 346);
        return;
    }
    Text(curve->GetDefaultName().c_str(), 28, 346);
    CurveType type = curve->GetType();
    // поля ввода от выбранной кривой
    if (type == CurveType::Circle)
    {
        auto* c = static_cast<Circle*>(curve);
        c->SetRadius(Input("Радиус", c->GetRadius(), 366));
    }
    else if (type == CurveType::Ellipse)
    {
        auto* e = static_cast<Ellipse*>(curve);
        e->SetRadiusX(Input("Радиус X", e->GetRadiusX(), 366));
        e->SetRadiusY(Input("Радиус Y", e->GetRadiusY(), 402));
    }
    else if (type == CurveType::Helix)
    {
        auto* h = static_cast<Helix*>(curve);
        h->SetRadius(Input("Радиус", h->GetRadius(), 366));
        h->SetStep(Input("Шаг", h->GetStep(), 402));
    }

    
    int y = type == CurveType::Circle ? 410 : 446;
    if (Button("Удалить", {28, float(y), 246, 26}))
    {
        scene.Remove(selected);
        curves.RemoveAt(selected);
        changed = true;
        selected = -1;
        edit = -1;
    }
}

// вывод точки и производной всех кривых 
void MainWindow::PrintResults(const vector<const Circle*>& circles, double sum)
{
    printf("\nResults at t = pi/4\n");
    for (int i = 0; i < int(curves.Size()); ++i)
    {
        const Curve* c = curves.At(i);
        Point3D p = c->GetPoint(Curve::kPiOverFour);
        Point3D d = c->GetDerivative(Curve::kPiOverFour);
        printf("Curve #%d: point (%.10g, %.10g, %.10g), derivative (%.10g, %.10g, %.10g)\n",
            i + 1, p.x, p.y, p.z, d.x, d.y, d.z);
    }

    // вывод 
    printf("Sorted circle radii:\n");
    for (const Circle* c : circles)
        printf("R = %.10g\n", c->GetRadius());
    printf("Total radius: %.10g\n", sum);
}

// отображение расчётов 
void MainWindow::DrawResults()
{
    DrawLine(28, 484, 274, 484, line);
    Text("Расчёты при t = pi/4", 28, 492);
    auto circles = curves.GetSortedCircles();
    double sum = curves.GetCirclesRadiusSum();
    Text(TextFormat("Окружности: %d", int(circles.size())), 28, 514);
    Text(TextFormat("Сумма радиусов: %.6g", sum), 28, 536);

    // обновление консоли только при изменении кривых
    if (changed)
    {
        PrintResults(circles, sum);
        changed = false;
    }

    // формирование строк с расчётами выбранной кривой
    vector<string> lines;
    const Curve* c = selected >= 0 ? curves.At(selected) : nullptr;
    if (c)
    {
        Point3D p = c->GetPoint(Curve::kPiOverFour);
        Point3D d = c->GetDerivative(Curve::kPiOverFour);
        lines.push_back(TextFormat("%s #%d", c->GetDefaultName().c_str(), selected + 1));
        lines.push_back(TextFormat("Точка: (%.4g, %.4g, %.4g)", p.x, p.y, p.z));
        lines.push_back(TextFormat("Произв.: (%.4g, %.4g, %.4g)", d.x, d.y, d.z));
    }

    
    lines.push_back("Радиусы по возрастанию:");
    for (const Circle* circle : circles)
        lines.push_back(TextFormat("R = %.6g", circle->GetRadius()));

    // прокрутка и отрисовка видимых результатов
    int visible = (GetScreenHeight() - 580) / 20;
    Rectangle rect = {28, 562, 246, float(visible * 20)};
    int count = int(lines.size());
    Scroll(rect, count, visible, resultScroll, 2);
    for (int i = resultScroll; i < count && i < resultScroll + visible; ++i)
    {
        const char* str = lines[i].c_str();
        DrawTextEx(font, str, {28, rect.y + (i - resultScroll) * 20}, 14, 0.5f, text);
    }
}

// отрисовка
void MainWindow::Draw()
{
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        scrollId = 0;

    Text("CurveStudio / Редактор 3D-кривых", 16, 20);
    DrawRectangle(16, 58, 270, GetScreenHeight() - 74, panel);
    DrawLine(28, 314, 274, 314, line);
    
    int before = selected;
    DrawList();
    if (selected != before) edit = -1;
    DrawParams();
    if (selected != before) resultScroll = 0;
    DrawResults();

    // отрисовка сцены 3д
    scene.Draw({298, 58, float(GetScreenWidth() - 314), float(GetScreenHeight() - 74)}, curves, selected);
}
