/**
 * @file puyo_4.cpp
 * @brief ターミナル上で動作するぷよぷよゲームのメインプログラム
 * @details ncursesライブラリを使用し、めり込み防止、ネクスト表示、連鎖ボーナス、双方向回転などの拡張機能を実装しています。
 */

#include <iostream>
#include <curses.h>
#include <unistd.h>
#include <cstdlib> 
#include <ctime>   
#include <sys/prctl.h>
#include <algorithm> 

/** @brief ゲームの進行速度を調整するためのスリープ時間（マイクロ秒） */
#define GMCLOCK 15000

/**
 * @brief ぷよの色を表す列挙型
 */
enum puyocolor {
    NONE = 0,   /**< なし（空白マス） */
    RED,        /**< 赤ぷよ */
    BLUE,       /**< 青ぷよ */
    GREEN,      /**< 緑ぷよ */
    YELLOW      /**< 黄ぷよ */
};

/**
 * @brief 1次元の動的配列を管理する基底クラス
 * @tparam T 配列に格納する要素の型
 */
template<class T>
class vector {
protected:
    int num; /**< 配列の要素数 */
    T* x;    /**< データを格納する動的配列のポインタ */

public:
    /** @brief デフォルトコンストラクタ */
    vector() : num(0), x(nullptr) {}
    
    /**
     * @brief 要素数を指定して初期化するコンストラクタ
     * @param n 要素数
     */
    vector(int n) : num(n) {
        x = new T[num];
        for (int i = 0; i < num; i++) x[i] = 0;
    }

    /**
     * @brief コピーコンストラクタ
     * @param v コピー元のvectorオブジェクト
     */
    vector(const vector &v) : num(v.num) {
        x = new T[num];
        for (int i = 0; i < num; i++) x[i] = v.x[i];
    }

    /** @brief デストラクタ */
    virtual ~vector() {
        if (x != nullptr) delete[] x;
    }

    /**
     * @brief 代入演算子
     * @param v 代入元のvectorオブジェクト
     * @return 自身の参照
     */
    vector& operator=(const vector& v) {
        if (this != &v) {
            delete[] x;
            num = v.num;
            x = new T[num];
            for (int i = 0; i < num; i++) x[i] = v.x[i];
        }
        return *this;
    }

    /**
     * @brief 配列の要素数を取得する
     * @return 要素数
     */
    int size() const { return num; }

    /**
     * @brief 配列要素へのアクセス演算子
     * @param index アクセスするインデックス
     * @return 要素の参照
     * @throw const char* 範囲外アクセスの場合のエラーメッセージ
     */
    T& operator[](int index) {
        if (index < 0 || index >= num) {
            throw "vector: out of bounds";
        }
        return x[index];
    }
    const T& operator[](int index) const {
        if (index < 0 || index >= num) {
            throw "vector: out of bounds";
        }
        return x[index];
    }

    virtual void print() const {}
};

/**
 * @brief 2次元配列を管理するクラス
 * @tparam T 配列に格納する要素の型
 */
template<class T>
class matrix : public vector<T> {
protected:
    int num1; /**< 行数 */
    int num2; /**< 列数 */

public:
    /** @brief デフォルトコンストラクタ */
    matrix() : vector<T>(), num1(0), num2(0) {}
    
    /**
     * @brief 行数と列数を指定して初期化するコンストラクタ
     * @param r 行数
     * @param c 列数
     */
    matrix(int r, int c) : vector<T>(r * c), num1(r), num2(c) {}
    
    /**
     * @brief コピーコンストラクタ
     * @param m コピー元のmatrixオブジェクト
     */
    matrix(const matrix &m) : vector<T>(m), num1(m.num1), num2(m.num2) {}

    matrix& operator=(const matrix& m) {
        if (this != &m) {
            vector<T>::operator=(m);
            num1 = m.num1;
            num2 = m.num2;
        }
        return *this;
    }

    /** @brief 行数を取得する */
    int rows() const { return num1; }
    /** @brief 列数を取得する */
    int cols() const { return num2; }

    /**
     * @brief 2次元配列要素へのアクセス演算子
     * @param r 行インデックス
     * @param c 列インデックス
     * @return 要素の参照
     */
    T& operator()(int r, int c) {
        if (r < 0 || r >= num1 || c < 0 || c >= num2) {
            throw "matrix: out of bounds";
        }
        return this->x[c + r * num2];
    }
    const T& operator()(int r, int c) const {
        if (r < 0 || r >= num1 || c < 0 || c >= num2) {
            throw "matrix: out of bounds";
        }
        return  this->x[c + r * num2];
    }

