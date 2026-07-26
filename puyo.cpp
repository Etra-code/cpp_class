#include <iostream>
#include <curses.h>
#include <unistd.h>
#include <cstdlib> 
#include <ctime>   
#include <sys/prctl.h>

// ゲームの進行速度を調整するためのスリープに用いる値（マイクロ秒）
#define GMCLOCK 60000
// #define GMCLOCK	15000

// ぷよの色を表すの列挙型
// NONEが無し，RED，BLUE，... が色を表す
enum puyocolor {
    NONE = 0,
    RED,
    BLUE,
    GREEN,
    YELLOW
};

//vectorクラス
//templateの追加
template<class T>
class vector {
protected:
    int num;
    T* x; //型を変更

public:
    vector() : num(0), x(nullptr) {}
    
    vector(int n) : num(n) {
        x = new T[num];//型をTに変更
        for (int i = 0; i < num; i++) x[i] = 0;
    }

    // コピーコンストラクタ
    vector(const vector &v) : num(v.num) {
        x = new T[num];
        for (int i = 0; i < num; i++) x[i] = v.x[i];
    }

    virtual ~vector() {
        if (x != nullptr) delete[] x;
    }

    // 代入演算子
    vector& operator=(const vector& v) {
        if (this != &v) {
            delete[] x;
            num = v.num;
            x = new T[num];
            for (int i = 0; i < num; i++) x[i] = v.x[i];
        }
        return *this;
    }

    // 要素数を返す関数
    int size() const { return num; }

    // アクセス演算子（範囲外アクセスの例外処理を追加）
    //戻り値変更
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
//こっちもテンプレ追加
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

    // 行数と列数を返す関数
    int rows() const { return num1; }
    int cols() const { return num2; }

    // アクセス演算子（範囲外アクセスの例外処理を追加）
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
// オブジェクト指向言語及び演習１で作成した matrix クラスを継承して作成します
// 講義資料の説明に沿って matrix クラスの機能拡張を済ませておいてください．
//回転と継承元をmatrix<int>に変更
class PuyoArray : public matrix<int> {
public:
    typedef matrix<int> base;
    int puyo_dir;//向きの設定（0:右, 1:下, 2:左, 3:上）

    // デフォルトコンストラクタ（独自のメンバ変数を追加した場合は適宜修正すること）
    PuyoArray() : base(), puyo_dir(0) {}
    // 盤面サイズを指定して初期化するコンストラクタ（独自のメンバ変数を追加した場合は適宜修正すること）
    PuyoArray(int rows, int cols) : base(rows, cols) , puyo_dir(0){}
    // コピーコンストラクタ（独自のメンバ変数を追加した場合は適宜修正すること）
    PuyoArray(const PuyoArray &puyo) : base(puyo), puyo_dir(puyo.puyo_dir){}

public:
    // 代入演算子（独自のメンバ変数を追加した場合は適宜修正すること）
    void operator =(const PuyoArray &puyo) {
        base::operator =(puyo);
        puyo_dir = puyo.puyo_dir;
    }

    // 2つのぷよ配列で同じ位置にぷよが存在する場合は true を返し，
    // 同じ位置にぷよが一つも存在しない場合は false を返す
    bool operator &&(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return false;
        bool flag = false;
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE && this->operator[](i) != NONE) flag = true;
        }
        return flag;
    }

    // 2つのぷよ配列をマージして新しいぷよ配列を生成
    const PuyoArray operator |(const PuyoArray &puyo) const {
        if (puyo.size() != size()) return *this;
        PuyoArray temp(*this);
        for (int i = 0; i < size(); i++) {
            if (puyo[i] != NONE) temp[i] = puyo[i];
        }
        return temp;
    }

    // 盤面上のぷよの総数を返す
    int count() const {
        const base &mat = *this;
        int num = 0;
        for (int i = 0; i < size(); i++) {
            if (mat[i] > 0) num++;
        }
        return num;
    }

