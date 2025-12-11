// Enhanced Cache Simulation Game with ncurses + FILE MODE
#include <ncurses.h>
#include <iostream>
#include <list>
#include <unordered_map>
#include <queue>
#include <fstream>
#include <chrono>
#include <map>
#include <unistd.h>
#include <iomanip>
using namespace std;

enum CachePolicy { LRU, FIFO };

class Cache {
private:
    int capacity;
    CachePolicy policy;
    list<int> lruCache;
    queue<int> fifoQueue;
    unordered_map<int, list<int>::iterator> lruMap;

public:
    Cache(int c, CachePolicy p) : capacity(c), policy(p) {}

    bool access(int page) {
        return (policy == LRU) ? accessLRU(page) : accessFIFO(page);
    }

    bool accessLRU(int page) {
        if (lruMap.find(page) != lruMap.end()) {
            lruCache.erase(lruMap[page]);
            lruCache.push_front(page);
            lruMap[page] = lruCache.begin();
            return true;
        } else {
            if ((int)lruCache.size() >= capacity) {
                int last = lruCache.back();
                lruMap.erase(last);
                lruCache.pop_back();
            }
            lruCache.push_front(page);
            lruMap[page] = lruCache.begin();
            return false;
        }
    }

    bool accessFIFO(int page) {
        queue<int> temp = fifoQueue;
        while (!temp.empty()) {
            if (temp.front() == page) return true;
            temp.pop();
        }
        if ((int)fifoQueue.size() >= capacity)
            fifoQueue.pop();
        fifoQueue.push(page);
        return false;
    }

    void displayCache(WINDOW* win, int startY) {
        int x = 2;
        wattron(win, COLOR_PAIR(6));
        mvwprintw(win, startY, x, "Cache: ");
        x += 8;

        if (policy == LRU) {
            for (int val : lruCache) {
                wattron(win, A_BOLD);
                mvwprintw(win, startY, x, "[%d] ", val);
                wattroff(win, A_BOLD);
                x += 4;
            }
        } else {
            queue<int> temp = fifoQueue;
            while (!temp.empty()) {
                int val = temp.front();
                temp.pop();
                mvwprintw(win, startY, x, "[%d] ", val);
                x += 4;
            }
        }

        wattroff(win, COLOR_PAIR(6));
    }
};

class Game {
private:
    Cache cache;
    int score = 0, hits = 0, miss = 0;
    int cMiss = 0, cHit = 0;
    chrono::steady_clock::time_point startTime;
    map<string, bool> achievements;

public:
    Game(int capacity, CachePolicy policy) : cache(capacity, policy) {
        startTime = chrono::steady_clock::now();
        achievements = {
            {"Hit Master (5 hits)", false},
            {"Quick Solver (<30s)", false},
            {"Comeback (3 misses, 3 hits)", false}
        };
    }

    void drawStats(WINDOW* win, int startY) {
        auto elapsed = chrono::duration_cast<chrono::seconds>(
            chrono::steady_clock::now() - startTime
        ).count();
        double ratio = (hits + miss == 0) ? 0.0 : (double)hits / (hits + miss);

        mvwprintw(win, startY, 2, "Score: %d", score);
        mvwprintw(win, startY + 1, 2, "Hits: %d", hits);
        mvwprintw(win, startY + 2, 2, "Misses: %d", miss);
        mvwprintw(win, startY + 3, 2, "Hit Ratio: %.2f%%", ratio * 100);
        mvwprintw(win, startY + 4, 2, "Time: %lld sec", elapsed);
    }

    void drawAchievements(WINDOW* win, int startY) {
        mvwprintw(win, startY, 2, "Achievements:");
        int y = startY + 1;

        for (auto& [name, unlocked] : achievements) {
            wattron(win, unlocked ? COLOR_PAIR(1) : COLOR_PAIR(2));
            mvwprintw(win, y++, 4, "%s [%s]", name.c_str(), unlocked ? "Unlocked" : "Locked");
            wattroff(win, unlocked ? COLOR_PAIR(1) : COLOR_PAIR(2));
        }
    }