    void print() const override {}
};

/**
 * @brief ぷよぷよの盤面管理およびゲームロジックを担当するクラス
 */
class PuyoArray : public matrix<int> {
public:
    typedef matrix<int> base;
    int puyo_dir; /**< 落下中のぷよの向き（0:右, 1:下, 2:左, 3:上） */

    /** @brief デフォルトコンストラクタ */
    PuyoArray() : base(), puyo_dir(0) {}
    
    /**
     * @brief 盤面サイズを指定して初期化するコンストラクタ
     * @param rows 行数
     * @param cols 列数
     */
    PuyoArray(int rows, int cols) : base(rows, cols) , puyo_dir(0){}
    
    /** @brief コピーコンストラクタ */
    PuyoArray(const PuyoArray &puyo) : base(puyo), puyo_dir(puyo.puyo_dir){}

public:
    void operator =(const PuyoArray &puyo) {
        base::operator =(puyo);
        puyo_dir = puyo.puyo_dir;
    }

    /**
     * @brief 2つの盤面でぷよが重なっているか判定する
     * @param puyo 比較対象のPuyoArrayオブジェクト
     * @return 重なりがある場合はtrue、ない場合はfalse
     */
    bool operator &&(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return false;
        bool flag = false;
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE && this->operator[](i) != NONE) flag = true;
        }
        return flag;
    }

    /**
     * @brief 2つの盤面を合成した新しい盤面を生成する
     * @param puyo 合成するPuyoArrayオブジェクト
     * @return 合成後の新しいPuyoArrayオブジェクト
     */
    const PuyoArray operator |(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return *this;
        PuyoArray temp(*this);
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE) temp[i] = puyo[i];
        }
        return temp;
    }

    /**
     * @brief 盤面上のぷよの総数を計算する
     * @return 存在するぷよの数
     */
    int count() const {
        int* start_ptr = this->x;
        int* end_ptr = this->x + this->size();

        int num = std::count_if(start_ptr, end_ptr, [](int p) {
            if (p > 0) {
                return true;
            } else {
                return false;
            }
        });
        
        return num;
    }

