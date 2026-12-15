#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "BoardGame_Framework.h"
#include "Numerical_Game.h"
#include "Memory_Game.h"
#include "FiveByFive_Game.h"
#include "Word_Game.h"
#include "Misere_game.h"
#include "Diamond_game.h"
#include "Obstacles_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "FourInARow_Game.h"

namespace {

constexpr int MAX_GRID = 7;

enum GameId {
    GAME_NUMERICAL = 1,
    GAME_MEMORY = 2,
    GAME_FIVE_BY_FIVE = 3,
    GAME_WORD = 4,
    GAME_MISERE = 5,
    GAME_DIAMOND = 6,
    GAME_OBSTACLES = 7,
    GAME_FOUR_BY_FOUR = 8,
    GAME_PYRAMID = 9,
    GAME_SUS = 10,
    GAME_FOUR_IN_A_ROW = 11
};

// Control IDs
constexpr int ID_MODE_AI = 20;
constexpr int ID_MODE_2P = 21;
constexpr int ID_LETTER_EDIT = 30;
constexpr int ID_SUS_S = 31;
constexpr int ID_SUS_U = 32;
constexpr int ID_NUM_BASE = 40;   // 41..49 for numbers 1..9
constexpr int ID_CELL_BASE = 100; // 100..148 for 7x7 grid

HWND g_cells[MAX_GRID][MAX_GRID];
HWND g_numBtns[10];
HWND g_susBtnS, g_susBtnU;
HWND g_letterEdit, g_helperLabel;
HWND g_statusText, g_gameTitleText;
HFONT g_cellFont, g_uiFont, g_titleFont;

int g_currentGameId = GAME_MISERE;
bool g_vsAI = true;

std::unique_ptr<bgf::GameEngine<char>> g_charEngine;
std::unique_ptr<bgf::GameEngine<int>> g_intEngine;

// Extra state for multi-step games
int g_selectedNumber = 1;
char g_susChoice = 'S';
std::optional<std::pair<int, int>> g_selectedOrigin = std::nullopt;

const char* GetGameName(int id) {
    switch (id) {
        case GAME_NUMERICAL:     return "1. Numerical Tic-Tac-Toe (#9)";
        case GAME_MEMORY:        return "2. Memory Tic-Tac-Toe (#13)";
        case GAME_FIVE_BY_FIVE:  return "3. 5x5 Tic-Tac-Toe (#3)";
        case GAME_WORD:          return "4. Word Tic-Tac-Toe (#4)";
        case GAME_MISERE:        return "5. Misere Tic-Tac-Toe (#5)";
        case GAME_DIAMOND:       return "6. Diamond Tic-Tac-Toe (#6)";
        case GAME_OBSTACLES:     return "7. Obstacles Tic-Tac-Toe (#10)";
        case GAME_FOUR_BY_FOUR:  return "8. 4x4 Moving Tic-Tac-Toe (#7)";
        case GAME_PYRAMID:       return "9. Pyramid Tic-Tac-Toe (#8)";
        case GAME_SUS:           return "10. SUS Tic-Tac-Toe (#1)";
        case GAME_FOUR_IN_A_ROW: return "11. Four-in-a-Row (#2)";
        default:                 return "FCAI Board Games";
    }
}

void UpdateHelperControlsVisibility() {
    bool isNum = (g_currentGameId == GAME_NUMERICAL);
    bool isWord = (g_currentGameId == GAME_WORD);
    bool isSus = (g_currentGameId == GAME_SUS);
    bool is4x4 = (g_currentGameId == GAME_FOUR_BY_FOUR);

    for (int n = 1; n <= 9; ++n) {
        ShowWindow(g_numBtns[n], isNum ? SW_SHOW : SW_HIDE);
    }
    ShowWindow(g_letterEdit, isWord ? SW_SHOW : SW_HIDE);
    ShowWindow(g_susBtnS, isSus ? SW_SHOW : SW_HIDE);
    ShowWindow(g_susBtnU, isSus ? SW_SHOW : SW_HIDE);

    if (isNum) {
        ShowWindow(g_helperLabel, SW_SHOW);
        std::string msg = "Selected Number: " + std::to_string(g_selectedNumber) + " (P1: Odd, P2: Even)";
        SetWindowTextA(g_helperLabel, msg.c_str());
    } else if (isWord) {
        ShowWindow(g_helperLabel, SW_SHOW);
        SetWindowTextA(g_helperLabel, "Type Letter (A-Z) then click cell:");
    } else if (isSus) {
        ShowWindow(g_helperLabel, SW_SHOW);
        std::string msg = std::string("Selected Letter: ") + g_susChoice + " (click S or U)";
        SetWindowTextA(g_helperLabel, msg.c_str());
    } else if (is4x4) {
        ShowWindow(g_helperLabel, SW_SHOW);
        if (g_selectedOrigin) {
            std::string msg = "Piece (" + std::to_string(g_selectedOrigin->first) + "," +
                              std::to_string(g_selectedOrigin->second) + ") selected -> Click destination";
            SetWindowTextA(g_helperLabel, msg.c_str());
        } else {
            SetWindowTextA(g_helperLabel, "Step 1: Click your piece | Step 2: Click destination");
        }
    } else {
        ShowWindow(g_helperLabel, SW_HIDE);
    }
}

void UpdateScreen(HWND hwnd) {
    SetWindowTextA(g_gameTitleText, GetGameName(g_currentGameId));
    UpdateHelperControlsVisibility();

    int rows = 0, cols = 0;
    bool isOver = false;
    std::string statusMsg;

    if (g_currentGameId == GAME_NUMERICAL && g_intEngine) {
        const auto mat = g_intEngine->get_board().get_display_matrix();
        rows = static_cast<int>(mat.size());
        cols = rows > 0 ? static_cast<int>(mat[0].size()) : 0;
        isOver = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        int cellSize = 110;
        int startX = 270, startY = 125;

        for (int r = 0; r < MAX_GRID; ++r) {
            for (int c = 0; c < MAX_GRID; ++c) {
                if (r < rows && c < cols) {
                    int val = mat[r][c];
                    std::string txt = (val == 0) ? " " : std::to_string(val);
                    SetWindowTextA(g_cells[r][c], txt.c_str());
                    MoveWindow(g_cells[r][c], startX + c * (cellSize + 6), startY + r * (cellSize + 6),
                               cellSize, cellSize, TRUE);
                    ShowWindow(g_cells[r][c], SW_SHOW);
                    EnableWindow(g_cells[r][c], !isOver);
                } else {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        if (isOver) {
            statusMsg = g_intEngine->get_status_message();
        } else {
            int turnId = g_intEngine->get_current_player().get_symbol();
            statusMsg = "Turn: " + g_intEngine->get_current_player().get_name() +
                        (turnId == 1 ? " (Odd: 1,3,5,7,9)" : " (Even: 2,4,6,8)");
        }
    } else if (g_charEngine) {
        const auto mat = g_charEngine->get_board().get_display_matrix();
        rows = static_cast<int>(mat.size());
        cols = rows > 0 ? static_cast<int>(mat[0].size()) : 0;
        isOver = (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS);

        int maxDim = std::max(rows, cols);
        int cellSize = (maxDim <= 3) ? 115 : (maxDim <= 5 ? 78 : 58);
        int startX = 270, startY = 125;

        for (int r = 0; r < MAX_GRID; ++r) {
            for (int c = 0; c < MAX_GRID; ++c) {
                if (r < rows && c < cols) {
                    char ch = mat[r][c];
                    bool isBlocked = (ch == '#' || ch == '\0');
                    if (isBlocked && (g_currentGameId == GAME_DIAMOND || g_currentGameId == GAME_PYRAMID)) {
                        ShowWindow(g_cells[r][c], SW_HIDE);
                    } else {
                        char label[2] = { (ch == '\0' ? ' ' : ch), '\0' };
                        SetWindowTextA(g_cells[r][c], label);
                        MoveWindow(g_cells[r][c], startX + c * (cellSize + 5), startY + r * (cellSize + 5),
                                   cellSize, cellSize, TRUE);
                        ShowWindow(g_cells[r][c], SW_SHOW);
                        EnableWindow(g_cells[r][c], !isOver && !isBlocked);
                    }
                } else {
                    ShowWindow(g_cells[r][c], SW_HIDE);
                }
            }
        }

        if (isOver) {
            statusMsg = g_charEngine->get_status_message();
        } else {
            statusMsg = "Turn: " + g_charEngine->get_current_player().get_name() +
                        " (" + std::string(1, g_charEngine->get_current_player().get_symbol()) + ")";
        }
    }

    SetWindowTextA(g_statusText, statusMsg.c_str());
    if (isOver) {
        MessageBoxA(hwnd, statusMsg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
}

void StartSelectedGame(HWND hwnd) {
    g_charEngine.reset();
    g_intEngine.reset();
    g_selectedOrigin = std::nullopt;
    g_selectedNumber = 1;
    g_susChoice = 'S';

    if (g_currentGameId == GAME_NUMERICAL) {
        auto board = std::make_shared<NumericalBoard>();
        auto p1 = std::make_shared<bgf::Player<int>>("Player 1 (Odd)", 1, bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<int>> p2 = g_vsAI
            ? std::make_shared<bgf::RandomPlayer<int>>("AI (Even)", 2)
            : std::make_shared<bgf::Player<int>>("Player 2 (Even)", 2, bgf::PlayerType::HUMAN);
        g_intEngine = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
        UpdateScreen(hwnd);
        return;
    }

    std::shared_ptr<bgf::Board<char>> board;
    char s1 = 'X', s2 = 'O';
    if (g_currentGameId == GAME_SUS) {
        s1 = 'S';
        s2 = 'U';
    }

    switch (g_currentGameId) {
        case GAME_MEMORY:        board = std::make_shared<MemoryBoard>(); break;
        case GAME_FIVE_BY_FIVE:  board = std::make_shared<FiveByFiveBoard>(); break;
        case GAME_WORD:          board = std::make_shared<WordBoard>("dic.txt"); break;
        case GAME_MISERE:        board = std::make_shared<MisereBoard>(); break;
        case GAME_DIAMOND:       board = std::make_shared<DiamondBoard>(); break;
        case GAME_OBSTACLES:     board = std::make_shared<ObstaclesBoard>(); break;
        case GAME_FOUR_BY_FOUR:  board = std::make_shared<FourByFour>(); break;
        case GAME_PYRAMID:       board = std::make_shared<PyramidBoard>(); break;
        case GAME_SUS:           board = std::make_shared<SUSBoard>(); break;
        case GAME_FOUR_IN_A_ROW: board = std::make_shared<FourInARowBoard>(); break;
        default:                 board = std::make_shared<MisereBoard>(); break;
    }

    auto p1 = std::make_shared<bgf::Player<char>>("Player 1", s1, bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<char>> p2;

    if (!g_vsAI) {
        p2 = std::make_shared<bgf::Player<char>>("Player 2", s2, bgf::PlayerType::HUMAN);
    } else if (g_currentGameId == GAME_MISERE) {
        p2 = std::make_shared<MisereAIPlayer>("AI", s2);
    } else if (g_currentGameId == GAME_DIAMOND) {
        p2 = std::make_shared<DiamondAIPlayer>("AI", s2);
    } else if (g_currentGameId == GAME_FIVE_BY_FIVE) {
        p2 = std::make_shared<FiveByFiveSmartAI>("AI", s2, static_cast<FiveByFiveBoard*>(board.get()));
    } else if (g_currentGameId == GAME_WORD) {
        p2 = std::make_shared<WordSmartAI>("AI", s2, static_cast<WordBoard*>(board.get()));
    } else if (g_currentGameId == GAME_OBSTACLES) {
        p2 = std::make_shared<ObstaclesSmartAI>("AI", s2, static_cast<ObstaclesBoard*>(board.get()));
    } else {
        p2 = std::make_shared<bgf::RandomPlayer<char>>("AI", s2);
    }

    g_charEngine = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

void HandleCellClick(HWND hwnd, int row, int col) {
    if (g_currentGameId == GAME_NUMERICAL && g_intEngine) {
        if (g_intEngine->submit_move(bgf::Move<int>(row, col, g_selectedNumber))) {
            g_intEngine->step_ai();
            if (g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                int turnSym = g_intEngine->get_current_player().get_symbol();
                g_selectedNumber = (turnSym == 1) ? 1 : 2;
            }
            UpdateScreen(hwnd);
        }
        return;
    }

    if (!g_charEngine) return;
    char activeSym = g_charEngine->get_current_player().get_symbol();

    if (g_currentGameId == GAME_FOUR_BY_FOUR) {
        const auto& mat = g_charEngine->get_board().get_board_matrix();
        if (row < static_cast<int>(mat.size()) && col < static_cast<int>(mat[0].size()) &&
            mat[row][col] == activeSym) {
            g_selectedOrigin = std::make_pair(row, col);
            UpdateHelperControlsVisibility();
            return;
        }
        if (g_selectedOrigin) {
            bgf::Move<char> mv(row, col, activeSym, g_selectedOrigin->first, g_selectedOrigin->second);
            if (g_charEngine->submit_move(mv)) {
                g_selectedOrigin = std::nullopt;
                g_charEngine->step_ai();
                UpdateScreen(hwnd);
            }
        }
        return;
    }

    if (g_currentGameId == GAME_WORD) {
        char buf[8] = {};
        GetWindowTextA(g_letterEdit, buf, sizeof(buf));
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(buf[0])));
        if (!std::isalpha(static_cast<unsigned char>(letter))) {
            MessageBoxA(hwnd, "Please type a valid letter (A-Z) in the input box first.", "Invalid Letter", MB_OK);
            return;
        }
        if (g_charEngine->submit_move(bgf::Move<char>(row, col, letter))) {
            g_charEngine->step_ai();
            UpdateScreen(hwnd);
        }
        return;
    }

    if (g_currentGameId == GAME_SUS) {
        if (g_charEngine->submit_move(bgf::Move<char>(row, col, g_susChoice)) ||
            g_charEngine->submit_move(bgf::Move<char>(row, col, activeSym))) {
            g_charEngine->step_ai();
            if (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                g_susChoice = g_charEngine->get_current_player().get_symbol();
            }
            UpdateScreen(hwnd);
        }
        return;
    }

    if (g_currentGameId == GAME_FOUR_IN_A_ROW) {
        const auto& mat = g_charEngine->get_board().get_board_matrix();
        int targetRow = row;
        for (int r = static_cast<int>(mat.size()) - 1; r >= 0; --r) {
            if (mat[r][col] == ' ') {
                targetRow = r;
                break;
            }
        }
        if (g_charEngine->submit_move(bgf::Move<char>(targetRow, col, activeSym))) {
            g_charEngine->step_ai();
            UpdateScreen(hwnd);
        }
        return;
    }

    // Standard placement games (Misere, Diamond, Memory, 5x5, Obstacles, Pyramid)
    if (g_charEngine->submit_move(bgf::Move<char>(row, col, activeSym))) {
        g_charEngine->step_ai();
        UpdateScreen(hwnd);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_uiFont = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_titleFont = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_cellFont = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // Left Sidebar: Game Selector Buttons (IDs 1..11)
        const char* menuLabels[11] = {
            "1. Numerical (#9)",
            "2. Memory (#13)",
            "3. 5x5 Tic-Tac-Toe",
            "4. Word Tic-Tac-Toe",
            "5. Misere Tic-Tac-Toe",
            "6. Diamond Tic-Tac-Toe",
            "7. Obstacles (#10)",
            "8. 4x4 Moving",
            "9. Pyramid",
            "10. SUS",
            "11. Four-in-a-Row"
        };

        for (int i = 0; i < 11; ++i) {
            HWND btn = CreateWindowA("BUTTON", menuLabels[i], WS_VISIBLE | WS_CHILD,
                15, 15 + i * 38, 225, 33, hwnd, (HMENU)(INT_PTR)(i + 1), nullptr, nullptr);
            SendMessageA(btn, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        }

        // Mode Buttons
        HWND btnAI = CreateWindowA("BUTTON", "Mode: vs AI", WS_VISIBLE | WS_CHILD,
            15, 450, 225, 35, hwnd, (HMENU)ID_MODE_AI, nullptr, nullptr);
        HWND btn2P = CreateWindowA("BUTTON", "Mode: 2 Players", WS_VISIBLE | WS_CHILD,
            15, 492, 225, 35, hwnd, (HMENU)ID_MODE_2P, nullptr, nullptr);
        SendMessageA(btnAI, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(btn2P, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // Top Header & Status
        g_gameTitleText = CreateWindowA("STATIC", "FCAI Board Games", WS_VISIBLE | WS_CHILD,
            270, 15, 480, 30, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_gameTitleText, WM_SETFONT, (WPARAM)g_titleFont, TRUE);

        g_statusText = CreateWindowA("STATIC", "Turn: Player 1", WS_VISIBLE | WS_CHILD,
            270, 48, 480, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_helperLabel = CreateWindowA("STATIC", "", WS_CHILD,
            270, 74, 340, 22, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_helperLabel, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // Word Letter Input Box
        g_letterEdit = CreateWindowA("EDIT", "A", WS_CHILD | WS_BORDER | ES_CENTER | ES_UPPERCASE,
            530, 72, 45, 25, hwnd, (HMENU)ID_LETTER_EDIT, nullptr, nullptr);
        SendMessageA(g_letterEdit, EM_SETLIMITTEXT, 1, 0);
        SendMessageA(g_letterEdit, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // SUS S/U Toggle Buttons
        g_susBtnS = CreateWindowA("BUTTON", "S", WS_CHILD,
            520, 70, 40, 28, hwnd, (HMENU)ID_SUS_S, nullptr, nullptr);
        g_susBtnU = CreateWindowA("BUTTON", "U", WS_CHILD,
            565, 70, 40, 28, hwnd, (HMENU)ID_SUS_U, nullptr, nullptr);
        SendMessageA(g_susBtnS, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_susBtnU, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        // Numerical 1..9 Selector Buttons
        for (int n = 1; n <= 9; ++n) {
            std::string numStr = std::to_string(n);
            g_numBtns[n] = CreateWindowA("BUTTON", numStr.c_str(), WS_CHILD,
                270 + (n - 1) * 42, 96, 38, 25, hwnd, (HMENU)(INT_PTR)(ID_NUM_BASE + n), nullptr, nullptr);
            SendMessageA(g_numBtns[n], WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        }

        // 7x7 Pool of Board Cells
        for (int r = 0; r < MAX_GRID; ++r) {
            for (int c = 0; c < MAX_GRID; ++c) {
                int id = ID_CELL_BASE + (r * MAX_GRID + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD,
                    270 + c * 62, 125 + r * 62, 58, 58, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_cellFont, TRUE);
            }
        }

        StartSelectedGame(hwnd);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id >= 1 && id <= 11) {
            g_currentGameId = id;
            StartSelectedGame(hwnd);
        } else if (id == ID_MODE_AI) {
            g_vsAI = true;
            StartSelectedGame(hwnd);
        } else if (id == ID_MODE_2P) {
            g_vsAI = false;
            StartSelectedGame(hwnd);
        } else if (id == ID_SUS_S) {
            g_susChoice = 'S';
            UpdateHelperControlsVisibility();
        } else if (id == ID_SUS_U) {
            g_susChoice = 'U';
            UpdateHelperControlsVisibility();
        } else if (id >= ID_NUM_BASE + 1 && id <= ID_NUM_BASE + 9) {
            g_selectedNumber = id - ID_NUM_BASE;
            UpdateHelperControlsVisibility();
        } else if (id >= ID_CELL_BASE && id < ID_CELL_BASE + MAX_GRID * MAX_GRID) {
            int offset = id - ID_CELL_BASE;
            HandleCellClick(hwnd, offset / MAX_GRID, offset % MAX_GRID);
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FCAIBoardGamesWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FCAIBoardGamesWindow", "FCAI Board Games Suite (GUI)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 780, 610,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}