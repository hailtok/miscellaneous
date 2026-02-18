#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>

// 結構：儲存訊息紀錄
struct LatencyRecord {
    std::string msgType;
    long long timestamp;
    WPARAM wp;
};

// 全域變數
std::vector<LatencyRecord> g_records;
LARGE_INTEGER g_frequency;

// 紀錄訊息的輔助函式
void RecordEvent(const std::string& type, WPARAM wp) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    g_records.push_back({ type, now.QuadPart, wp });
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_KEYDOWN:
        RecordEvent("KEYDOWN", wParam);
        break;

    case WM_IME_STARTCOMPOSITION:
        RecordEvent("IME_START", wParam);
        break;

    case WM_IME_COMPOSITION:
        // GCS_RESULTSTR 代表按下 Enter 或選字完成產出文字
        if (lParam & GCS_RESULTSTR) {
            RecordEvent("IME_RESULT", wParam);
        }
        break;

    case WM_CHAR:
        RecordEvent("WM_CHAR", wParam);
        break;

    case WM_LBUTTONDOWN:
        // 點擊滑鼠左鍵，印出目前所有紀錄並清空
        std::cout << "\n--- Latency Report (ms relative to first KEYDOWN) ---" << std::endl;
        if (!g_records.empty()) {
            long long startT = 0;
            bool firstDownFound = false;

            for (const auto& r : g_records) {
                if (!firstDownFound && r.msgType == "KEYDOWN") {
                    startT = r.timestamp;
                    firstDownFound = true;
                }

                double ms = 0;
                if (firstDownFound) {
                    ms = (double)(r.timestamp - startT) * 1000.0 / g_frequency.QuadPart;
                }

                std::cout << std::left << std::setw(12) << r.msgType
                    << " | Param: " << std::setw(5) << r.wp
                    << " | Offset: " << std::fixed << std::setprecision(4) << ms << " ms" << std::endl;
            }
            g_records.clear();
        }
        std::cout << "--- End of Report ---\n" << std::endl;
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int main() {
    // 初始化高精度計時頻率
    QueryPerformanceFrequency(&g_frequency);

    const TCHAR CLASS_NAME[] = TEXT("LatencyLabClass");
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW); // 加上游標方便點擊
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, CLASS_NAME, TEXT("IME 精準延遲實驗室"),
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 500, 400,
        NULL, NULL, GetModuleHandle(NULL), NULL);

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, SW_SHOW);

    std::cout << "=== 實驗說明 ===" << std::endl;
    std::cout << "1. 在視窗內打字 (分別測試純英文輸入法與中文輸入法)" << std::endl;
    std::cout << "2. 打完一串字後，用滑鼠點擊視窗內部" << std::endl;
    std::cout << "3. 程式會在此處印出精確的時間差報告" << std::endl;

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}