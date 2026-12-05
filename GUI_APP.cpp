#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>

// ملفات الفريمورك والألعاب الحالية
#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "Misere_Tic_Tac_Toe.h"
#include "Infinity_Tic_Tac_Toe.h"

// معرفات عناصر الواجهة والمؤقتات
constexpr int ID_GAME_COMBO    = 10;
constexpr int ID_MODE_COMBO    = 11;
constexpr int ID_START_BTN     = 12;
constexpr int ID_CELL_BASE     = 100;
constexpr UINT_PTR TIMER_WIN_GLOW = 2001;

// =========================================================
// [بلوك الألوان] عدّل قيم RGB حسب ذوقك
// =========================================================
constexpr COLORREF COL_BG_MAIN      = RGB(24, 24, 37);     // خلفية النافذة الرئيسية
constexpr COLORREF COL_CELL_BG      = RGB(38, 38, 56);     // خلفية مربعات الشبكة
constexpr COLORREF COL_CELL_BORDER  = RGB(90, 93, 120);    // حدود مربعات الشبكة

constexpr COLORREF COL_BTN_BG       = RGB(45, 22, 75);     // بنفسجي غامق للأزرار والقوائم
constexpr COLORREF COL_BTN_PRESSED  = RGB(68, 35, 110);    // بنفسجي أفتح عند الضغط
constexpr COLORREF COL_BTN_BORDER   = RGB(135, 80, 210);   // إطار بنفسجي

constexpr COLORREF COL_ORANGE_TEXT  = RGB(255, 140, 0);    // لون الكتابة الأساسي (أورانج)
constexpr COLORREF COL_GOLD_BRIGHT  = RGB(255, 215, 0);    // ذهبي ساطع لـ X و O واللمعان
constexpr COLORREF COL_GOLD_WARM    = RGB(255, 175, 20);   // ذهبي دافئ
constexpr COLORREF COL_TEXT_STATUS  = RGB(245, 245, 250);  // لون خط الحالة العادي

constexpr COLORREF COL_WIN_BG_A     = RGB(62, 24, 96);     // خلفية النبض 1 لرسالة الفوز
constexpr COLORREF COL_WIN_BG_B     = RGB(110, 38, 145);   // خلفية النبض 2 لرسالة الفوز
// =========================================================

HWND g_gameCombo      = nullptr;
HWND g_modeCombo      = nullptr;
HWND g_startBtn       = nullptr;
HWND g_statusText     = nullptr;

HFONT g_uiFont        = nullptr;
HFONT g_cellFont      = nullptr;
HFONT g_winStatusFont = nullptr;

HBRUSH g_bgBrush         = nullptr;
HBRUSH g_cellBrush       = nullptr;
HBRUSH g_borderBrush     = nullptr;
HBRUSH g_btnBrush        = nullptr;
HBRUSH g_btnPressedBrush = nullptr;
HBRUSH g_btnBorderBrush  = nullptr;
HBRUSH g_winBrushA       = nullptr;
HBRUSH g_winBrushB       = nullptr;

bool g_isWinState = false;
bool g_glowPhase  = false;

std::vector<std::vector<HWND>> g_cells;
std::unique_ptr<bgf::GameEngine<char>> g_game;

void StopWinAnimation(HWND hwnd) {
    KillTimer(hwnd, TIMER_WIN_GLOW);
    g_isWinState = false;
    g_glowPhase = false;
    if (g_statusText && g_uiFont) {
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        InvalidateRect(g_statusText, nullptr, TRUE);
    }
}

void StartWinAnimation(HWND hwnd, const std::string& winMsg) {
    g_isWinState = true;
    g_glowPhase = true;
    if (g_winStatusFont) {
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_winStatusFont, TRUE);
    }
    std::string styledMsg = ">>>  " + winMsg + "  <<<";
    SetWindowTextA(g_statusText, styledMsg.c_str());
    InvalidateRect(g_statusText, nullptr, TRUE);
    SetTimer(hwnd, TIMER_WIN_GLOW, 280, nullptr);
}

void ClearGrid() {
    for (auto& row : g_cells) {
        for (HWND btn : row) {
            if (btn) DestroyWindow(btn);
        }
    }
    g_cells.clear();
}

