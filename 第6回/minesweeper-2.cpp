#include <curses.h>
#include <stdlib.h>
#include <iostream>
#include <ctime>

#define BOMB -1  // マスに地雷がある状態
#define NONE 0   // マスに何もない状態
#define HIDDEN 0 // マスを開いていない状態
#define OPEN 1   // マスを開いた状態
#define MARK 2   // マスに地雷があるとマークした状態

#define EASY 1
#define MEDIUM 2
#define HARD 3


class vector {
protected:
    int num;
    int* x;

public:
    vector() : num(0), x(nullptr) {}
    vector(int n) : num(n) {
        x = new int[num];
        for (int i = 0; i < num; i++) x[i] = 0;
    }
    vector(const vector &v) : num(v.num) {
        x = new int[num];
        for (int i = 0; i < num; i++) x[i] = v.x[i];
    }
    virtual ~vector() {
        if (x != nullptr) delete[] x;
    }
    
    vector& operator=(const vector& v) {
        if (this != &v) {
            delete[] x;
            num = v.num;
            x = new int[num];
            for (int i = 0; i < num; i++) x[i] = v.x[i];
        }
        return *this;
    }

    virtual void print() const {}
};


class matrix : public vector {
protected:
    int num1;
    int num2;

public:
    matrix(int r, int c) : vector(r * c), num1(r), num2(c) {}

    int& operator()(int r, int c) {
        return x[c + r * num2];
    }
    const int& operator()(int r, int c) const {
        return x[c + r * num2];
    }

    // 行数と列数を取得するためのメンバ関数
    int get_nrows() const { return num1; }
    int get_ncols() const { return num2; }

    void print() const override {}
};

// マップの初期化
void init_map(matrix &map, matrix &flag, int nbombs)
{
    int nrows = map.get_nrows();
    int ncols = map.get_ncols();

    // 1. 全てを NONE で初期化し、開発用に OPEN に設定
    for (int r = 0; r < nrows; r++)
    {
        for (int c = 0; c < ncols; c++)
        {
            map(r, c) = NONE;
            flag(r, c) = HIDDEN; 
        }
    }

    // 2. nbombs 個の地雷をランダムに配置
    int count = 0;
    while (count < nbombs)
    {
        int r = rand() % nrows;
        int c = rand() % ncols;
        if (map(r, c) == NONE)
        {
            map(r, c) = BOMB;
            count++;
        }
    }

    // 3. 隣接する地雷の数を計算して map に保存
    for (int r = 0; r < nrows; r++)
    {
        for (int c = 0; c < ncols; c++)
        {
            if (map(r, c) == BOMB) continue;

            int bomb_count = 0;
            for (int dr = -1; dr <= 1; dr++)
            {
                for (int dc = -1; dc <= 1; dc++)
                {
                    int nr = r + dr;
                    int nc = c + dc;
                    // 盤面の範囲内かチェック
                    if (nr >= 0 && nr < nrows && nc >= 0 && nc < ncols)
                    {
                        if (map(nr, nc) == BOMB)
                        {
                            bomb_count++;
                        }
                    }
                }
            }
            map(r, c) = bomb_count;
        }
    }
}

// 矩形を描画
void draw_rectangle(int r1, int c1, int r2, int c2, int color)
{
    attrset(color);
    mvhline(r1, c1, 0, c2 - c1);
    mvhline(r2, c1, 0, c2 - c1);
    mvvline(r1, c1, 0, r2 - r1);
    mvvline(r1, c2, 0, r2 - r1);
    mvaddch(r1, c1, ACS_ULCORNER);
    mvaddch(r2, c1, ACS_LLCORNER);
    mvaddch(r1, c2, ACS_URCORNER);
    mvaddch(r2, c2, ACS_LRCORNER);
}

