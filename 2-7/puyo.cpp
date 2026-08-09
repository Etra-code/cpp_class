#include <iostream>
#include <curses.h>
#include <unistd.h>
#include <cstdlib> 
#include <ctime>   
#include <sys/prctl.h>
#include <algorithm> 

// ゲームの進行速度を調整するためのスリープに用いる値（マイクロ秒）
#define GMCLOCK 15000

// ぷよの色を表すの列挙型
enum puyocolor {
    NONE = 0,
    RED,
    BLUE,
    GREEN,
    YELLOW
};

//vectorクラス
template<class T>
class vector {
protected:
    int num;
    T* x; 

public:
    vector() : num(0), x(nullptr) {}
    
    vector(int n) : num(n) {
        x = new T[num];
        for (int i = 0; i < num; i++) x[i] = 0;
    }

    vector(const vector &v) : num(v.num) {
        x = new T[num];
        for (int i = 0; i < num; i++) x[i] = v.x[i];
    }

    virtual ~vector() {
        if (x != nullptr) delete[] x;
    }

    vector& operator=(const vector& v) {
        if (this != &v) {
            delete[] x;
            num = v.num;
            x = new T[num];
            for (int i = 0; i < num; i++) x[i] = v.x[i];
        }
        return *this;
    }

    int size() const { return num; }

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

// matrixクラス
template<class T>
class matrix : public vector<T> {
protected:
    int num1; // 行数
    int num2; // 列数

public:
    matrix() : vector<T>(), num1(0), num2(0) {}
    matrix(int r, int c) : vector<T>(r * c), num1(r), num2(c) {}
    matrix(const matrix &m) : vector<T>(m), num1(m.num1), num2(m.num2) {}

    matrix& operator=(const matrix& m) {
        if (this != &m) {
            vector<T>::operator=(m);
            num1 = m.num1;
            num2 = m.num2;
        }
        return *this;
    }

    int rows() const { return num1; }
    int cols() const { return num2; }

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

// ぷよぷよの盤面を管理するクラス
class PuyoArray : public matrix<int> {
public:
    typedef matrix<int> base;
    int puyo_dir; //向きの設定（0:右, 1:下, 2:左, 3:上）

    PuyoArray() : base(), puyo_dir(0) {}
    PuyoArray(int rows, int cols) : base(rows, cols) , puyo_dir(0){}
    PuyoArray(const PuyoArray &puyo) : base(puyo), puyo_dir(puyo.puyo_dir){}

public:
    void operator =(const PuyoArray &puyo) {
        base::operator =(puyo);
        puyo_dir = puyo.puyo_dir;
    }

    bool operator &&(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return false;
        bool flag = false;
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE && this->operator[](i) != NONE) flag = true;
        }
        return flag;
    }

    const PuyoArray operator |(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return *this;
        PuyoArray temp(*this);
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE) temp[i] = puyo[i];
        }
        return temp;
    }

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
    // 色を指定してぷよを生成できるように引数を追加
    void GeneratePuyo(int color1, int color2) {
        PuyoArray &active = *this;
        active(0, 2) = color1; 
        active(0, 3) = color2; 
        puyo_dir = 0; 
    }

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

// ネクストぷよを1マス描画する専用関数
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

// ネクストぷよの情報も引数に受け取るように変更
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

    // スコアの文字色を必ず白にする
    attrset(COLOR_PAIR(0)); 
    char msg[256];
    snprintf(msg, 256, "Score: %d", score);
    mvaddstr(0, 1, msg);

    // ネクストぷよの表示エリア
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

    // 事前にネクストぷよの色を決定しておく
    int next1_1 = rand() % 4 + 1;
    int next1_2 = rand() % 4 + 1;
    int next2_1 = rand() % 4 + 1;
    int next2_2 = rand() % 4 + 1;

    // 初回のぷよ生成（決定した色を渡す）
    active.GeneratePuyo(next1_1, next1_2);
    
    // 生成したら、ネクストの順番を一つずつ前に詰めて新しい色を補充する
    next1_1 = next2_1;
    next1_2 = next2_2;
    next2_1 = rand() % 4 + 1;
    next2_2 = rand() % 4 + 1;

    bool player_control = true; 
    int score = 0;
    
    // 追加機能のための変数
    int chain_count = 0;    // 連鎖数を数える
    bool game_over = false; // ゲームオーバーかどうかのフラグ

    int delay = 0;
    int waitCount = 24;

    bool loop = true;
    while (loop) {
        int ch = getch();
        
        // ゲームオーバー時は操作や落下を停止して「q」キーのみ待つ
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
                    
                    chain_count++; // 連鎖が起きたのでカウントを増やす
                    
                    // ボーナス計算（連鎖が伸びるほど倍率を 2倍、4倍... と増やす）
                    int bonus = 1;
                    for (int i = 1; i < chain_count; i++) {
                        bonus = bonus * 2;
                    }
                    score += erased_count * 10 * bonus;
                    
                    // スコアが増えたら落下速度を上げる（500点ごとにwaitCountを減らす）
                    waitCount = 24 - (score / 500)*4;
                    if (waitCount < 4) {
                        waitCount = 4; // これ以上は速くならない限界値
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
                    // 何も消えなかったら連鎖終了なのでカウントを0に戻す
                    chain_count = 0;
                    
                    // 新しいぷよを出す前に、上まで詰まっていないか確認
                    if (stack(0, 2) != NONE || stack(0, 3) != NONE) {
                        game_over = true; // 上まで積まれていたらゲームオーバー
                    } else {
                        // 詰まっていなければ新しいぷよを出す
                        active.GeneratePuyo(next1_1, next1_2);
                        
                        // ネクストを前に進める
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

        // ゲームオーバー中は上書き表示されないようにifで囲む
        if (game_over == false) {
            display(active | stack, score, next1_1, next1_2, next2_1, next2_2);
        }

        usleep(GMCLOCK);
    }

    endwin();

    return 0;
}