#ifndef ARBITRO_H
#define ARBITRO_H

#include <mutex>
#include <condition_variable>
#include <vector>
#include "Garrafa.h"

class Arbitro {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int total_filosofos;
    int filosofos_bebendo;

public:
    void init(int total) {
        total_filosofos = total;
        filosofos_bebendo = 0;
    }

    void pegar_garrafas(std::vector<Garrafa*>& escolhidas) {
        std::unique_lock<std::mutex> lock(mtx);
        
        
        cv.wait(lock, [&]() {
            if (filosofos_bebendo >= total_filosofos - 1) return false;
            for (auto* g : escolhidas) {
                if (g->em_uso) return false;
            }
            return true;
        });
        
        filosofos_bebendo++;
        for (auto* g : escolhidas) g->em_uso = true;
    }

    void soltar_garrafas(std::vector<Garrafa*>& escolhidas) {
        std::unique_lock<std::mutex> lock(mtx);
        filosofos_bebendo--;
        for (auto* g : escolhidas) g->em_uso = false;
        
        
        cv.notify_all();
    }
};

#endif