#include <ncurses.h>
#include <stdlib.h>
#include <time.h>
#include <iostream>
#include <memory>
#include <vector>
#include <random>
#include <algorithm>

#define FPS 20
#define UWAIT_TIME (1000000 / FPS)
#define MWAIT_TIME (1000 / FPS)
#define TIME_CONST 2000000.0
#define DT (UWAIT_TIME / TIME_CONST)

#define BASE_FALL_SPEED 1.0

/*
  0 1 2 3
0 X X X X
1 X X X X
2 X X X X
3 X X X X
*/

struct Vec2 {
    int x;
    int y;
};

class Piece {
public:
    Vec2 pos;
    Vec2 pieceBlocks[4];

    explicit Piece(const Vec2 pB[4]) {
        pos.x = 4;
        pos.y = 0;
        for (int i = 0; i < 4; ++i)
            pieceBlocks[i] = pB[i];
    }
    virtual ~Piece() = default;

    void Move(int dx, int dy) {
        pos.x += dx;
        pos.y += dy;
        // pos.y = std::min(19, std::max(0, pos.y + dy));
        // pos.x = std::min(9, std::max(0, pos.x + dx));
    }

    int LeftMostCell() {
        int l = 4;
        for (int i = 0; i < 4; ++i)
            l = std::min(pieceBlocks[i].x, l);
        return l;
    }

    int RightMostCell() {
        int r = 0;
        for (int i = 0; i < 4; ++i)
            r = std::max(pieceBlocks[i].x, r);
        return r;
    }

    int UpMostCell() {
        int u = 4;
        for (int i = 0; i < 4; ++i)
            u = std::min(pieceBlocks[i].y, u);
        return u;
    }

    int DownMostCell() {
        int d = 0;
        for (int i = 0; i < 4; ++i)
            d = std::max(pieceBlocks[i].y, d);

        return d;
    }

    virtual void RotateClockwise() { return; };
    virtual void RotateCounterClockwise() { return; };
};

class LongPiece : public Piece {
using Piece::Piece;
public:
    void RotateClockwise() override {
        for (int i = 0; i < 4; ++i) {
            int y = pieceBlocks[i].y;
            int x = pieceBlocks[i].x;

            pieceBlocks[i].y = x;
            pieceBlocks[i].x = (-((y << 1) - 3) + 3) >> 1;
        }
    }

    void RotateCounterClockwise() override {
        for (int i = 0; i < 4; ++i) {
            int y = pieceBlocks[i].y;
            int x = pieceBlocks[i].x;

            pieceBlocks[i].y = (-((x << 1) - 3) + 3) >> 1;
            pieceBlocks[i].x = y;
        }
    }
};

/*
no rotations
*/
class SquarePiece : public Piece {
using Piece::Piece;
};

/*
  0 1 2
0 X X X
1 X X X
2 X X X
*/

class RegularPiece : public Piece {
using Piece::Piece;
public:
    void RotateClockwise() override {
        for (int i = 0; i < 4; ++i) {
            int y = pieceBlocks[i].y;
            int x = pieceBlocks[i].x;

            pieceBlocks[i].y = x;
            pieceBlocks[i].x = -(y - 1) + 1;
        }
    }

    void RotateCounterClockwise() override {
        for (int i = 0; i < 4; ++i) {
            int y = pieceBlocks[i].y;
            int x = pieceBlocks[i].x;

            pieceBlocks[i].y = -(x - 1) + 1;
            pieceBlocks[i].x = y;
        }
    }
};


class Game {
private:
    int _myTime;
    int _screenH;
    int _screenW;
    static const int _gameH = 20;
    static const int _gameW = 10;

    int _screen[_gameH][_gameW] = {{0}};
    int _score;

    const Vec2 _piecesBlocks[7][4] = {
        {
            {1, 0}, {1, 1}, {1, 2}, {1, 3}
        },
        {
            {0, 1}, {0, 2},
            {1, 1}, {1, 2}
        },
        {
            {0, 0},
            {1, 0}, {1, 1}, {1, 2}
        },
        {
                            {0, 2},
            {1, 0}, {1, 1}, {1, 2}
        },
        {
                    {0, 1}, {0, 2},
            {1, 0}, {1, 1}
        },
        {
                    {0, 1},
            {1, 0}, {1, 1}, {1, 2}
        },
        {
            {0, 0}, {0, 1},
                    {1, 1}, {1, 2}
        }
    };

