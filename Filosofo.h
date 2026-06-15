#ifndef FILOSOFO_H
#define FILOSOFO_H

#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <algorithm>
#include "Garrafa.h"
#include "Arbitro.h"
#include "Config.h"

class Filosofo {
public:
    int id;
    int vezes_beber;
    std::vector<Garrafa*> garrafas_adjacentes;
    Arbitro* arbitro;

    
    double t_tranquilo_total = 0;
    double t_com_sede_total = 0;
    double t_bebendo_total = 0;

    Filosofo(int id, int vezes, Arbitro* arb) : id(id), vezes_beber(vezes), arbitro(arb) {}

    void rotina() {
        std::random_device rd;
        std::mt19937 gen(rd() + id); 
        int n = garrafas_adjacentes.size();

        for (int iter = 0; iter < vezes_beber; iter++) {

            // ESTADO 1: TRANQUILO (0 a N segundos)

            std::uniform_int_distribution<> dist_tranquilo(0, n);
            int tempo_tranquilo = dist_tranquilo(gen);
            
            auto start_t = std::chrono::steady_clock::now();
            std::this_thread::sleep_for(std::chrono::seconds(tempo_tranquilo));
            auto end_t = std::chrono::steady_clock::now();
            t_tranquilo_total += std::chrono::duration<double>(end_t - start_t).count();

            // ESTADO 2: COM SEDE (Sorteio e Espera)
            int min_garrafas = std::min(2, n);
            std::uniform_int_distribution<> dist_garrafas(min_garrafas, n);
            int num_escolhidas = dist_garrafas(gen);

            std::vector<Garrafa*> escolhidas = garrafas_adjacentes;
            std::shuffle(escolhidas.begin(), escolhidas.end(), gen);
            escolhidas.resize(num_escolhidas);

            auto start_s = std::chrono::steady_clock::now();

            if (solucao_atual == HIERARQUIA) {
                // Solução 1: Ordenação por ID evita contenção cruzada e Deadlock
                std::sort(escolhidas.begin(), escolhidas.end(), [](Garrafa* a, Garrafa* b) {
                    return a->id < b->id;
                });
                for (auto* g : escolhidas) g->mtx.lock();
            } else {
                // Solução 2: Pede permissão ao árbitro
                arbitro->pegar_garrafas(id, escolhidas);
            }

            auto end_s = std::chrono::steady_clock::now();
            t_com_sede_total += std::chrono::duration<double>(end_s - start_s).count();

            // ESTADO 3: BEBENDO (Fixo em 1 segundo)
            auto start_b = std::chrono::steady_clock::now();
            std::this_thread::sleep_for(std::chrono::seconds(1));
            auto end_b = std::chrono::steady_clock::now();
            t_bebendo_total += std::chrono::duration<double>(end_b - start_b).count();

            if (solucao_atual == HIERARQUIA) {
                for (auto* g : escolhidas) g->mtx.unlock();
            } else {
                arbitro->soltar_garrafas(id, escolhidas);
            }
        }
    }
};

#endif