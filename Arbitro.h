#ifndef ARBITRO_H
#define ARBITRO_H

#include <mutex>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "Garrafa.h"

class Arbitro {
private:
    struct Pedido {
        int id_filosofo;
        std::vector<Garrafa*> garrafas;
    };

    std::mutex mtx;
    std::condition_variable cv;
    int total_filosofos;
    int filosofos_bebendo;
    std::vector<Pedido> fila_espera;

public:
    void init(int total) {
        total_filosofos = total;
        filosofos_bebendo = 0;
        fila_espera.clear();
    }

    void pegar_garrafas(int id_filosofo, std::vector<Garrafa*>& escolhidas) {
        std::unique_lock<std::mutex> lock(mtx);
        
        // Registra o pedido na fila (mantém ordem de chegada FIFO)
        fila_espera.push_back({id_filosofo, escolhidas});
        
        cv.wait(lock, [&]() {
            // 1. O Árbitro garante que no máximo N-1 tentem beber (evitar gargalo total)
            if (filosofos_bebendo >= total_filosofos - 1) return false;
            
            // 2. Verifica se as garrafas estão em uso
            for (auto* g : escolhidas) {
                if (g->em_uso) return false;
            }
            
            // 3. Prevenção de Starvation: Verifica se há alguém mais antigo na fila
            // que quer as mesmas garrafas. Se sim, este filósofo espera a vez do mais antigo.
            for (const auto& pedido : fila_espera) {
                if (pedido.id_filosofo == id_filosofo) break; // Chegou na sua própria vez
                
                for (auto* g_alheia : pedido.garrafas) {
                    for (auto* g_minha : escolhidas) {
                        if (g_alheia->id == g_minha->id) return false; // Conflito com pedido mais antigo
                    }
                }
            }
            
            return true;
        });
        
        // Remove o próprio pedido da fila de espera, pois foi atendido
        fila_espera.erase(
            std::remove_if(fila_espera.begin(), fila_espera.end(), 
                           [id_filosofo](const Pedido& p) { return p.id_filosofo == id_filosofo; }), 
            fila_espera.end()
        );
        
        filosofos_bebendo++;
        for (auto* g : escolhidas) g->em_uso = true;
    }

    void soltar_garrafas(int id_filosofo, std::vector<Garrafa*>& escolhidas) {
        std::unique_lock<std::mutex> lock(mtx);
        filosofos_bebendo--;
        for (auto* g : escolhidas) g->em_uso = false;
        
        // Notifica todos para que verifiquem a fila novamente
        cv.notify_all();
    }
};

#endif