// 画面表示
void display(const matrix &map, const matrix &flag, int curR, int curC, int nbombs)
{
    int nrows = map.get_nrows();
    int ncols = map.get_ncols();

    draw_rectangle(1, 0, nrows + 2, ncols * 2 + 2, COLOR_PAIR(0));

    char msg[256];
    snprintf(msg, 256, "%03d", nbombs);
    attrset(COLOR_PAIR(0));
    mvaddstr(0, 1, msg);

    for (int r = 0; r < nrows; r++)
    {
        for (int c = 0; c < ncols; c++)
        {
            int caret = (r == curR && c == curC) ? 10 : 0;

            if (flag(r, c) == OPEN)
            {
                switch (map(r, c))
                {
                case BOMB: 
                    attrset(COLOR_PAIR(9 + caret));
                    mvaddch(r + 2, c * 2 + 2, '*');
                    break;
                case NONE: 
                    attrset(COLOR_PAIR(0 + caret));
                    mvaddch(r + 2, c * 2 + 2, ' ');
                    break;
                default:
                    // 隣接する地雷の数を表示
                    int num = map(r, c);
                    attrset(COLOR_PAIR(num + caret));
                    mvaddch(r + 2, c * 2 + 2, num + '0');
                    break;
                }
            }
            else if (flag(r, c) == MARK)
            {
                attrset(COLOR_PAIR(10 + caret));
                mvaddch(r + 2, c * 2 + 2, 'X');
            }
            else
            {
                attrset(COLOR_PAIR(0 + caret));
                mvaddch(r + 2, c * 2 + 2, '~');
            
            }
        }
    }
    refresh();
}

int main(int argc, char **argv)
{
    // 引数から難易度を読み取り（initscrの前に行う）
    int mode;
    if (argc == 2)
    {
        mode = atoi(argv[1]);
    }

    int nrows, ncols, nbombs;
    switch (mode)
    {
    case MEDIUM: nrows = 16; ncols = 16; nbombs = 40; break;
    case HARD:   nrows = 30; ncols = 16; nbombs = 99; break;
    case EASY:
    default:     nrows = 9;  ncols = 9;  nbombs = 10; break;
    }

    srand((unsigned int)time(NULL));

    initscr();
    start_color();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);

    // カラー初期化
    init_pair(0, COLOR_WHITE, COLOR_BLACK);
    for (int i = 1; i <= 8; i++) init_pair(i, i, COLOR_BLACK);
    init_pair(9, COLOR_RED, COLOR_BLACK);
    init_pair(10, COLOR_BLACK, COLOR_WHITE);
    for (int i = 1; i <= 8; i++) init_pair(i + 10, COLOR_BLACK, COLOR_CYAN);


    matrix map(nrows, ncols);
    matrix flag(nrows, ncols);


    init_map(map, flag, nbombs);

    int curR = 0;
    int curC = 0;

    bool loop = true;
    while (loop)
    {
        display(map, flag, curR, curC, nbombs);

        int ch = getch();
        switch (ch)
        {
        case KEY_LEFT:  curC = (curC > 0) ? curC - 1 : curC; break;
        case KEY_RIGHT: curC = (curC < ncols - 1) ? curC + 1 : curC; break;
        case KEY_UP:    curR = (curR > 0) ? curR - 1 : curR; break;
        case KEY_DOWN:  curR = (curR < nrows - 1) ? curR + 1 : curR; break;
        case 'q':
        case 'Q':
            loop = false;
            break;
        // 開発段階のためスペースキーでマスを開く動作を追加地雷だった場合はゲームオーバーの処理を追加
        case ' ':
        if (flag(curR, curC) == HIDDEN || flag(curR, curC) == MARK){
            flag(curR, curC) = OPEN;

            if (map(curR, curC) == BOMB)
            {
                // ゲームオーバーの処理
                loop = false;
            }
        }
            break;
        case 'x':
        case 'X':
        if (flag(curR, curC) == HIDDEN){
            flag(curR, curC) = MARK;
        }
        else if (flag(curR, curC) == MARK){
            flag(curR, curC) = HIDDEN;
        }
            break;
        default:
            break;
        }
    }

    endwin();


    return 0;
}