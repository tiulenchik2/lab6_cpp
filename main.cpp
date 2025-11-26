#include <iostream>
#include <vector>
#include <coroutine>
#include <ctime>
#include <string>

struct PlayerTask {
    struct promise_type;
    using handle = std::coroutine_handle<promise_type>;

    struct promise_type {
        int result = 0, stops = 0;
        auto get_return_object() { return PlayerTask{handle::from_promise(*this)}; }
        auto initial_suspend() { return std::suspend_never{}; }
        auto final_suspend() noexcept { return std::suspend_always{}; }
        void return_value(int v) { result = v; }
        void unhandled_exception() { std::terminate(); }
        auto await_transform(int) { return Awaiter{*this}; }
        
        struct Awaiter {
            promise_type &p;
            bool await_ready() const { return false; }
            bool await_suspend(std::coroutine_handle<>) { p.stops++; return true; }
            void await_resume() {}
        };
    };

    handle coro;
    
    PlayerTask(handle h) : coro(h) {}
    PlayerTask(PlayerTask&& t) noexcept : coro(t.coro) { t.coro = nullptr; }
    PlayerTask(const PlayerTask&) = delete;

    ~PlayerTask() { if(coro) coro.destroy(); }
    
    bool move_next() { 
        return (coro && !coro.done()) ? (coro.resume(), !coro.done()) : false; 
    }
};

struct Game {
    int N, empty_spots;
    std::vector<std::vector<char>> board;

    Game(int n) : N(n), empty_spots(n * n), board(n, std::vector<char>(n, '.')) {}

    bool set(int r, int c, char s) {
        if (r < 0 || r >= N || c < 0 || c >= N || board[r][c] != '.') return false;
        board[r][c] = s; 
        empty_spots--; 
        return true;
    }
    
    bool win(char s) {
        bool d1 = true, d2 = true;
        for (int i = 0; i < N; ++i) {
            bool row = true, col = true;
            for (int j = 0; j < N; ++j) {
                if (board[i][j] != s) row = false;
                if (board[j][i] != s) col = false;
            }
            if (row || col) return true;
            if (board[i][i] != s) d1 = false;
            if (board[i][N - 1 - i] != s) d2 = false;
        }
        return d1 || d2;
    }
    
    void show() {
        std::cout << "\n";
        for (const auto& row : board) { 
            for (char c : row) std::cout << c << " "; 
            std::cout << "\n"; 
        }
        std::cout << "-----\n";
    }
};

PlayerTask bot(Game& g, char symbol, std::string name) {
    while (true) {
        int r, c;
        do { 
            r = rand() % g.N; 
            c = rand() % g.N; 
        } while (!g.set(r, c, symbol) && g.empty_spots > 0);
        
        std::cout << name << " (" << symbol << ") -> [" << r << ":" << c << "]\n";
        co_await 0; 
    }
}

int main() {
    srand(time(0));
    
    Game game(3);
    std::vector<char> symbols = {'X', 'O', 'Y'};
    std::vector<PlayerTask> players;

    std::cout << "GAME STARTED!\n";
    
    for (int i = 0; i < 3; ++i) {
        if (game.empty_spots <= 0) break;
        players.push_back(bot(game, symbols[i], "Bot" + std::to_string(i + 1)));
        game.show();
        if (game.win(symbols[i])) { 
            std::cout << symbols[i] << " Won!\n"; 
            return 0; 
        }
    }

    int turn = 0; 
    while (game.empty_spots > 0) {
        int idx = turn % 3;
        players[idx].move_next(); 
        game.show();
        if (game.win(symbols[idx])) { 
            std::cout << symbols[idx] << " Won!\n"; 
            return 0; 
        }
        turn++;
    }
    std::cout << "Draw!\n";
    return 0;
}