public:
    /**
     * @brief 指定した色のぷよを盤面上部に生成する
     * @param color1 軸となるぷよの色
     * @param color2 回転する側のぷよの色
     */
    void GeneratePuyo(int color1, int color2) {
        PuyoArray &active = *this;
        active(0, 2) = color1; 
        active(0, 3) = color2; 
        puyo_dir = 0; 
    }

    /**
     * @brief 落下中のぷよが着地したか判定し、着地済み盤面へ固定する
     * @param stack 着地済みぷよの盤面
     * @return 着地したぷよの数
     */
    int MoveLandedPuyo(PuyoArray &stack) {
        PuyoArray &active = *this;  
        int num_landed = 0;         

        for (int r = active.rows() - 1; r >= 0; r--) {
            for (int c = 0; c < active.cols(); c++) {
                if (active(r, c) != NONE) {
                    if (r == active.rows() - 1 || stack(r + 1, c) != NONE) {
                        stack(r, c) = active(r, c); 
                        active(r, c) = NONE;        
                        num_landed++;
                    }
                }
            }
        }
        return num_landed;
    }

    /**
     * @brief ぷよを左へ移動する
     * @param stack 着地済み盤面（重なり・衝突判定用）
     */
    void MoveLeft(const PuyoArray &stack) {
        PuyoArray &active = *this;  
        PuyoArray temp(active);     

        for (int r = 0; r < temp.rows(); r++) {
            for (int c = 1; c < temp.cols(); c++) {
                if (temp(r, c) != NONE && temp(r, c - 1) == NONE) {
                    temp(r, c - 1) = temp(r, c);    
                    temp(r, c) = NONE;              
                }
            }
        }

        bool is_overlap = false;
        if (temp && stack) {
            is_overlap = true;
        }

        if (is_overlap == false) {
            active = temp;
        }
    }

    /**
     * @brief ぷよを右へ移動する
     * @param stack 着地済み盤面（重なり・衝突判定用）
     */
    void MoveRight(const PuyoArray &stack) {
        PuyoArray &active = *this;  
        PuyoArray temp(active);     

        for (int r = 0; r < temp.rows(); r++) {
            for (int c = temp.cols() - 2; c >= 0; c--) {
                if (temp(r, c) != NONE && temp(r, c + 1) == NONE) {
                    temp(r, c + 1) = temp(r, c);    
                    temp(r, c) = NONE;              
                }
            }
        }

        bool is_overlap = false;
        if (temp && stack) {
            is_overlap = true;
        }

        if (is_overlap == false) {
            active = temp;
        }
    }

    /**
     * @brief ぷよを下へ移動する
     * @param stack 着地済み盤面（重なり・衝突判定用）
     */
    void MoveDown(const PuyoArray &stack) {
        PuyoArray &active = *this;  
        PuyoArray temp(active);     

        for (int r = temp.rows() - 2; r >= 0; r--) {
            for (int c = 0; c < temp.cols(); c++) {
                if (temp(r, c) != NONE && temp(r + 1, c) == NONE && stack(r + 1, c) == NONE) {
                    temp(r + 1, c) = temp(r, c);    
                    temp(r, c) = NONE;              

                }
            }
        }
        active = temp;
    }

    /**
     * @brief ぷよを回転させる
     * @param stack 着地済み盤面（重なり・衝突判定用）
     * @param clockwise trueの場合は時計回り、falseの場合は反時計回り
     */
    void Rotate(const PuyoArray &stack, bool clockwise) {
        PuyoArray &active = *this;
        if (active.count() != 2) return; 

        int r1 = -1, c1 = -1, r2 = -1, c2 = -1;
        for (int r = 0; r < active.rows(); r++) {
            for (int c = 0; c < active.cols(); c++) {
                if (active(r, c) != NONE) {
                    if (r1 == -1) { r1 = r; c1 = c; }
                    else { r2 = r; c2 = c; }
                }
            }
        }

        int r_anchor, c_anchor, r_sub, c_sub;
        if (puyo_dir == 0) { 
            r_anchor = r1; c_anchor = c1;
            r_sub = r2; c_sub = c2;
        } else if (puyo_dir == 1) { 
            r_anchor = r1; c_anchor = c1;
            r_sub = r2; c_sub = c2;
        } else if (puyo_dir == 2) { 
            r_sub = r1; c_sub = c1;
            r_anchor = r2; c_anchor = c2;
        } else { 
            r_sub = r1; c_sub = c1;
            r_anchor = r2; c_anchor = c2;
        }

        int color_sub = active(r_sub, c_sub);
        int new_r = r_anchor, new_c = c_anchor;
        int new_dir = puyo_dir;

        if(clockwise == true){
            if (puyo_dir == 0) { new_dir = 1; new_r = r_anchor + 1; }
            else if (puyo_dir == 1) { new_dir = 2; new_c = c_anchor - 1; }
            else if (puyo_dir == 2) { new_dir = 3; new_r = r_anchor - 1; }
            else { new_dir = 0; new_c = c_anchor + 1; }
        }else{            
            if (puyo_dir == 0) { new_dir = 3; new_r = r_anchor - 1; }
            else if (puyo_dir == 1) { new_dir = 0; new_c = c_anchor + 1; }
            else if (puyo_dir == 2) { new_dir = 1; new_r = r_anchor + 1; }
            else { new_dir = 2; new_c = c_anchor - 1; }

        }

        bool is_inside = false;
        if (new_r >= 0 && new_r < active.rows() && new_c >= 0 && new_c < active.cols()) {
            is_inside = true;
        }

        if (is_inside == true) {
            bool is_overlap = false;
            if (stack(new_r, new_c) != NONE) {
                is_overlap = true;
            }

            if (is_overlap == false) {
                active(r_sub, c_sub) = NONE;
                active(new_r, new_c) = color_sub;
                puyo_dir = new_dir;
            }
        }
    }

    /**
     * @brief 4つ以上連結したぷよを探索して消去する
     * @param erased 消去されたぷよの情報を格納する配列
     * @return 消去したぷよの総数
     */
    int ErasePuyo(PuyoArray &erased) {
        PuyoArray &active = *this;
        for (int c = 0; c < active.cols(); c++) {
            for (int r = 0; r < active.rows(); r++) {
                if (active(r, c) == NONE) continue;
                
                PuyoArray tstack(active);
                PuyoArray terased(active.rows(), active.cols());
                tstack.ErasePuyo(terased, r, c, tstack(r, c));
                
                if (terased.count() >= 4) {
                    erased = erased | terased;
                    active = tstack;
                }
            }
        }
        return erased.count();
    }

    /**
     * @brief 再帰的に連結をたどってぷよを消去するヘルパー関数
     * @param erased 消去されたぷよを格納する配列
     * @param r 行インデックス
     * @param c 列インデックス
     * @param puyocolor 対象のぷよの色
     */
    void ErasePuyo(PuyoArray &erased, int r, int c, int puyocolor) {
        PuyoArray &active = *this;
        if (r < 0 || r >= active.rows() || c < 0 || c >= active.cols()) return;
        if (active(r, c) != puyocolor || puyocolor == NONE) return;

        erased(r, c) = puyocolor;
        active(r, c) = NONE;

        ErasePuyo(erased, r - 1, c, puyocolor);
        ErasePuyo(erased, r + 1, c, puyocolor);
        ErasePuyo(erased, r, c - 1, puyocolor);
        ErasePuyo(erased, r, c + 1, puyocolor);
    }
};