    std::shared_ptr<Piece> _nextPiece;
    std::shared_ptr<Piece> _activePiece;

    static std::mt19937& Generator() {
        static std::mt19937 gen(std::random_device{}());
        return gen;
    }

    float GenerateRandomFloat(float min, float max) {
        std::uniform_real_distribution<float> dis(min, max);
        return dis(Generator());
    }

    int GenerateRandomInt(int min, int max) {
        std::uniform_int_distribution<int> dis(min, max);
        return dis(Generator());
    }

    std::shared_ptr<Piece> SpawnPiece() {
        int idx = GenerateRandomInt(0, 6);
        switch (idx)
        {
            case 0: return std::make_shared<LongPiece>(_piecesBlocks[0]);
            case 1: return std::make_shared<SquarePiece>(_piecesBlocks[1]);         
            default: return std::make_shared<RegularPiece>(_piecesBlocks[idx]);
        }
    }

public:
    Game() {
        initscr();
        keypad(stdscr, true);
        timeout(MWAIT_TIME);
        getmaxyx(stdscr, _screenH, _screenW);

        _score = 0;
        _myTime = 0;

        _activePiece = SpawnPiece();
        _nextPiece = SpawnPiece();
    }

    void EndGame() {
        endwin();
    }

    void PlayGame() {
        bool running = true;
        while (running) {
            ++_myTime;

            int ch = getch();
            if (ch != ERR) {
                switch (ch)
                {
                case 27:
                    running = false;
                    break;
                case 'q':
                case 'Q':
                    TryRotate(false);
                    break;
                case 'e':
                case 'E':
                    TryRotate(true);
                    break;
                case 'd':
                case 'D':
                    TryMove(1, 0);
                    break;
                case 'a':
                case 'A':
                    TryMove(-1, 0);
                    break;
                case 's':
                case 'S':
                    if (CanMove(0, 1)) {
                        _activePiece->Move(0, 1);
                    }
                    else {
                        AddPieceToMass();
                        ClearLines();
                        if (IsGameOver()) {
                            running = false;
                        }
                        _activePiece = _nextPiece;
                        _nextPiece = SpawnPiece();
                    }
                    break;
                default:
                    break;
                }
            }
            ClearActivePiece();
            clear();
            if (_myTime % 10 == 0) {
                if (CanMove(0, 1))
                    _activePiece->Move(0, 1);
                else {
                    AddPieceToMass();
                    ClearLines();
                    if (IsGameOver()) {
                            running = false;
                    }
                    _activePiece = _nextPiece;
                    _nextPiece = SpawnPiece();
                }
            }
            PrintScreen();
            refresh();
        }

        PrintGameOver();
        timeout(-1);
        getch();
    }

    bool IsGameOver() {
        for (int i = 0; i < _gameW; ++i) {
            if (_screen[0][i] == 2)
                return true;
        }

        return false;
    }
    int CalculateScore(int lines) {
        switch (lines)
        {
            case 1: return 40;
            case 2: return 100;
            case 3: return 300;
            case 4: return 1200;
            default: return 0;
        }
    }

    void AddPieceToMass() {
        Vec2 pos = _activePiece->pos; 

        for (int i = 0; i < 4; ++i) {
            int posX = pos.x + _activePiece->pieceBlocks[i].x;
            int posY = pos.y + _activePiece->pieceBlocks[i].y;

            if (posY >= 0 && posY < _gameH && posX >= 0 && posX < _gameW)
                _screen[posY][posX] = 2;
        }
    }

    bool CanMove(int dx, int dy) {
        Vec2 pos = _activePiece->pos;
        
        for (int i = 0; i < 4; ++i) {
            int posX = pos.x + _activePiece->pieceBlocks[i].x;
            int posY = pos.y + _activePiece->pieceBlocks[i].y;

            if (posX + dx >= _gameW || posX + dx < 0 || posY + dy >= _gameH) return false;
            if (posY + dy >= 0 && _screen[posY + dy][posX + dx] == 2) return false;
        }

        return true;
    }

