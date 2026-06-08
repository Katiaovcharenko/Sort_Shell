#include <iostream>
#include <windows.h>
#include <chrono>
#include <vector>
#include <string>
using namespace std;

// ── Глобальные данные для отрисовки ──────────────
vector<int>  g_arr;
int          g_pos1 = -1, g_pos2 = -1;
HWND         g_hwnd = NULL;
bool         g_done = false;
string       g_stepLabel = "";

// ── Отрисовка окна ────────────────────────────────
void drawWindow(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;

    // Фон
    HBRUSH bgBrush = CreateSolidBrush(RGB(15, 27, 45));
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    int n = (int)g_arr.size();
    if (n == 0) { EndPaint(hwnd, &ps); return; }

    int maxVal = 0;
    for (int i = 0; i < n; i++) if (g_arr[i] > maxVal) maxVal = g_arr[i];

    int padL = 40, padR = 40, padT = 60, padB = 60;
    int barW = (W - padL - padR) / n;
    int areaH = H - padT - padB;

    // Заголовок
    SetTextColor(hdc, RGB(224, 242, 254));
    SetBkMode(hdc, TRANSPARENT);
    HFONT hFont = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, TEXT("Segoe UI"));
    SelectObject(hdc, hFont);

    string title = g_done ? "Сортировка завершена!" : ("Шаг: " + g_stepLabel);
    TextOutA(hdc, padL, 18, title.c_str(), (int)title.size());
    DeleteObject(hFont);

    // Столбики
    for (int i = 0; i < n; i++) {
        int barH = (int)((double)g_arr[i] / maxVal * areaH);
        int x = padL + i * barW + 2;
        int y = H - padB - barH;
        int w = barW - 4;

        COLORREF col;
        if (g_done)               col = RGB(34, 197, 94);
        else if (i == g_pos1)     col = RGB(239, 68,  68);
        else if (i == g_pos2)     col = RGB(249, 115, 22);
        else                      col = RGB(14, 165, 233);

        HBRUSH br = CreateSolidBrush(col);
        RECT barRect = { x, y, x + w, H - padB };
        FillRect(hdc, &barRect, br);
        DeleteObject(br);

        // Значение над столбиком
        HFONT hSmall = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH, TEXT("Segoe UI"));
        SelectObject(hdc, hSmall);
        SetTextColor(hdc, RGB(224, 242, 254));
        string val = to_string(g_arr[i]);
        TextOutA(hdc, x + (w - 6) / 2, y - 18, val.c_str(), (int)val.size());
        DeleteObject(hSmall);
    }

    EndPaint(hwnd, &ps);
}

// ── Оконная процедура ─────────────────────────────
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT:  drawWindow(hwnd); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ── Поток окна ────────────────────────────────────
DWORD WINAPI windowThread(LPVOID) {
    HINSTANCE hi = GetModuleHandle(NULL);
    WNDCLASSW wc = {};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hi;
    wc.lpszClassName = L"ShellViz";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    g_hwnd = CreateWindowW(L"ShellViz", L"Сортировка Шелла",
        WS_OVERLAPPEDWINDOW, 100, 100, 900, 500,
        NULL, NULL, hi, NULL);
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

// ── Обновить окно и подождать ─────────────────────
void refresh(int delayMs = 600) {
    if (g_hwnd) {
        InvalidateRect(g_hwnd, NULL, TRUE);
        UpdateWindow(g_hwnd);
    }
    Sleep(delayMs);
}

// ── Сортировка Шелла с анимацией ─────────────────
void shellSortVisual(vector<int>& arr) {
    int n = (int)arr.size();
    int gap = 1;
    while (gap < n / 3) gap = gap * 3 + 1;

    while (gap >= 1) {
        g_stepLabel = "gap = " + to_string(gap);
        for (int i = gap; i < n; i++) {
            int temp = arr[i];
            int j = i;
            while (j >= gap && arr[j - gap] > temp) {
                g_pos1 = j - gap;
                g_pos2 = j;
                arr[j] = arr[j - gap];
                g_arr = arr;
                refresh(300);
                j -= gap;
            }
            arr[j] = temp;
            g_arr = arr;
            g_pos1 = g_pos2 = -1;
            refresh(150);
        }
        gap = (gap - 1) / 3;
    }
    g_done = true;
    g_pos1 = g_pos2 = -1;
    g_arr = arr;
    refresh(100);
}

// ── Консольная часть ──────────────────────────────
void printArray(int arr[], int n) {
    for (int i = 0; i < n; i++) cout << arr[i] << " ";
    cout << endl;
}

void shellSort(int arr[], int n) {
    int gap = 1;
    while (gap < n / 3) gap = gap * 3 + 1;
    while (gap >= 1) {
        for (int i = gap; i < n; i++) {
            int temp = arr[i];
            int j = i;
            while (j >= gap && arr[j - gap] > temp) {
                arr[j] = arr[j - gap];
                j -= gap;
            }
            arr[j] = temp;
        }
        cout << "Шаг " << gap << ": ";
        printArray(arr, n);
        gap = (gap - 1) / 3;
    }
}

bool isSorted(int arr[], int n) {
    for (int i = 1; i < n; i++)
        if (arr[i] < arr[i - 1]) return false;
    return true;
}

void copyArray(int src[], int dst[], int n) {
    for (int i = 0; i < n; i++) dst[i] = src[i];
}

void runTest(const char* name, int arr[], int n) {
    int copy[100];
    copyArray(arr, copy, n);
    cout << "\nТест: " << name << endl;
    cout << "До:    "; printArray(arr, n);
    auto start = chrono::high_resolution_clock::now();
    shellSort(copy, n);
    auto end = chrono::high_resolution_clock::now();
    cout << "После: "; printArray(copy, n);
    cout << "Время: " << chrono::duration<double, milli>(end - start).count() << " мс" << endl;
    cout << "Итог:  " << (isSorted(copy, n) ? "Пройден" : "Ошибка") << endl;
}

// ── MAIN ──────────────────────────────────────────
int main() {
    setlocale(0, "ru");

    // Запускаем окно в отдельном потоке
    CreateThread(NULL, 0, windowThread, NULL, 0, NULL);
    Sleep(300);

    // Данные для визуализации
    vector<int> vizArr = {42, 7, 19, 83, 55, 3, 67, 28, 91, 14};
    g_arr = vizArr;
    refresh(500);

    cout << "Визуализация запущена в отдельном окне..." << endl;
    shellSortVisual(vizArr);
    cout << "Визуализация завершена." << endl << endl;

    // Тесты в консоли
    int t1[] = {42, 7, 19, 83, 55, 3, 67, 28, 91, 14};
    int t2[] = {1, 5, 9, 13, 17, 21, 25, 29, 33, 37};
    int t3[] = {100, 90, 80, 70, 60, 50, 40, 30, 20, 10};
    int t4[] = {5, 5, 3, 3, 8, 8, 1, 1, 7, 7};

    runTest("Случайный массив",       t1, 10);
    runTest("Отсортированный массив", t2, 10);
    runTest("Обратный порядок",       t3, 10);
    runTest("Повторяющиеся элементы", t4, 10);

    cout << "\nНажмите Enter для выхода...";
    cin.get();
    return 0;
}
