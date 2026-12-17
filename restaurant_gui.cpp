// ============================================================
//  أم العيال لاكل الأبطال
//  Restaurant Delivery Orders - window version (Win32 API)
//  Algorithm Design and Analysis - practical project
//
//  This file only adds a window. It contains no algorithm: the
//  Order and DeliveryManager classes come from restaurant_orders.cpp,
//  and every button shows exactly what the console menu prints for
//  the same choice.
//
//  The source is UTF-8 because the project name is Arabic, so the
//  window uses the wide Win32 functions (RegisterClassW, CreateWindowExW,
//  SetWindowTextW, SendMessageW, DrawTextW) and converts our UTF-8
//  strings with MultiByteToWideChar.
//
//  Build with MinGW (g++):
//    g++ -std=c++17 -O2 -mwindows -static -o restaurant_gui.exe restaurant_gui.cpp
//
//  Build with Visual Studio (Developer Command Prompt):
//    cl /std:c++17 /EHsc /utf-8 /O2 restaurant_gui.cpp /link /SUBSYSTEM:WINDOWS /OUT:restaurant_gui.exe
// ============================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstring>
#include <sstream>
#include <string>

// Reuse the console program instead of copying it. Its classes, its
// printing and its prompts all stay in one place. The console file also
// has its own main(); we rename it so it cannot clash with WinMain below,
// and we never call it.
#define main consoleMain
#include "restaurant_orders.cpp"
#undef main


// ------------------------------------------------------------
//  Text helpers
// ------------------------------------------------------------

// Our strings are UTF-8 (the source file is UTF-8). Windows wants UTF-16,
// so every string that goes to a wide function passes through here.
static std::wstring wide(const std::string& text) {
    if (text.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), NULL, 0);
    std::wstring out((size_t)size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &out[0], size);
    return out;
}

// A multiline edit control starts a new line at "\r\n" only, and the text
// from cout has plain "\n", so we add the "\r" here, once, for every write.
static std::string forEditControl(const std::string& text) {
    std::string out;
    out.reserve(text.size() + text.size() / 8 + 16);
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\n') out += '\r';
        out += text[i];
    }
    return out;
}


// ------------------------------------------------------------
//  The tasks, in the same order as the console menu
// ------------------------------------------------------------
enum Task {
    TASK_LOAD = 1, TASK_RANDOM, TASK_SHOW,
    TASK_MERGE_VALUE, TASK_MERGE_PROFIT, TASK_QUICK_VALUE, TASK_QUICK_PROFIT,
    TASK_KTH_CHEAPEST, TASK_MEDIAN, TASK_KTH_PROFIT,
    TASK_PLAN, TASK_TIMING, TASK_SELF_TEST
};

static const int BUTTON_COUNT = 13;

struct ButtonInfo {
    const char* label;
    int task;
};

// Grouped so the window reads like the console menu: orders, sorting,
// the rank questions, then delivery and the checks.
static const ButtonInfo BUTTONS[BUTTON_COUNT] = {
    { "1   Load the 20 sample orders",   TASK_LOAD },
    { "2   Generate random orders",      TASK_RANDOM },
    { "3   Show the orders",             TASK_SHOW },
    { "4   Merge sort by value",         TASK_MERGE_VALUE },
    { "5   Merge sort by profit",        TASK_MERGE_PROFIT },
    { "6   Quick sort by value",         TASK_QUICK_VALUE },
    { "7   Quick sort by profit",        TASK_QUICK_PROFIT },
    { "8   k-th cheapest order",         TASK_KTH_CHEAPEST },
    { "9   Median order",                TASK_MEDIAN },
    { "10  k-th most profitable order",  TASK_KTH_PROFIT },
    { "11  Plan the delivery run",       TASK_PLAN },
    { "12  Timing comparison",           TASK_TIMING },
    { "13  Self test",                   TASK_SELF_TEST }
};

struct GroupInfo {
    const char* caption;
    int first;
    int count;
};

static const int GROUP_COUNT = 4;
static const GroupInfo GROUPS[GROUP_COUNT] = {
    { "ORDERS",              0,  3 },
    { "SORTING",             3,  4 },
    { "RANK QUESTIONS",      7,  3 },
    { "DELIVERY AND CHECKS", 10, 3 }
};

// ------------------------------------------------------------
//  Window state
// ------------------------------------------------------------
static const int ID_INPUT = 201;        // the box where the number is typed
static const int ID_OUTPUT = 202;       // the read-only results panel

static HWND outputBox = NULL;
static HWND inputBox = NULL;
static DeliveryManager* manager = NULL;

