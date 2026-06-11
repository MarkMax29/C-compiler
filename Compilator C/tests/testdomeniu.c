//test1--redefinire
int x;
double x;

//test2--redef
struct Device {
    int id;
    double id;
};

//test3--vector fara dimensiune neacceptat ca variabila doar ca si param
int v[];

//test4
struct Person p;

//test5

int f(int n) {
    int n;
    return n;
}

//test6 

int scopeTest(int n) {
    int local;

    {
        int n;
        double local;
    }

    return n;
}

//test7 

double average(double arr[10], int n) {
    int i;
    double s;

    i = 0;
    s = 0;

    while (i < n) {
        double temp;
        temp = arr[i];
        s = s + temp;
        i = i + 1;
    }

    return s;
}

//test8 
int convert(double x) {
    int y;
    y = (int)x;
    return y;
}

double convertBack(int x) {
    double y;
    y = (double)x;
    return y;
}   

//test9


int x;
char c;
double d;
int v[10];
double values[5];

//test10
struct Point {
    int x;
    int y;
    double dist[3];
};

struct Point p;
struct Point points[4];