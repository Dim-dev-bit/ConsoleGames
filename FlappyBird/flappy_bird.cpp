#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include <iostream>
#include <memory>
#include <map>
#include <random>
#include <algorithm>

#define FPS 30
#define UWAIT_TIME (1000000 / FPS)
#define TIME_CONST 2000000.0
#define DT (UWAIT_TIME / TIME_CONST)

#define HEIGHT 18
#define WIDTH 80
#define GAME_SPEED 0.5

#define COLUMN_INTERVAL 40

int Screen[HEIGHT][WIDTH] = {0};
#define G 9.81

class Bird;
std::shared_ptr<Bird> bird = std::make_shared<Bird>();

class BaseObject {
protected:
    int _id;
    float _t = 0;
public:
    int GetId() { return _id; }
    void SetId(int id) { _id = id; }
    void SetTime(float t) { _t = t; }
    void TimeStep() { _t += DT; }
    virtual void Move() = 0; 
    virtual void ShowObject() = 0;
    virtual bool IsOffScreen() { return false; }

    void Update() {
        TimeStep();
        Move();
        ShowObject();
    }
};

class Bird : public BaseObject {
private:
    float _pos;
    float _relativePos;
    float _currentSpeed;
public:
    int h = 2;
    int w = 3;

    Bird() {
        _pos = 0;
        _relativePos = 0.5;
        _currentSpeed = 0;
    }

    float jumpSpeed = 2;

    void SetSpeed(float speed) { _currentSpeed = speed; }
    void UpdatePos() { _relativePos = _pos; _pos = 0; }

    bool IsDead(int *dangerZone) {
        int start = HEIGHT - static_cast<int>(_pos * HEIGHT);
        int end = start + h;

        for (int i = start; i < end; ++i)
            if (dangerZone[i] == 1)
                return true;
        return false;
    }

    void Move() override {
        _pos = _relativePos + jumpSpeed * _t - G * _t * _t / 2;
        if (_pos < -0.1 || _pos > 1.1) {
            exit(1);
        }
    }

    void ShowObject() override {
        int start_idx = HEIGHT - static_cast<int>(_pos * HEIGHT);

        if (start_idx < 0 || start_idx > HEIGHT - h)
            return;

        for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j)
                Screen[start_idx + i][j] = 2;
    }
};

class Pillar : public BaseObject {
private:
    bool _isUpsideDown; // up or down
    float _height; // [0, 1]
    float _pos; // 1
public:
    Pillar(bool isUpsideDown, float height) : _isUpsideDown(isUpsideDown), _height(height) { _pos = 1; _t = 0; }

    void SetHeight(float height) { _height = height; }
    void SetPos(float pos) { _pos = pos; }

    void Move() override {
        _pos -= GAME_SPEED * DT;
    }

    bool IsOffScreen() override {
        int col = static_cast<int>(_pos * WIDTH);
        if (col + 5 <= 0) return true;
        return false;
    }

    void ShowObject() override {
        int h = static_cast<int>(_height * HEIGHT);
        int w = 5;
        int start_idx_i = _isUpsideDown ? 0 : HEIGHT - h;
        int start_idx_j = static_cast<int>(_pos * WIDTH);

        int first = std::max(0, start_idx_j);
        int last = std::min(WIDTH, start_idx_j + w);

        for (int i = 0; i < h; ++i)
            for (int j = first; j < last; ++j)
                Screen[start_idx_i + i][j] = 1;
    }
};

class Game {
private:
    std::vector<std::shared_ptr<BaseObject>> _objs;
    int _id;
    int _myTime;
    int _score;

    int _dangerZone[HEIGHT];

    void _AddObject(std::shared_ptr<BaseObject> obj) {
        obj->SetId(_id);
        _objs.push_back(obj);
        ++_id;
    }

    void _RemoveObject(int id) {
        auto it = std::find_if(_objs.begin(), _objs.end(),
            [id](const auto& obj) {
                return obj && obj->GetId() == id;
        });

        if (it != _objs.end())
            _objs.erase(it);
    }

    static std::mt19937& Generator() {
        static std::mt19937 gen(std::random_device{}());
        return gen;
    }

    float GenerateRandomFloat(float min, float max) {
        std::uniform_real_distribution<float> dis(min, max);
        return dis(Generator());
    }


public:
    Game() {
        _id = 0;
        _myTime = 0;
        _score = 0;
        _AddObject(bird);
        
        for (int i = 0; i < HEIGHT; ++i)
            _dangerZone[i] = 0;
    }

    void ClearActivePiece() {
        for (int i = 0; i < HEIGHT; ++i) {
            for (int j = 0; j < WIDTH; ++j) {
                Screen[i][j] = 0;
            }
        }
    }

    void PrintScreen() {
        std::cout << "              SCORE: " << _score << "\n";
        for (int i = 0; i < HEIGHT; ++i) {
            for (int j = 0; j < WIDTH; ++j) {
                if (Screen[i][j] == 1)
                    std::cout << "*";
                else if (Screen[i][j] == 2)
                    std::cout << "O";
                else 
                    std::cout << " ";
            }
            std::cout << "\n";
        }
    }

    void UpdateDangerZone() {
        for (int i = 0; i < HEIGHT; ++i)
            _dangerZone[i] = Screen[i][3];
    }

    void Update() {
        usleep(UWAIT_TIME);
        ClearActivePiece();
        _myTime = (_myTime + 1) % 4200000;
        if (_myTime % COLUMN_INTERVAL == 0) {
            int count = GenerateRandomFloat(0, 1) > 0.3 ? 2 : 1;
            float height_sum = GenerateRandomFloat(0.6, 0.75);
            float fraction = GenerateRandomFloat(0.2, 1);
            bool firstDir = GenerateRandomFloat(0, 1) > 0.5;

            for (int i = 0; i < count; ++i) {
                float height = i > 0 ? height_sum * fraction : height_sum - height_sum * fraction;
                bool isUpsideDown = i > 0 ? firstDir : !firstDir;
                _AddObject(std::make_shared<Pillar>(isUpsideDown, height));
            }
        }




        for (auto& obj : _objs) {
            obj->Update();
        }

        UpdateDangerZone();
        if (bird->IsDead(_dangerZone))
            exit(1);

        if (std::erase_if(_objs, [](const auto& obj) { return obj->IsOffScreen(); }) > 0)
        {
            ++_score;
        }
        PrintScreen();
        // std::cout << "Pass\n";
    }
};

void SigHandler(int sig)
{
    (void)sig;
    bird->SetTime(0);
    bird->SetSpeed(bird->jumpSpeed);
    bird->UpdatePos();
}

int main(void) {
    if (signal(SIGTSTP, SigHandler) == (void*)-1) {
        perror("signal");
        exit(1);
    }

    Game g;
    while (true) {
        g.Update();
    }
    return 0;
}