static HFONT headerFont = NULL;         // Segoe UI, has Arabic glyphs
static HFONT buttonFont = NULL;         // Segoe UI
static HFONT captionFont = NULL;        // Segoe UI, small
static HFONT monoFont = NULL;           // Consolas, for the numbers only

static RECT buttonRect[BUTTON_COUNT];   // filled once by layOut()
static int hoverButton = -1;            // index of the button under the mouse
static std::string statusText = "Ready. Pick a task on the left.";

// Colours, kept in one place so the window is easy to restyle.
static const COLORREF COLOUR_BACKGROUND = RGB(243, 244, 246);
static const COLORREF COLOUR_HEADER     = RGB(31, 56, 100);
static const COLORREF COLOUR_HEADER_TEXT= RGB(255, 255, 255);
static const COLORREF COLOUR_HEADER_SUB = RGB(190, 205, 235);
static const COLORREF COLOUR_BUTTON     = RGB(255, 255, 255);
static const COLORREF COLOUR_BUTTON_HOT = RGB(222, 233, 250);
static const COLORREF COLOUR_BORDER     = RGB(200, 205, 214);
static const COLORREF COLOUR_BORDER_HOT = RGB(31, 56, 100);
static const COLORREF COLOUR_TEXT       = RGB(32, 33, 36);
static const COLORREF COLOUR_CAPTION    = RGB(95, 100, 110);
static const COLORREF COLOUR_PANEL      = RGB(251, 251, 253);

static const int HEADER_HEIGHT = 70;
static const int LEFT_WIDTH = 300;

static HWND mainWindow = NULL;

// Where each button sits. Called once, so painting and hit-testing always agree.
static void layOut() {
    int y = HEADER_HEIGHT + 14;
    for (int g = 0; g < GROUP_COUNT; g++) {
        y += 20;                                    // room for the group caption
        for (int i = 0; i < GROUPS[g].count; i++) {
            int index = GROUPS[g].first + i;
            buttonRect[index].left = 12;
            buttonRect[index].right = 12 + 276;
            buttonRect[index].top = y;
            buttonRect[index].bottom = y + 28;
            y += 30;
        }
        y += 6;
    }
}

// The tasks that ask the console for a number.
static bool needsNumber(int task) {
    return task == TASK_RANDOM || task == TASK_KTH_CHEAPEST
        || task == TASK_KTH_PROFIT || task == TASK_PLAN;
}


// ------------------------------------------------------------
//  Running one task
//  Every DeliveryManager method prints to cout and, for the tasks
//  above, reads from cin. Here we point both at strings: the method
//  runs unchanged, and we get back the exact text the console would
//  show, prompts and all.
// ------------------------------------------------------------
static std::string runTask(DeliveryManager& orders, int task, const std::string& typedNumber) {
    std::ostringstream printed;
    std::istringstream typedIn(typedNumber);

    std::streambuf* oldOut = std::cout.rdbuf(printed.rdbuf());
    std::streambuf* oldIn = std::cin.rdbuf(typedIn.rdbuf());

    switch (task) {
    case TASK_LOAD:         orders.loadSampleOrders();      break;
    case TASK_RANDOM:       orders.generateOrders();        break;
    case TASK_SHOW:         orders.showOrders();            break;
    case TASK_MERGE_VALUE:  orders.mergeSortByValue();      break;
    case TASK_MERGE_PROFIT: orders.mergeSortByProfit();     break;
    case TASK_QUICK_VALUE:  orders.quickSortByValue();      break;
    case TASK_QUICK_PROFIT: orders.quickSortByProfit();     break;
    case TASK_KTH_CHEAPEST: orders.showKthCheapest();       break;
    case TASK_MEDIAN:       orders.showMedian();            break;
    case TASK_KTH_PROFIT:   orders.showKthMostProfitable(); break;
    case TASK_PLAN:         orders.planDeliveryRun();       break;
    case TASK_TIMING:       orders.runTimingTest();         break;
    case TASK_SELF_TEST:    orders.runSelfTest();           break;
    }

    std::cout.rdbuf(oldOut);
    std::cin.rdbuf(oldIn);
    return printed.str();
}

// UTF-16 back to UTF-8, for the number typed in the box.
static std::string narrow(const std::wstring& text) {
    if (text.empty()) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(),
                                   NULL, 0, NULL, NULL);
    std::string out((size_t)size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(),
                        &out[0], size, NULL, NULL);
    return out;
}

static bool readNumber(int& value) {
    wchar_t text[64] = {0};
    GetWindowTextW(inputBox, text, 64);
    std::istringstream in(narrow(text));
    return (bool)(in >> value);
}

static void showText(const std::string& text) {
    std::wstring lines = wide(forEditControl(text));
    SetWindowTextW(outputBox, lines.c_str());
}

