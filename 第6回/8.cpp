#include <iostream>

class vector
{
protected:
    int num;
    int* x;

public:
    // コンストラクタ
    vector() : num(0), x(nullptr) {}
    
    vector(int n) : num(n) 
    {
        x = new int[num];
        for (int i = 0; i < num; i++) x[i] = 0;
    }

    // デストラクタ
    virtual ~vector() 
    {
        if (x != nullptr) delete [] x;
    }

    virtual void print() const 
    {
        if (num == 0) {
            std::cout << "Empty" << std::endl;
        } else {
            for (int i = 0; i < num; i++) {
                std::cout << x[i] << " ";
            }
            std::cout << std::endl;
        }
    }
};


class matrix : public vector
{
protected:
    int num1; // 行数 (r)
    int num2; // 列数 (c)

public:
    // 親(vector)のコンストラクタを呼び出して初期化
    matrix(int r, int c) : vector(r * c), num1(r), num2(c) {}

    // () 演算子のオーバーロード
    int& operator()(int r, int c) { return x[c + r * num2]; }
    const int& operator()(int r, int c) const { return x[c + r * num2]; }

    void print() const override 
    {
        for (int r = 0; r < num1; r++) 
        {
            for (int c = 0; c < num2; c++) 
            {
                std::cout << (*this)(r, c) << " "; 
            }
            std::cout << std::endl; // 1行ごとに改行
        }
    }
};

void print(const vector &v) 
{
    // 受け取ったオブジェクトの print() を呼び出す
    v.print(); 
}

int main()
{

    matrix m(3, 3);
    
    m(0, 0) = m(1, 1) = m(2, 2) = 1;

    std::cout << "--- 仮想関数を利用した print 呼び出し ---" << std::endl;
    
    print(m);

    return 0;
}