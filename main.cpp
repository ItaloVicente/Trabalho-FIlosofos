#include <iostream>
#include <vector>
#include <thread>
#include <fstream>
#include <sstream>
#include <iomanip>
#include "Config.h"
#include "Garrafa.h"
#include "Arbitro.h"
#include "Filosofo.h"

using namespace std;

TipoSolucao solucao_atual = HIERARQUIA;

// Função para converter o .txt na Matriz de Adjacência
vector<vector<int>> ler_matriz(const string& filename) {
    vector<vector<int>> matriz;
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Erro ao abrir o arquivo " << filename << endl;
        exit(1);
    }

    string linha;
    while (getline(file, linha)) {
        if (linha.empty()) continue;
        vector<int> linha_matriz;
        stringstream ss(linha);
        string token;
        while (getline(ss, token, ',')) {
            linha_matriz.push_back(stoi(token));
        }
        matriz.push_back(linha_matriz);
    }
    return matriz;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Como usar: " << argv[0] << " <matriz.txt> <algoritmo (1=Hierarquia, 2=Arbitro)>\n";
        return 1;
    }

    string arquivo = argv[1];
    solucao_atual = (stoi(argv[2]) == 2) ? ARBITRO : HIERARQUIA;

    vector<vector<int>> M = ler_matriz(arquivo);
    int num_filosofos = M.size();
    
    // Regra do PDF: 6 vezes para grafos menores, 3 vezes para o grafo de 12 nós.
    int vezes_beber = (num_filosofos > 6) ? 3 : 6;

    Arbitro arbitro_global;
    arbitro_global.init(num_filosofos);

    vector<Filosofo*> filosofos;
    vector<Garrafa*> garrafas;

    // 1. Instancia os Filósofos
    for (int i = 0; i < num_filosofos; i++) {
        filosofos.push_back(new Filosofo(i, vezes_beber, &arbitro_global));
    }

    // 2. Instancia as Garrafas baseadas nas conexões da Matriz de Adjacência M[i][j] = 1
    int garrafa_id = 0;
    for (int i = 0; i < num_filosofos; i++) {
        for (int j = i + 1; j < num_filosofos; j++) {
            if (M[i][j] == 1) {
                Garrafa* g = new Garrafa(garrafa_id++, i, j);
                garrafas.push_back(g);
                filosofos[i]->garrafas_adjacentes.push_back(g);
                filosofos[j]->garrafas_adjacentes.push_back(g);
            }
        }
    }

    cout << "\nIniciando Simulacao do Bar dos Filosofos...\n";
    cout << "Filosofos (Vertices): " << num_filosofos << " | Garrafas (Arestas): " << garrafas.size() << "\n";
    cout << "Metodo Antideadlock : " << (solucao_atual == HIERARQUIA ? "Ordem Numerica das Garrafas" : "Arbitro Central") << "\n\n";

    auto start_global = chrono::steady_clock::now();

    // 3. Dispara as Threads
    vector<thread> threads;
    for (int i = 0; i < num_filosofos; i++) {
        threads.push_back(thread(&Filosofo::rotina, filosofos[i]));
    }

    // 4. Aguarda fim da simulação (Join)
    for (auto& t : threads) {
        t.join();
    }

    auto end_global = chrono::steady_clock::now();
    double tempo_total = chrono::duration<double>(end_global - start_global).count();

    // 5. Exibe os tempos para avaliação do professor
    cout << "========================================\n";
    cout << "RELATORIO FINAL (ESTATISTICAS DE STARVATION)\n";
    cout << "========================================\n";
    cout << fixed << setprecision(3);
    
    double soma_espera = 0;
    for (auto* f : filosofos) {
        double espera_media = f->t_com_sede_total / f->vezes_beber;
        soma_espera += espera_media;
        
        cout << "Filosofo [" << f->id << "] (Arestas: " << f->garrafas_adjacentes.size() << ")\n"
             << "  > T. Tranquilo: " << f->t_tranquilo_total << " s\n"
             << "  > T. Com Sede : " << f->t_com_sede_total << " s\n"
             << "  > T. Bebendo  : " << f->t_bebendo_total << " s\n"
             << "  > Espera Media: " << espera_media << " s/rodada\n\n";
    }

    cout << "-> Tempo Total Real : " << tempo_total << " s\n";
    cout << "-> Espera Media Sist: " << soma_espera / num_filosofos << " s\n";

    for (auto* f : filosofos) delete f;
    for (auto* g : garrafas) delete g;

    return 0;
}