    void solvePuzzle(int page, WINDOW* win) {
        bool isHit = cache.access(page);

        if (isHit) {
            score++; hits++; cHit++; cMiss = 0;
            wattron(win, COLOR_PAIR(1));
            mvwprintw(win, 5, 2, "✅ *** HIT! ***     ");
            wattroff(win, COLOR_PAIR(1));
        } else {
            miss++; cMiss++; cHit = 0;
            wattron(win, COLOR_PAIR(2));
            mvwprintw(win, 5, 2, "❌ !!! MISS !!!     ");
            wattroff(win, COLOR_PAIR(2));
        }

        cache.displayCache(win, 7);
        checkAchievements();
        saveScore();
    }

    void checkAchievements() {
        if (hits >= 5) achievements["Hit Master (5 hits)"] = true;
        if (cMiss >= 3 && cHit >= 3) achievements["Comeback (3 misses, 3 hits)"] = true;
    }

    void saveScore() {
        ofstream out("scores.txt", ios::app);
        out << "Score: " << score << " | Hits: " << hits << " | Misses: " << miss << "\n";
        out.close();
    }

    void drawGraph(WINDOW* win, int startY) {
        int barLen = 40;
        int total = hits + miss;
        int hitBar = total ? (hits * barLen) / total : 0;
        int missBar = total ? (miss * barLen) / total : 0;

        mvwprintw(win, startY, 2, "Hits : |");
        for (int i = 0; i < hitBar; ++i) waddch(win, '█');

        mvwprintw(win, startY + 1, 2, "Misses: |");
        for (int i = 0; i < missBar; ++i) waddch(win, '█');
    }
};

int main() {
    initscr();
    noecho();
    cbreak();
    curs_set(0);

    start_color();
    init_pair(1, COLOR_GREEN, COLOR_BLACK);
    init_pair(2, COLOR_RED, COLOR_BLACK);
    init_pair(3, COLOR_WHITE, COLOR_BLACK);
    init_pair(4, COLOR_YELLOW, COLOR_BLACK);
    init_pair(5, COLOR_CYAN, COLOR_BLACK);
    init_pair(6, COLOR_MAGENTA, COLOR_BLACK);

    int cap, choice, mode;

    mvprintw(1, 2, "Select Mode: 1=File Mode, 2=Manual Mode");
    mvprintw(2, 2, "> ");
    scanw("%d", &mode);

    mvprintw(3, 2, "Enter Cache Capacity: ");
    scanw("%d", &cap);

    mvprintw(4, 2, "Select Policy (1=LRU, 2=FIFO): ");
    scanw("%d", &choice);

    CachePolicy policy = (choice == 2) ? FIFO : LRU;
    Game game(cap, policy);

    WINDOW* mainWin = newwin(20, 60, 6, 2);
    box(mainWin, 0, 0);
    refresh();
    wrefresh(mainWin);

    if (mode == 1) {
        // FILE MODE
        ifstream fin("input.txt");

        // Auto-create input.txt if missing
        if (!fin) {
            ofstream fout("input.txt");
            fout << "1 2 3 4 1 5 2 1 6 3 7\n";
            fout.close();
            fin.open("input.txt");
        }

        int page;
        while (fin >> page) {
            werase(mainWin);
            box(mainWin, 0, 0);

            game.solvePuzzle(page, mainWin);
            game.drawStats(mainWin, 10);
            game.drawAchievements(mainWin, 16);

            wrefresh(mainWin);
            napms(500);
        }

    } else {
        // MANUAL MODE
        int page;
        while (true) {
            mvwprintw(mainWin, 3, 2, "Enter Page (-1 to quit):     ");
            wrefresh(mainWin);
            echo();
            wscanw(mainWin, "%d", &page);
            noecho();

            if (page == -1) break;

            werase(mainWin);
            box(mainWin, 0, 0);

            game.solvePuzzle(page, mainWin);
            game.drawStats(mainWin, 10);
            game.drawAchievements(mainWin, 16);

            wrefresh(mainWin);
            napms(500);
        }
    }

    // SUMMARY
    werase(mainWin);
    box(mainWin, 0, 0);
    mvwprintw(mainWin, 1, 2, "📊 Game Summary:");
    game.drawStats(mainWin, 3);
    game.drawGraph(mainWin, 9);
    mvwprintw(mainWin, 15, 2, "Press any key to exit...");
    wrefresh(mainWin);
    getch();

    endwin();
    return 0;
}
