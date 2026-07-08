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

// マップの初期化
void init_map(int *map, int *flag, int nrows, int ncols, int nbombs)
{
    // 1. 全てを NONE で初期化し、開発用に OPEN に設定
    for (int i = 0; i < nrows * ncols; i++)
    {
        map[i] = NONE;
        flag[i] = HIDDEN; // 開発段階のためHIDDENのままにする
    }

    // 2. nbombs 個の地雷をランダムに配置
    int count = 0;
    while (count < nbombs)
    {
        int r = rand() % nrows;
        int c = rand() % ncols;
        if (map[c + r * ncols] == NONE)
        {
            map[c + r * ncols] = BOMB;
            count++;
        }
    }

    // 3. 隣接する地雷の数を計算して map に保存
    for (int r = 0; r < nrows; r++)
    {
        for (int c = 0; c < ncols; c++)
        {
            if (map[c + r * ncols] == BOMB) continue;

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
                        if (map[nc + nr * ncols] == BOMB)
                        {
                            bomb_count++;
                        }
                    }
                }
            }
            map[c + r * ncols] = bomb_count;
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
void display(int *map, int *flag, int nrows, int ncols, int curR, int curC, int nbombs)
{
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

            if (flag[c + r * ncols] == OPEN)
            {
                switch (map[c + r * ncols])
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
                    int num = map[c + r * ncols];
                    attrset(COLOR_PAIR(num + caret));
                    mvaddch(r + 2, c * 2 + 2, num + '0');
                    break;
                }
            }
            else if (flag[c + r * ncols] == MARK)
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

    // メモリ確保をC++流（new）に変更
    int *map = new int[nrows * ncols];
    int *flag = new int[nrows * ncols];

    init_map(map, flag, nrows, ncols, nbombs);

    int curR = 0;
    int curC = 0;

    bool loop = true;
    while (loop)
    {
        display(map, flag, nrows, ncols, curR, curC, nbombs);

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
        if (flag[curC + curR * ncols] ==HIDDEN || flag[curC + curR * ncols] == MARK){
            flag[curC + curR * ncols] = OPEN;

            if (map[curC + curR * ncols] == BOMB)
            {
                // ゲームオーバーの処理
                loop = false;
            }
        }
            break;
        case 'x':
        case 'X':
        if (flag[curC + curR * ncols] == HIDDEN){
            flag[curC + curR * ncols] = MARK;
        }
        else if (flag[curC + curR * ncols] == MARK){
            flag[curC + curR * ncols] = HIDDEN;
        }
            break;
        default:
            break;
        }
    }

    endwin();

    // メモリ解放をC++流（delete[]）に変更
    delete[] map;
    delete[] flag;

    return 0;
}