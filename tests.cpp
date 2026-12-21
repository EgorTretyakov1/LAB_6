#define LAB_TEST
#include "lab3.cpp"
#include <iostream>
int main(){
    int failed=0;
    auto test=[&](string name,auto calc,string expected){
        string actual;
        try {
            ostringstream out;
            out<<fixed<<setprecision(6)<<calc();
            actual=out.str();
        } catch(const exception& e){actual=e.what();}
        cout<<name<<"|"<<expected<<"|"<<actual<<endl;
        failed+=actual!=expected;
    };
    double pi=acos(-1.);
    test("L 0 0 0",[]{return linear(0,0,0);},"3.464102");
    test("L pi/6 0 2",[&]{return linear(pi/6,0,2);},"11.272727");
    test("L pi/6 0 -2",[&]{return linear(pi/6,0,-2);},"11.272727");
    test("L 1 1 sqrt(15)",[]{return linear(1,1,sqrt(15));},"denominator");
    test("B 1 2 square",[]{return branch(1,2,1);},"2.386294");
    test("B -1 -1 exp",[]{return branch(-1,-1,2);},"0.367879");
    test("B -1 2 square",[]{return branch(-1,2,1);},"-0.864261");
    test("B 1 -2 square",[]{return branch(1,-2,1);},"-0.864261");
    test("B 0 -2 cos",[]{return branch(0,-2,0);},"-8.000000");
    test("B 1 0 cos",[]{return branch(1,0,0);},"y");
    test("B -1 -2 cos",[]{return branch(-1,-2,0);},"log");
    test("B sqrt(pi/2) -1 square",[&]{return branch(sqrt(pi/2),-1,1);},"tan");
    test("B 800 1 exp",[]{return branch(800,1,2);},"overflow");
    test("1,5",[]{return number(L"1,5");},"1.500000");
    test("1.5",[]{return number(L"1.5");},"1.500000");
    test("2abc",[]{return number(L"2abc");},"input");
    test("empty",[]{return number(L"");},"input");
    return failed;
}