void BuildGrid(HWND hwnd, int rows, int cols) {
    ClearGrid();
    g_cells.assign(rows, std::vector<HWND>(cols, nullptr));

    int cellSize = (rows <= 3 && cols <= 3) ? 100 : 65;
    int gap = 6;
    int startX = 20;
    int startY = 132;

    int fontSize = (cellSize >= 90) ? 48 : 30;
    if (g_cellFont) DeleteObject(g_cellFont);
    g_cellFont = CreateFontA(
        fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
    );

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int id = ID_CELL_BASE + (r * cols + c);
            g_cells[r][c] = CreateWindowA(
                "BUTTON", " ",
                WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                startX + c * (cellSize + gap),
                startY + r * (cellSize + gap),
                cellSize, cellSize,
                hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr
            );
            SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_cellFont, TRUE);
        }
    }

    int gridWidth = cols * cellSize + (cols - 1) * gap;
    int gridHeight = rows * cellSize + (rows - 1) * gap;
    int winWidth = std::max(400, gridWidth + 55);
    int winHeight = startY + gridHeight + 65;

    SetWindowPos(hwnd, nullptr, 0, 0, winWidth, winHeight, SWP_NOMOVE | SWP_NOZORDER);
    SetWindowPos(g_statusText, nullptr, 20, 90, winWidth - 55, 32, SWP_NOZORDER);
}

