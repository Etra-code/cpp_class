#include <stdio.h> 
#include <iostream>
class vector { 
public: 
    vector( ): num( 3 ) 
    {
        x = new int[ num ];
        std::cout << "Vector called" << std::endl;
    }
    ~vector( ){
        delete [] x;
        std::cout << "Vector destroyed" << std::endl;
    } 
    void print( ){
        for ( int i = 0; i < num; i++ ) 
            std::cout << x[ i ] << " "; 
        std::cout << std::endl;
    } 
    int num;
    int* x; 
    }; 

int main(int argc, char *argv[]) {
     vector v; 
     v.x[ 0 ] = 0; 
     v.x[ 1 ] = 1; 
     v.x[ 2 ] = 2; 
     v.print( ); 
     return 0; 
    }