static void setStatus(const std::string& text) {
    statusText = text;
    if (mainWindow) InvalidateRect(mainWindow, NULL, FALSE);
}

// One button pressed: get the number if this task needs one, run the task,
// put its text in the results panel and say what happened in the status line.
static void runTaskFromButton(HWND window, int task) {
    std::string typedNumber;
    if (needsNumber(task)) {
        int value = 0;
        if (!readNumber(value)) {
            MessageBoxW(window, L"Type a whole number in the value box first.",
                        L"A number is needed", MB_OK | MB_ICONINFORMATION);
            return;
        }
        std::ostringstream number;
        number << value;
        typedNumber = number.str();
    }

    showText("Working...");
    setStatus("Working...");
    UpdateWindow(window);

    std::string text = runTask(*manager, task, typedNumber);
    showText(text);

    // Status line: the button label without its leading number.
    const char* label = BUTTONS[task - 1].label;
    while (*label && (*label < '0' || *label > '9')) label++;
    while (*label >= '0' && *label <= '9') label++;
    while (*label == ' ') label++;
    setStatus(std::string("Done: ") + label);
}

// ------------------------------------------------------------
//  Fonts and drawing
// ------------------------------------------------------------
static HBRUSH panelBrush = NULL;

static HFONT makeFont(int height, int weight, const char* face, DWORD pitch) {
    std::wstring name = wide(face);
    return CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, pitch, name.c_str());
}

// The results panel shows the console table, so it needs a fixed-pitch font.
// Windows quietly substitutes a font when the face is missing, so we ask
// which face we really got and fall back to Courier New, which every
// Windows has and which is also fixed pitch.
static HFONT makeMonoFont() {
    HFONT font = makeFont(15, FW_NORMAL, "Consolas", FIXED_PITCH | FF_MODERN);

    wchar_t face[64] = {0};
    HDC screen = GetDC(NULL);
    HGDIOBJ previous = SelectObject(screen, font);
    GetTextFaceW(screen, 64, face);
    SelectObject(screen, previous);
    ReleaseDC(NULL, screen);

    if (wcscmp(face, L"Consolas") != 0) {
        DeleteObject(font);
        font = makeFont(15, FW_NORMAL, "Courier New", FIXED_PITCH | FF_MODERN);
    }
    return font;
}

static void fillColour(HDC dc, const RECT& area, COLORREF colour) {
    HBRUSH brush = CreateSolidBrush(colour);
    FillRect(dc, &area, brush);
    DeleteObject(brush);
}

static void drawLine(HDC dc, const std::wstring& text, RECT area, HFONT font,
                     COLORREF colour, UINT format) {
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetTextColor(dc, colour);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, text.c_str(), -1, &area, format);
    SelectObject(dc, oldFont);
}