/**
 * @brief 画面上に矩形（枠線）を描画する
 * @param r1 開始行
 * @param c1 開始列
 * @param r2 終了行
 * @param c2 終了列
 * @param color 描画する色のペア
 */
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

/**
 * @brief ネクストぷよを1マス描画する専用関数
 * @param r 描画先の行
 * @param c 描画先の列
 * @param color ぷよの色
 */
void DrawNextPuyo(int r, int c, int color) {
    if (color == NONE) {
        attrset(COLOR_PAIR(0));
        mvaddch(r, c, '.');
    } else {
        attrset(COLOR_PAIR(color));
        char ch = '?';
        if (color == RED) ch = 'R';
        if (color == BLUE) ch = 'B';
        if (color == GREEN) ch = 'G';
        if (color == YELLOW) ch = 'Y';
        mvaddch(r, c, ch);
    }
}

/**
 * @brief ゲーム画面全体（盤面、スコア、ネクストぷよ）を描画する
 * @param puyo 描画対象の盤面データ
 * @param score 現在のスコア
 * @param next1_1 1つ先のネクストぷよ（軸）
 * @param next1_2 1つ先のネクストぷよ（子）
 * @param next2_1 2つ先のネクストぷよ（軸）
 * @param next2_2 2つ先のネクストぷよ（子）
 */
void display(const PuyoArray &puyo, int score, int next1_1, int next1_2, int next2_1, int next2_2) {
    draw_rectangle(1, 0, puyo.rows() + 2, puyo.cols() * 2 + 2, COLOR_PAIR(0));

    for (int r = 0; r < puyo.rows(); r++) {
        for (int c = 0; c < puyo.cols(); c++) {
switch (puyo(r, c)) {
            case NONE:
                attrset(COLOR_PAIR(0)); 
                mvaddch(r + 2, c * 2 + 2, '.');
                break;
            case RED:
                attrset(COLOR_PAIR(1)); 
                mvaddch(r + 2, c * 2 + 2, 'R');
                break;
            case BLUE:
                attrset(COLOR_PAIR(2)); 
                mvaddch(r + 2, c * 2 + 2, 'B');
                break;
            case GREEN:
                attrset(COLOR_PAIR(3)); 
                mvaddch(r + 2, c * 2 + 2, 'G');
                break;
            case YELLOW:
                attrset(COLOR_PAIR(4)); 
                mvaddch(r + 2, c * 2 + 2, 'Y');
                break;
            default:
                attrset(COLOR_PAIR(0)); 
                mvaddch(r + 2, c * 2 + 2, '?');
                break;
            }
        }
    }

    attrset(COLOR_PAIR(0)); 
    char msg[256];
    snprintf(msg, 256, "Score: %d", score);
    mvaddstr(0, 1, msg);

    attrset(COLOR_PAIR(0));
    mvaddstr(2, puyo.cols() * 2 + 4, "NEXT");
    DrawNextPuyo(3, puyo.cols() * 2 + 4, next1_1);
    DrawNextPuyo(3, puyo.cols() * 2 + 6, next1_2);

    attrset(COLOR_PAIR(0));
    mvaddstr(5, puyo.cols() * 2 + 4, "NEXT2");
    DrawNextPuyo(6, puyo.cols() * 2 + 4, next2_1);
    DrawNextPuyo(6, puyo.cols() * 2 + 6, next2_2);

    refresh();
}