    void TryRotate(bool isClockwise) {
        Vec2 savedBlocks[4];
        for (int i = 0; i < 4; ++i)
            savedBlocks[i] = _activePiece->pieceBlocks[i];
        
        if (isClockwise) _activePiece->RotateClockwise();
        else _activePiece->RotateCounterClockwise();

        Vec2 kicks[] = {{0, 0}, {1, 0}, {-1, 0}, {2, 0}, {-2, 0}, {0, -1}, {0, -2}, {-1, -1}, {1, -1}};
        for (const Vec2& kick : kicks) {
            if (CanMove(kick.x, kick.y)) {
               _activePiece->Move(kick.x, kick.y);
               return;
            }
        }

        for (int i = 0; i < 4; ++i)
            _activePiece->pieceBlocks[i] = savedBlocks[i];
    }

    void TryMove(int dx, int dy) {
        if (CanMove(dx, dy))
            _activePiece->Move(dx, dy);
    } 

    void ClearLines() {
        int shifts[_gameH] = {0};

        int linesCount = 0;

        for (int i = 0; i < _gameH; ++i) {
            int cnt;
            for (cnt = 0; cnt < _gameW; ++cnt) {
                if (_screen[i][cnt] != 2)
                    break;
            }
            if (cnt == _gameW) {
                ++linesCount;
                _screen[i][0] = 3; // 3 - to delete
                for (int k = 0; k < i; ++k)
                    ++shifts[k];
            }
        }

        for (int i = 0; i < _gameH; ++i) {
            if (_screen[i][0] == 3) {
                for (int j = 1; j < _gameW; ++j)
                    _screen[i][j] = 0;
            }
        }

        for (int i = _gameH - 1; i > -1; --i) {
            if (_screen[i][0] == 3) {
                _screen[i][0] = 0;
                continue;
            }

            std::swap_ranges(_screen[i], _screen[i] + _gameW, _screen[i] + shifts[i] * _gameW);
        }

        _score += CalculateScore(linesCount);
    }

    void ClearActivePiece() {
        for (int i = 0; i < _gameH; ++i) {
            for (int j = 0; j < _gameW; ++j) {
                if (_screen[i][j] == 1)
                    _screen[i][j] = 0;
            }
        }
    }


    void PrintCell(int row, int col) {
        move(row, col + 1);
        printw("O");
    }

    void PrintGameOver() {
        clear();
        move(_screenH / 2, _screenW / 2);
        printw("Game Over!");
        move(_screenH / 2 + 1, _screenW / 2);
        printw("Score: %d", _score);
        refresh();
    }

    void PrintBorders() {
        for (int i = 0; i < _gameH; ++i) {
            move(i, 0);
            printw("[");
            move(i, _gameW+1);
            printw("]");
        }
    }

    void PrintNextPiece() {
        move(0, _gameW + 3);
        printw("Next piece:\n");

        int shftX = _gameW + 3;
        int shftY = 1;
        move(1, _gameW + 3);
        for (const Vec2& pos : _nextPiece->pieceBlocks)
            PrintCell(pos.y + shftY, pos.x + shftX);
    }

    void PrintScore() {
        move(6, _gameW + 3);
        printw("Score: %d", _score);
    }

    void PrintScreen() {
        PrintNextPiece();
        PrintBorders();
        PrintScore();

        Vec2 pos = _activePiece->pos; 

        for (int i = 0; i < 4; ++i) {
            int posX = pos.x + _activePiece->pieceBlocks[i].x;
            int posY = pos.y + _activePiece->pieceBlocks[i].y;

            if (posY >= 0 && posY < _gameH && posX >= 0 && posX < _gameW)
                _screen[posY][posX] = 1;
        }

        for (int i = 0; i < _gameH; ++i) {
            for (int j = 0; j < _gameW; ++j) {
                if (_screen[i][j] > 0) {
                    PrintCell(i, j);
                }
            }
        }
    }
};


int main(void) {
    Game g;
    g.PlayGame();
    g.EndGame();

    return 0;
}