static void paintWindow(HWND window) {
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);

    RECT client;
    GetClientRect(window, &client);
    fillColour(dc, client, COLOUR_BACKGROUND);

    // The coloured band at the top, with the Arabic project name in it.
    RECT header = { 0, 0, client.right, HEADER_HEIGHT };
    fillColour(dc, header, COLOUR_HEADER);

    RECT title = { 24, 8, header.right - 24, 44 };
    drawLine(dc, wide("أم العيال لاكل الأبطال"),
             title, headerFont, COLOUR_HEADER_TEXT,
             DT_RIGHT | DT_RTLREADING | DT_SINGLELINE | DT_VCENTER);

    RECT subtitle = { 24, 42, header.right - 24, HEADER_HEIGHT - 4 };
    drawLine(dc, L"Restaurant Delivery Orders - Algorithms Project",
             subtitle, captionFont, COLOUR_HEADER_SUB, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    // Group captions and the buttons themselves.
    for (int g = 0; g < GROUP_COUNT; g++) {
        int first = GROUPS[g].first;
        RECT caption = { buttonRect[first].left + 2, buttonRect[first].top - 19,
                         buttonRect[first].right, buttonRect[first].top - 3 };
        drawLine(dc, wide(GROUPS[g].caption), caption, captionFont, COLOUR_CAPTION,
                 DT_LEFT | DT_SINGLELINE | DT_BOTTOM);

        for (int i = 0; i < GROUPS[g].count; i++) {
            int index = first + i;
            RECT box = buttonRect[index];
            bool hot = (index == hoverButton);

            fillColour(dc, box, hot ? COLOUR_BUTTON_HOT : COLOUR_BUTTON);
            HBRUSH frame = CreateSolidBrush(hot ? COLOUR_BORDER_HOT : COLOUR_BORDER);
            FrameRect(dc, &box, frame);
            DeleteObject(frame);

            RECT text = box;
            text.left += 12;
            drawLine(dc, wide(BUTTONS[index].label), text, buttonFont, COLOUR_TEXT,
                     DT_LEFT | DT_SINGLELINE | DT_VCENTER);
        }
    }

    // Label above the value box.
    RECT valueLabel = { 12, 572, LEFT_WIDTH - 12, 590 };
    drawLine(dc, L"Value (N, k or load limit):", valueLabel, captionFont, COLOUR_CAPTION,
             DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    // Status line along the bottom.
    RECT status = { 12, client.bottom - 32, client.right - 12, client.bottom - 10 };
    drawLine(dc, wide(statusText), status, captionFont, COLOUR_CAPTION,
             DT_LEFT | DT_SINGLELINE | DT_VCENTER);

    EndPaint(window, &paint);
}

// ------------------------------------------------------------
//  Building the window
// ------------------------------------------------------------
static bool trackingMouse = false;

static void createControls(HWND window, HINSTANCE instance) {
    // Segoe UI has the Arabic glyphs for the header; Consolas keeps the
    // numbers of the console table in line.
    headerFont = makeFont(28, FW_BOLD, "Segoe UI", DEFAULT_PITCH | FF_DONTCARE);
    buttonFont = makeFont(15, FW_NORMAL, "Segoe UI", DEFAULT_PITCH | FF_DONTCARE);
    captionFont = makeFont(13, FW_NORMAL, "Segoe UI", DEFAULT_PITCH | FF_DONTCARE);
    monoFont = makeMonoFont();
    panelBrush = CreateSolidBrush(COLOUR_PANEL);

    inputBox = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"5",
                               WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                               12, 592, 120, 24, window,
                               (HMENU)(INT_PTR)ID_INPUT, instance, NULL);
    SendMessageW(inputBox, WM_SETFONT, (WPARAM)buttonFont, TRUE);

    // The results panel: light background, fixed-pitch font, read only.
    outputBox = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL
                                | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                                310, 84, 740, 536, window,
                                (HMENU)(INT_PTR)ID_OUTPUT, instance, NULL);
    SendMessageW(outputBox, WM_SETFONT, (WPARAM)monoFont, TRUE);

    showText("Press a task on the left. For the tasks that ask a question "
             "the number comes from the value box below the buttons.");
}

// Which button is under this point, or -1.
static int buttonAt(POINT point) {
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (PtInRect(&buttonRect[i], point)) return i;
    }
    return -1;
}

static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        mainWindow = window;
        layOut();
        createControls(window, ((LPCREATESTRUCTW)lParam)->hInstance);
        return 0;

    case WM_PAINT:
        paintWindow(window);
        return 0;

    case WM_ERASEBKGND:
        return 1;               // the whole window is painted in WM_PAINT

    case WM_MOUSEMOVE: {
        POINT point;
        point.x = (short)LOWORD(lParam);
        point.y = (short)HIWORD(lParam);
        int over = buttonAt(point);
        if (over != hoverButton) {
            hoverButton = over;
            InvalidateRect(window, NULL, FALSE);
        }
        if (!trackingMouse) {   // ask for one WM_MOUSELEAVE when the mouse leaves
            TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, window, 0 };
            TrackMouseEvent(&track);
            trackingMouse = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        trackingMouse = false;
        if (hoverButton != -1) {
            hoverButton = -1;
            InvalidateRect(window, NULL, FALSE);
        }
        return 0;

    case WM_LBUTTONDOWN: {
        POINT point;
        point.x = (short)LOWORD(lParam);
        point.y = (short)HIWORD(lParam);
        int index = buttonAt(point);
        if (index >= 0) runTaskFromButton(window, BUTTONS[index].task);
        return 0;
    }

    case WM_CTLCOLOREDIT: {
        // The light background of the results panel.
        HDC dc = (HDC)wParam;
        SetBkColor(dc, COLOUR_PANEL);
        SetTextColor(dc, COLOUR_TEXT);
        return (LRESULT)panelBrush;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}


// ------------------------------------------------------------
//  The program entry point
// ------------------------------------------------------------
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    srand((unsigned int)time(0));       // same seed rule as the console program
    DeliveryManager orders;
    manager = &orders;

    const wchar_t* className = L"RestaurantOrdersWindow";

    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    // 32512 is IDC_ARROW, the standard arrow. Written out because in a
    // non-Unicode build IDC_ARROW is the narrow version of the name.
    windowClass.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    windowClass.lpszClassName = className;
    if (!RegisterClassW(&windowClass)) return 1;

    // Fixed size on purpose: the layout never has to be recalculated.
    std::wstring title = wide("أم العيال لاكل الأبطال");
    HWND window = CreateWindowExW(0, className, title.c_str(),
                                  WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 1080, 710,
                                  NULL, NULL, instance, NULL);
    if (!window) return 1;

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}