/**
 * @brief プログラムのエントリーポイント
 * @param argc 引数の数
 * @param argv 引数の配列
 * @return 終了ステータス
 */
int main(int argc, char **argv) {
    prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);

    srand((unsigned int)time(NULL));
    initscr();
    start_color();
    init_pair(0, COLOR_WHITE, COLOR_BLACK);
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_BLUE, COLOR_BLACK);
    init_pair(3, COLOR_GREEN, COLOR_BLACK);
    init_pair(4, COLOR_YELLOW, COLOR_BLACK);
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    timeout(0);

    PuyoArray active(12, 6);                          
    PuyoArray stack(active.rows(), active.cols());    

    int next1_1 = rand() % 4 + 1;
    int next1_2 = rand() % 4 + 1;
    int next2_1 = rand() % 4 + 1;
    int next2_2 = rand() % 4 + 1;

    active.GeneratePuyo(next1_1, next1_2);
    
    next1_1 = next2_1;
    next1_2 = next2_2;
    next2_1 = rand() % 4 + 1;
    next2_2 = rand() % 4 + 1;

    bool player_control = true; 
    int score = 0;
    
    int chain_count = 0;    
    bool game_over = false; 

    int delay = 0;
    int waitCount = 24;

    bool loop = true;
    while (loop) {
        int ch = getch();
        
        if (game_over == true) {
            attrset(COLOR_PAIR(0));
            mvaddstr(5, 5, "GAME OVER");
            mvaddstr(6, 5, "Press 'q' to exit");
            refresh();
            
            if (ch == 'q' || ch == 'Q') {
                loop = false;
            }
            usleep(GMCLOCK);
            continue;
        }

        if (player_control) {
            switch (ch) {
            case KEY_LEFT:
                active.MoveLeft(stack);
                break;
            case KEY_RIGHT:
                active.MoveRight(stack);
                break;
            case 'z':
            case 'Z':
                active.Rotate(stack,true); 
                break;
            case 'x':
            case 'X':
                active.Rotate(stack,false); 
                break;
            default:
                break;
            }
        }
        
        if (ch == 'q' || ch == 'Q') {
            loop = false;
            continue;
        }

        if (delay % waitCount == 0) {
            active.MoveDown(stack);
            active.MoveLandedPuyo(stack);
            
            if (active.count() == 0) {
                PuyoArray erased(stack.rows(), stack.cols());
                
                int erased_count = stack.ErasePuyo(erased);
                if (erased_count > 0) {
                    
                    chain_count++; 
                    
                    int bonus = 1;
                    for (int i = 1; i < chain_count; i++) {
                        bonus = bonus * 2;
                    }
                    score += erased_count * 10 * bonus;
                    
                    waitCount = 24 - (score / 500)*4;
                    if (waitCount < 4) {
                        waitCount = 4; 
                    }
                    
                    player_control = false; 
                    
                    display(active | stack, score, next1_1, next1_2, next2_1, next2_2);
                    usleep(GMCLOCK * 20); 

                    for (int r = stack.rows() - 2; r >= 0; r--) {
                        for (int c = 0; c < stack.cols(); c++) {
                            if (stack(r, c) != NONE) {
                                bool is_floating = false;
                                for (int i = r + 1; i < stack.rows(); i++) {
                                    if (stack(i, c) == NONE) {
                                        is_floating = true;
                                        break;
                                    }
                                }
                                if (is_floating) {
                                    active(r, c) = stack(r, c);
                                    stack(r, c) = NONE;
                                }
                            }
                        }
                    }
                } else {
                    chain_count = 0;
                    
                    if (stack(0, 2) != NONE || stack(0, 3) != NONE) {
                        game_over = true; 
                    } else {
                        active.GeneratePuyo(next1_1, next1_2);
                        
                        next1_1 = next2_1;
                        next1_2 = next2_2;
                        next2_1 = rand() % 4 + 1;
                        next2_2 = rand() % 4 + 1;
                        
                        player_control = true; 
                    }
                }
            }
        }
        delay++;

        if (game_over == false) {
            display(active | stack, score, next1_1, next1_2, next2_1, next2_2);
        }

        usleep(GMCLOCK);
    }

    endwin();

    return 0;
}