public:
    // 盤面に新しいぷよ生成
    void GeneratePuyo() {
        PuyoArray &active = *this;
        // 初期コードはRGのぷよを生成するコードとなっています
        // ランダムなぷよを生成するように修正してください
        active(0, 2) = rand() % 4 + 1; // 1から4のランダムな色を生成
        active(0, 3) = rand() % 4 + 1; // 1から4のランダムな色を生成
        puyo_dir = 0; //
    }

    // ぷよの着地判定．着地したぷよの数を返す
    int MoveLandedPuyo(PuyoArray &stack) {
        PuyoArray &active = *this;  // アクティブ側のぷよ配列
        int num_landed = 0;         // 着地したぷよの数を数える変数

        // 1番下に到達したぷよを着地と判定する
        // 下から上に向かって判定する（連鎖的な着地を正しく処理するため）
        for (int r = active.rows() - 1; r >= 0; r--) {
            for (int c = 0; c < active.cols(); c++) {
                if (active(r, c) != NONE) {
                    // 盤面の底に着いたか、すぐ下にstackのぷよがあるか
                    if (r == active.rows() - 1 || stack(r + 1, c) != NONE) {
                        stack(r, c) = active(r, c); // stackに固定
                        active(r, c) = NONE;        // activeから消去
                        num_landed++;
                    }
                }
            }
        }
        return num_landed;
    }

    //左移動
    void MoveLeft(const PuyoArray &stack) {
        PuyoArray &active = *this;  // アクティブ側のぷよ配列
        PuyoArray temp(active);     // 一時的なぷよ格納配列

        // 1つ左の位置にぷよを移動させる
        for (int r = 0; r < temp.rows(); r++) {
            for (int c = 1; c < temp.cols(); c++) {
                if (temp(r, c) != NONE && temp(r, c - 1) == NONE) {
                    temp(r, c - 1) = temp(r, c);    // 一つ左にぷよをコピー
                    temp(r, c) = NONE;              // 元の位置のぷよは消す
                }
            }
        }

        // アクティブ側にコピー
        active = temp;
    }

    //右移動
    void MoveRight(const PuyoArray &stack) {
        PuyoArray &active = *this;  // アクティブ側のぷよ配列
        PuyoArray temp(active);     // 一時的なぷよ格納配列

        // 1つ右の位置にぷよを移動させる
        for (int r = 0; r < temp.rows(); r++) {
            for (int c = temp.cols() - 2; c >= 0; c--) {
                if (temp(r, c) != NONE && temp(r, c + 1) == NONE) {
                    temp(r, c + 1) = temp(r, c);    // 一つ右にぷよをコピー
                    temp(r, c) = NONE;              // 元の位置のぷよは消す
                }
            }
        }

        // アクティブ側にコピー
        active = temp;
    }

    // 下移動
    void MoveDown(const PuyoArray &stack) {
        PuyoArray &active = *this;  // アクティブ側のぷよ配列
        PuyoArray temp(active);     // 一時的なぷよ格納配列

        // 1つ下の位置にぷよを移動させる
        for (int r = temp.rows() - 2; r >= 0; r--) {
            for (int c = 0; c < temp.cols(); c++) {
                if (temp(r, c) != NONE && temp(r + 1, c) == NONE && stack(r + 1, c) == NONE) {
                    temp(r + 1, c) = temp(r, c);    // 一つ下にぷよをコピー
                    temp(r, c) = NONE;              // 元の位置のぷよは消す

                }
            }
        }

        // アクティブ側にコピー
        active = temp;
    }
    // 回転処理
    void Rotate() {
        PuyoArray &active = *this;
        if (active.count() != 2) return; // ぷよが2つ揃っている時のみ回転

        // 2つのぷよの座標を探す
        int r1 = -1, c1 = -1, r2 = -1, c2 = -1;
        for (int r = 0; r < active.rows(); r++) {
            for (int c = 0; c < active.cols(); c++) {
                if (active(r, c) != NONE) {
                    if (r1 == -1) { r1 = r; c1 = c; }
                    else { r2 = r; c2 = c; }
                }
            }
        }

        // 現在の回転状態から、どちらが軸(anchor)でどちらが動く側(sub)かを判定
        int r_anchor, c_anchor, r_sub, c_sub;
        if (puyo_dir == 0) { // 右
            r_anchor = r1; c_anchor = c1;
            r_sub = r2; c_sub = c2;
        } else if (puyo_dir == 1) { // 下
            r_anchor = r1; c_anchor = c1;
            r_sub = r2; c_sub = c2;
        } else if (puyo_dir == 2) { // 左
            r_sub = r1; c_sub = c1;
            r_anchor = r2; c_anchor = c2;
        } else { // 上
            r_sub = r1; c_sub = c1;
            r_anchor = r2; c_anchor = c2;
        }

        int color_sub = active(r_sub, c_sub);
        int new_r = r_anchor, new_c = c_anchor;
        int new_dir = puyo_dir;

        // 次の回転先を計算
        if (puyo_dir == 0) { new_dir = 1; new_r = r_anchor + 1; }
        else if (puyo_dir == 1) { new_dir = 2; new_c = c_anchor - 1; }
        else if (puyo_dir == 2) { new_dir = 3; new_r = r_anchor - 1; }
        else { new_dir = 0; new_c = c_anchor + 1; }

        // 盤面外エラーで落ちないように最低限のチェックをしてから移動
        if (new_r >= 0 && new_r < active.rows() && new_c >= 0 && new_c < active.cols()) {
            active(r_sub, c_sub) = NONE;
            active(new_r, new_c) = color_sub;
            puyo_dir = new_dir;
        }
    }

<<<<<<< HEAD
=======
    // 4つ以上連結したぷよを消去する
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

    // 再帰的に連結を調べる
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

