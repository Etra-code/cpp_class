#include <stdio.h> 
#include <iostream>
class vector { 
public: 
    vector(): num( 0 ) , x( nullptr )
    {
        x = new int[ num ];
        std::cout << "Vector called" << std::endl;
    }

    vector( int n ): num( n ) 
    {
        x = new int[ num ];
        for ( int i = 0; i < num; i++ ) 
            x[ i ] = 0;
        std::cout << "Vector called" << std::endl;
    }

    vector(const vector &v) : num(v.num) 
    {    
        x = new int[num]; 
    for (int i = 0; i < num; i++) 
    {
        x[i] = v.x[i]; 
    }
    }
    
    ~vector( ){
        delete [] x;
        std::cout << "Vector destroyed" << std::endl;
    } 
    void print( )const{
        if ( x == nullptr ) {
            std::cout << "Vector is Empty" << std::endl;
            return;
        }
        for ( int i = 0; i < num; i++ ) 
            std::cout << x[ i ] << " "; 
        std::cout << std::endl;
    }


    int& operator[](int index) 
    {
        return x[index];
    }


    const int& operator[](int index) const 
    {
        return x[index];
    }
    
    const vector operator+(const vector &v) const 
    {
        vector result(num); 
        for (int i = 0; i < num; i++) 
        {
            result.x[i] = this->x[i] + v.x[i]; 
        }
        return result; 
    }


    const vector operator-(const vector &v) const 
    {
        vector result(num);
        for (int i = 0; i < num; i++) 
        {
            result.x[i] = this->x[i] - v.x[i]; 
        }
        return result;
    }

    void operator=(const vector &v) 
    {
        if (x != nullptr) 
        {
            delete [] x;
        }

        num = v.num;
        x = new int[num];

        for (int i = 0; i < num; i++) 
        {
            x[i] = v.x[i];
        }
    }
private:
    int num;
    int* x; 
};

int main(int argc, char *argv[]) { 
    const vector v1( 3 ), v2=v1;
    v1.print( ); 
    v2.print( ); 
    return 0; 
}
