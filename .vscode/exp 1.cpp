#include <iostream>
using namespace std;
int main() 
{
    int a, b;  
    cout << "Enter two numbers: "<<endl; 
    cin >> a >> b;  
    try { 
        if (b == 0) 
        throw 1; 


        float div = (float)a / b;

        if (div < 0)
        throw 'e';
        cout << "Division = " << div;
     }
     catch (int) 
     { 
        cout << "Exception: Division by zero"; 
    } 
     catch (char) 
     { 
        cout << "Exception: Negative result"; 
     }  
     return 0; 
}