>>>>>>> 2ea6a0b1cc2e4358545acd1c1ba650784d04a203
};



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
void display(const PuyoArray &puyo) {
    // 枠を描画
    draw_rectangle(1, 0, puyo.rows() + 2, puyo.cols() * 2 + 2, COLOR_PAIR(0));

    // 落下中ぷよ表示
    for (int r = 0; r < puyo.rows(); r++) {
        for (int c = 0; c < puyo.cols(); c++) {
switch (puyo(r, c)) {
            case NONE:
                attrset(COLOR_PAIR(0)); // 白（デフォルト）
                mvaddch(r + 2, c * 2 + 2, '.');
                break;
            case RED:
                attrset(COLOR_PAIR(1)); // 赤
                mvaddch(r + 2, c * 2 + 2, 'R');
                break;
            case BLUE:
                attrset(COLOR_PAIR(2)); // 青
                mvaddch(r + 2, c * 2 + 2, 'B');
                break;
            case GREEN:
                attrset(COLOR_PAIR(3)); // 緑
                mvaddch(r + 2, c * 2 + 2, 'G');
                break;
            case YELLOW:
                attrset(COLOR_PAIR(4)); // 黄
                mvaddch(r + 2, c * 2 + 2, 'Y');
                break;
            default:
                attrset(COLOR_PAIR(0)); // 白
                mvaddch(r + 2, c * 2 + 2, '?');
                break;
            }
        }
    }

    // 情報表示
    int count = 0;
    for (int r = 0; r < puyo.rows(); r++) {
        for (int c = 0; c < puyo.cols(); c++) {
            if (puyo(r, c) != NONE) {
                count++;
            }
        }
    }

    // 画面左上にスコアを表示（最初はぷよの数を表示するダミーコード）
    char msg[256];
    snprintf(msg, 256, "Score: %d", count);
    mvaddstr(0, 1, msg);

    refresh();
}

// ここから実行される
int main(int argc, char **argv) {
    prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY, 0, 0, 0);

    srand((unsigned int)time(NULL));
    // 画面の初期化
    initscr();

    // カラー属性を扱うための初期化
    start_color();

    // カラーの組み合わせを定義
    init_pair(0, COLOR_WHITE, COLOR_BLACK);
    init_pair(1, COLOR_RED, COLOR_BLACK);
    init_pair(2, COLOR_BLUE, COLOR_BLACK);
    init_pair(3, COLOR_GREEN, COLOR_BLACK);
    init_pair(4, COLOR_YELLOW, COLOR_BLACK);

    // キーを押しても画面に表示しない
    noecho();

    // キー入力を即座に受け付ける
    cbreak();
    curs_set(0);

    // キー入力受付方法指定
    keypad(stdscr, TRUE);

    // キー入力非ブロッキングモード
    timeout(0);

    PuyoArray active(12, 6);                          // 縦12マス✕横6マスで初期化
    PuyoArray stack(active.rows(), active.cols());    // activeと同じサイズで初期化

    // 最初のぷよ生成
    active.GeneratePuyo();
    
    // ★追加：プレイヤーが操作可能な状態かどうかのフラグ
    bool player_control = true; 

    int delay = 0;
    int waitCount = 6;

    // メイン処理ループ
    bool loop = true;
    while (loop) {
        // キー入力受付
        int ch = getch();

<<<<<<< HEAD
        // 入力キーごとの処理
        switch (ch) {
        case KEY_LEFT:
            active.MoveLeft(stack);
            break;
        case KEY_RIGHT:
            active.MoveRight(stack);
            break;
        case 'z':
        case 'Z':
            active.Rotate();
            break;
        case 'q':  // q or Q の入力で終了する
        case 'Q':
=======
        // ★変更：プレイヤー操作可能な時のみ移動や回転を受け付ける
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
                active.Rotate();
                break;
            default:
                break;
            }
        }
        
        // ★変更：qの終了処理は連鎖中でも常に受け付けるように分離
        if (ch == 'q' || ch == 'Q') {
>>>>>>> 2ea6a0b1cc2e4358545acd1c1ba650784d04a203
            loop = false;
            continue;
        }

    // 処理速度調整のためのif文
        if (delay % waitCount == 0) {
            // ぷよを下に移動
            active.MoveDown(stack);

            // 着地判定
            active.MoveLandedPuyo(stack);
            
<<<<<<< HEAD
            // 重要：画面上の active プヨが全て「着地（＝NONE）」した時だけ、新しく生成する
            if (active.count() == 0) {
                active.GeneratePuyo();
=======
            // 重要：画面上の active プヨが全て「着地（＝NONE）」した時だけ処理する
            if (active.count() == 0) {
                PuyoArray erased(stack.rows(), stack.cols());
                if (stack.ErasePuyo(erased) > 0) {
                    
                    // ★追加：連鎖が始まったので操作不可にする
                    player_control = false; 
                    
                    // ★追加：ぷよが消えた瞬間を画面に描画して少し待つ（講義資料のヒントより）
                    display(active | stack);
                    usleep(GMCLOCK * 5); 

                    // 削除された場合、空中に浮いているぷよをactiveに移動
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
                    // 何も消えなかったら新しいぷよを生成
                    active.GeneratePuyo();
                    
                    // ★追加：新しいぷよが出たので操作可能に戻す
                    player_control = true; 
                }
>>>>>>> 2ea6a0b1cc2e4358545acd1c1ba650784d04a203
            }
        }
        delay++;

        // 表示
        display(active | stack);

        // ゲームの進行速度を調整するためのスリープ
        usleep(GMCLOCK);
    }

    // 画面をリセット
    endwin();

    return 0;
}