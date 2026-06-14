#ifndef GARRAFA_H
#define GARRAFA_H

#include <mutex>

class Garrafa {
public:
    int id;       
    int u, v;     
    std::mutex mtx; 
    bool em_uso;  

    Garrafa(int i, int u, int v) : id(i), u(u), v(v), em_uso(false) {}
};

#endif