void UpdateScreen(HWND hwnd) {
    if (!g_game) return;

    const auto& board = g_game->get_board();
    const auto matrix = board.get_display_matrix();
    int rows = board.get_rows();
    int cols = board.get_columns();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            char label[2] = { matrix[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
            InvalidateRect(g_cells[r][c], nullptr, TRUE);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        bool isWin = (g_game->get_status() == bgf::GameStatus::WIN);

        // إشعار الفوز يظهر وينوّر مباشرة في شريط الحالة بدون رسالة بيضاء توقف النبض
        if (isWin) {
            StartWinAnimation(hwnd, msg);
        } else {
            StopWinAnimation(hwnd);
            SetWindowTextA(g_statusText, msg.c_str());
        }
    } else {
        StopWinAnimation(hwnd);
        const auto& current = g_game->get_current_player();
        std::string turn = "Turn: " + current.get_name() + " (" + std::string(1, current.get_symbol()) + ")";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

void StartSelectedGame(HWND hwnd) {
    StopWinAnimation(hwnd);

    int gameIdx = (int)SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0);
    int modeIdx = (int)SendMessageA(g_modeCombo, CB_GETCURSEL, 0, 0);

    std::shared_ptr<bgf::Board<char>> board;
    std::shared_ptr<bgf::Player<char>> p1 =
        std::make_shared<bgf::Player<char>>("Player 1", 'X', bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;

    if (gameIdx == 0) {
        board = std::make_shared<XOBoard>();
    } else if (gameIdx == 1) {
        board = std::make_shared<MisereTicTacToeBoard>();
    } else {
        board = std::make_shared<InfinityTicTacToeBorad>();
    }

    if (modeIdx == 0) {
        p2 = std::make_shared<bgf::Player<char>>("Player 2", 'O', bgf::PlayerType::HUMAN);
    } else if (modeIdx == 1) {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("Random Bot", 'O');
    } else {
        if (gameIdx == 0) {
            p2 = std::make_shared<XOMinimaxPlayer>("Smart AI", 'O');
        } else if (gameIdx == 1) {
            p2 = std::make_shared<MisereSmartAI>("Misere Smart AI", 'O');
        } else if (gameIdx == 2) {
            p2 = std::make_shared<InfinitySmartAI>("Infinity Smart AI", 'O');
        } else {
            p2 = std::make_shared<bgf::RandomPlayer<char>>("Bot (Random)", 'O');
        }
    }

    BuildGrid(hwnd, board->get_rows(), board->get_columns());
    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

// دالة مساعدة لرسم عناصر ComboBox بنفسجي غامق وكتابة أورانج/ذهبي
void DrawComboItem(LPDRAWITEMSTRUCT dis, HWND comboHwnd) {
    if (dis->itemID < 0) return;

    bool selected = (dis->itemState & ODS_SELECTED) != 0;
    FillRect(dis->hDC, &dis->rcItem, selected ? g_btnPressedBrush : g_btnBrush);

    char buf[128] = { 0 };
    SendMessageA(comboHwnd, CB_GETLBTEXT, dis->itemID, (LPARAM)buf);

    SetBkMode(dis->hDC, TRANSPARENT);
    // نفس لون الكتابة المنسق مع شريط الحالة/اللاعب
    SetTextColor(dis->hDC, selected ? COL_GOLD_BRIGHT : COL_ORANGE_TEXT);

    HFONT oldFont = (HFONT)SelectObject(dis->hDC, g_uiFont);
    RECT rcText = dis->rcItem;
    rcText.left += 8;
    DrawTextA(dis->hDC, buf, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dis->hDC, oldFont);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_bgBrush         = CreateSolidBrush(COL_BG_MAIN);
        g_cellBrush       = CreateSolidBrush(COL_CELL_BG);
        g_borderBrush     = CreateSolidBrush(COL_CELL_BORDER);
        g_btnBrush        = CreateSolidBrush(COL_BTN_BG);
        g_btnPressedBrush = CreateSolidBrush(COL_BTN_PRESSED);
        g_btnBorderBrush  = CreateSolidBrush(COL_BTN_BORDER);
        g_winBrushA       = CreateSolidBrush(COL_WIN_BG_A);
        g_winBrushB       = CreateSolidBrush(COL_WIN_BG_B);

        g_uiFont = CreateFontA(
            18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
        );

        g_winStatusFont = CreateFontA(
            21, 0, 0, 0, FW_EXTRABOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
        );

        // قائمة الألعاب برسم مخصص (بنفسجي غامق وكتابة مطابقة لشريط الحالة)
        g_gameCombo = CreateWindowA(
            "COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
            20, 15, 210, 200, hwnd, (HMENU)ID_GAME_COMBO, nullptr, nullptr
        );
        SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)"1. Classic X-O (3x3)");
        SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)"2. Misere Tic Tac Toe");
        SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)"3. Infinity Tic Tac Toe");
        SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);
        SendMessageA(g_gameCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // قائمة نمط اللعب برسم مخصص
        g_modeCombo = CreateWindowA(
            "COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS,
            240, 15, 135, 200, hwnd, (HMENU)ID_MODE_COMBO, nullptr, nullptr
        );
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"2 Players");
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"vs Random");
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0, (LPARAM)"vs Smart AI");
        SendMessageA(g_modeCombo, CB_SETCURSEL, 2, 0);
        SendMessageA(g_modeCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // زر Start بنفسجي غامق وكتابة أورانج
        g_startBtn = CreateWindowA(
            "BUTTON", "Start / Reset Game",
            WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
            20, 50, 355, 30, hwnd, (HMENU)ID_START_BTN, nullptr, nullptr
        );
        SendMessageA(g_startBtn, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // شريط الحالة / رسالة الفوز المضيئة
        g_statusText = CreateWindowA(
            "STATIC", "Select a game and press Start",
            WS_VISIBLE | WS_CHILD | SS_CENTER | SS_CENTERIMAGE,
            20, 90, 355, 32, hwnd, nullptr, nullptr, nullptr
        );
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        StartSelectedGame(hwnd);
        return 0;
    }

    if (msg == WM_MEASUREITEM) {
        LPMEASUREITEMSTRUCT mis = (LPMEASUREITEMSTRUCT)lParam;
        if (mis->CtlID == ID_GAME_COMBO || mis->CtlID == ID_MODE_COMBO) {
            mis->itemHeight = 24;
            return TRUE;
        }
    }

    if (msg == WM_TIMER && wParam == TIMER_WIN_GLOW) {
        if (g_isWinState && g_statusText) {
            g_glowPhase = !g_glowPhase;
            InvalidateRect(g_statusText, nullptr, TRUE);
        }
        return 0;
    }

    if (msg == WM_CTLCOLORSTATIC) {
        HDC hdcStatic = (HDC)wParam;
        if ((HWND)lParam == g_statusText && g_isWinState) {
            SetTextColor(hdcStatic, g_glowPhase ? COL_GOLD_BRIGHT : COL_ORANGE_TEXT);
            SetBkColor(hdcStatic, g_glowPhase ? COL_WIN_BG_B : COL_WIN_BG_A);
            return (INT_PTR)(g_glowPhase ? g_winBrushB : g_winBrushA);
        }
        SetTextColor(hdcStatic, COL_TEXT_STATUS);
        SetBkColor(hdcStatic, COL_BG_MAIN);
        return (INT_PTR)g_bgBrush;
    }

    if (msg == WM_CTLCOLORLISTBOX) {
        HDC hdcList = (HDC)wParam;
        SetTextColor(hdcList, COL_ORANGE_TEXT);
        SetBkColor(hdcList, COL_BTN_BG);
        return (INT_PTR)g_btnBrush;
    }

    if (msg == WM_DRAWITEM) {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;

        if (dis->CtlID == ID_GAME_COMBO) {
            DrawComboItem(dis, g_gameCombo);
            return TRUE;
        }

        if (dis->CtlID == ID_MODE_COMBO) {
            DrawComboItem(dis, g_modeCombo);
            return TRUE;
        }

        if (dis->CtlID == ID_START_BTN) {
            bool isPressed = (dis->itemState & ODS_SELECTED) != 0;
            FillRect(dis->hDC, &dis->rcItem, isPressed ? g_btnPressedBrush : g_btnBrush);
            FrameRect(dis->hDC, &dis->rcItem, g_btnBorderBrush);

            SetBkMode(dis->hDC, TRANSPARENT);
            SetTextColor(dis->hDC, COL_ORANGE_TEXT);

            HFONT oldFont = (HFONT)SelectObject(dis->hDC, g_uiFont);
            RECT rcText = dis->rcItem;
            DrawTextA(dis->hDC, "Start / Reset Game", -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(dis->hDC, oldFont);
            return TRUE;
        }

        if (dis->CtlID >= ID_CELL_BASE) {
            char text[4] = { 0 };
            GetWindowTextA(dis->hwndItem, text, sizeof(text));

            FillRect(dis->hDC, &dis->rcItem, g_cellBrush);
            FrameRect(dis->hDC, &dis->rcItem, g_borderBrush);

            SetBkMode(dis->hDC, TRANSPARENT);
            if (text[0] == 'X' || text[0] == 'O') {
                SetTextColor(dis->hDC, COL_GOLD_BRIGHT);
            } else {
                SetTextColor(dis->hDC, COL_GOLD_WARM);
            }

            HFONT oldFont = (HFONT)SelectObject(dis->hDC, g_cellFont);
            RECT rcText = dis->rcItem;
            DrawTextA(dis->hDC, text, -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(dis->hDC, oldFont);
            return TRUE;
        }
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_START_BTN ||
           ((id == ID_GAME_COMBO || id == ID_MODE_COMBO) && code == CBN_SELCHANGE)) {
            StartSelectedGame(hwnd);
            return 0;
        }

        if (id >= ID_CELL_BASE && g_game) {
            int cols = g_game->get_board().get_columns();
            int index = id - ID_CELL_BASE;
            int row = index / cols;
            int col = index % cols;

            char sym = g_game->get_current_player().get_symbol();
            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        KillTimer(hwnd, TIMER_WIN_GLOW);
        if (g_uiFont) DeleteObject(g_uiFont);
        if (g_cellFont) DeleteObject(g_cellFont);
        if (g_winStatusFont) DeleteObject(g_winStatusFont);
        if (g_bgBrush) DeleteObject(g_bgBrush);
        if (g_cellBrush) DeleteObject(g_cellBrush);
        if (g_borderBrush) DeleteObject(g_borderBrush);
        if (g_btnBrush) DeleteObject(g_btnBrush);
        if (g_btnPressedBrush) DeleteObject(g_btnPressedBrush);
        if (g_btnBorderBrush) DeleteObject(g_btnBorderBrush);
        if (g_winBrushA) DeleteObject(g_winBrushA);
        if (g_winBrushB) DeleteObject(g_winBrushB);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    HBRUSH mainBg = CreateSolidBrush(COL_BG_MAIN);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesGUI";
    wc.hbrBackground = mainBg;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "FCAIBoardGamesGUI", "FCAI Board Games Suite (GUI)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 410, 495,
        nullptr, nullptr, hInstance, nullptr
    );

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DeleteObject(mainBg);
    return 0;
}