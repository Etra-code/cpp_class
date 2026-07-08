#include <curses.h>
#include <stdlib.h>
#include <iostream>

#define BOMB -1  // マスに地雷がある状態
#define NONE 0   // マスに何もない状態
#define HIDDEN 0 // マスを開いていない状態
#define OPEN 1   // マスを開いた状態
#define MARK 2   // マスに地雷があるとマークした状態

#define EASY 1
#define MEDIUM 2
#define HARD 3

// マップの初期化
void init_map(int *map, int *flag, int nrows, int ncols, int nbombs) {
    // 1. 全てを NONE と HIDDEN で初期化
    for (int i = 0; i < nrows * ncols; i++) {
        map[i] = NONE;
        flag[i] = HIDDEN; // 本番は HIDDEN にする [cite: 2077]
    }

    // 2. nbombs 個の地雷をランダムに配置
    int count = 0;
    while (count < nbombs) {
        int r = rand() % nrows;
        int c = rand() % ncols;
        if (map[c + r * ncols] == NONE) {
            map[c + r * ncols] = BOMB;
            count++;
        }
    }

    // 盤面の地雷でない位置に対して，隣接する地雷の数をmap変数に保存する
    // 各自で実装する
    for (int r = 0; r < nrows; r++) {
        for (int c = 0; c < ncols; c++) {
        // 地雷があるマスは何もしない
            if (map[c + r * ncols] == BOMB) continue;

            int bomb_count = 0;
        // 周囲8マスを調べる
            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    int nr = r + dr; 
                    int nc = c + dc; 

                // 盤面の範囲内かチェック
                    if (nr >= 0 && nr < nrows && nc >= 0 && nc < ncols) {
                        if (map[nc + nr * ncols] == BOMB) {
                        bomb_count++;
                        }
                    }
                }
            }
        // 数えた結果を保存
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
    // 枠を描画
    draw_rectangle(1, 0, nrows + 2, ncols * 2 + 2, COLOR_PAIR(0));

    // 爆弾の残数を表示
    char msg[256];
    snprintf(msg, 256, "%03d", nbombs);
    attrset(COLOR_PAIR(0));
    mvaddstr(0, 1, msg);

    // 盤面を描画
    for (int r = 0; r < nrows; r++)
    {
        for (int c = 0; c < ncols; c++)
        {
            // カーソル位置は前景と背景の組み合わせを変更
            int caret = (r == curR && c == curC) ? 10 : 0;

            // 隣接する地雷の数を描画できるよう各自で実装する
            if (flag[c + r * ncols] == OPEN)
            {
                switch (map[c + r * ncols])
                {
                case BOMB: // 地雷を描画
                    attrset(COLOR_PAIR(9 + caret));
                    mvaddch(r + 2, c * 2 + 2, '*');
                    break;
                case NONE: // 何もないマスには空白を描画
                    attrset(COLOR_PAIR(0 + caret));
                    mvaddch(r + 2, c * 2 + 2, ' ');
                    break;
                default:
                    attrset(COLOR_PAIR(map[c + r * ncols] + caret));
                    mvaddch(r + 2, c * 2 + 2, map[c + r * ncols] + '0');
                    break;
                }
            }
        }
    }
    
    refresh();
}

// ここから実行される
int main(int argc, char **argv)
{
    
    
    // 画面の初期化
    initscr();
    
    // カラー属性を扱うための初期化
    start_color();

    // キーを押しても画面に表示しない
    noecho();

    // キー入力を即座に受け付ける
    cbreak();
    curs_set(0);

    // キー入力受付方法指定
    keypad(stdscr, TRUE);

    // 文字の全景と背景のマップを生成
    init_pair(0, COLOR_WHITE, COLOR_BLACK);    // 通常
    init_pair(1, COLOR_BLUE, COLOR_BLACK);     // 通常1
    init_pair(2, COLOR_GREEN, COLOR_BLACK);    // 通常2
    init_pair(3, COLOR_RED, COLOR_BLACK);      // 通常3
    init_pair(4, COLOR_MAGENTA, COLOR_BLACK);  // 通常4
    init_pair(5, COLOR_RED, COLOR_BLACK);      // 通常5
    init_pair(6, COLOR_CYAN, COLOR_BLACK);     // 通常6
    init_pair(7, COLOR_WHITE, COLOR_BLACK);    // 通常7
    init_pair(8, COLOR_MAGENTA, COLOR_BLACK);  // 通常8
    init_pair(9, COLOR_RED, COLOR_BLACK);      // 爆弾
    init_pair(10, COLOR_BLACK, COLOR_WHITE);   // 通常+キャレット
    init_pair(11, COLOR_BLACK, COLOR_BLUE);    // 通常1+キャレット
    init_pair(12, COLOR_BLACK, COLOR_GREEN);   // 通常2+キャレット
    init_pair(13, COLOR_BLACK, COLOR_RED);     // 通常3+キャレット
    init_pair(14, COLOR_BLACK, COLOR_MAGENTA); // 通常4+キャレット
    init_pair(15, COLOR_BLACK, COLOR_RED);     // 通常5+キャレット
    init_pair(16, COLOR_BLACK, COLOR_CYAN);    // 通常6+キャレット
    init_pair(17, COLOR_BLACK, COLOR_WHITE);   // 通常7+キャレット
    init_pair(18, COLOR_BLACK, COLOR_MAGENTA); // 通常8+キャレット
    init_pair(19, COLOR_BLACK, COLOR_RED);     // 爆弾+キャレット

    // ゲームの難易度
    // プログラム引数に合わせて変更（各自で実装）
    if (argc==2){
        mode = atoi(argv[1]);
    }

  
switch (mode) {
    case EASY:
        nrows = 9;
        ncols = 9;
        nbombs = 10;
        break;
    case MEDIUM:
        nrows = 16;
        ncols = 16;
        nbombs = 40;
        break;
    case HARD:
        nrows = 30;
        ncols = 16;
        nbombs = 99;
        break;

}


    // マップ用のメモリを確保（C++の流儀に合わせて変更）
    int *map = new int[nrows * ncols];

    // マスを開いたかどうかを記録するメモリを確保（C++の流儀に合わせて変更）
    int *flag = new int[nrows * ncols];

    // マップとマスクを初期化
    init_map(map, flag, nrows, ncols, nbombs);

    // 現在のカーソル位置
    int curR = 0;
    int curC = 0;

    bool loop = true;
    while (loop)
    {
        // 表示
        display(map, flag, nrows, ncols, curR, curC, nbombs);

        // キー入力受付
        int ch;
        ch = getch();

        // 入力キーごとの処理
        switch (ch)
        {
        case KEY_LEFT:
            curC = (curC > 0) ? curC - 1 : curC;
            break;
        case KEY_RIGHT:
            curC = (curC < ncols - 1) ? curC + 1 : curC;
            break;
        case KEY_UP:
            curR = (curR > 0) ? curR - 1 : curR;
            break;
        case KEY_DOWN:
            curR = (curR < nrows - 1) ? curR + 1 : curR;
            break;
        case 'q': // q or Q の入力で終了する
        case 'Q':
            loop = false;
            continue;
        case 10:
            flag[curC + curR * ncols] = OPEN; 
            break;    
        default:
            break;
        }
    }

    // 画面をリセット
    endwin();

    // メモリを開放（C++の流儀に合わせて変更）
    // メモリリークに注意
    delete [] map;
    delete [] flag;

    return 0;
}
