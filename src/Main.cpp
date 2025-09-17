#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <iomanip>
using namespace std;

struct Process {
    int pid;
    int llegada;
    int servicio;
    int inicio; 
    int fin;    
    int respuesta;
    int espera;
    int retorno;

    Process(int p=0,int l=0,int s=0)
      : pid(p), llegada(l), servicio(s), inicio(-1), fin(-1),
        respuesta(0), espera(0), retorno(0) {}
};

int read_int(const string &prompt, int min_val = numeric_limits<int>::min()) {
    int x;
    while (true) {
        cout << prompt;
        if (cin >> x) {
            if (x >= min_val) return x;
            cout << "Valor debe ser >= " << min_val << "\n";
        } else {
            cout << "Entrada inválida. Intenta de nuevo.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
}

string to_upper_copy(string s) {
    for (char &c: s) c = toupper(c);
    return s;
}

// ---------- Algoritmo FCFS ----------
void ejecutar_FCFS(vector<Process> &procs) {
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b){
        return a.llegada < b.llegada;
    });

    int tiempo = 0;
    for (auto &p : procs) {
        if (tiempo < p.llegada) tiempo = p.llegada; // CPU ociosa
        p.inicio = tiempo;
        p.fin = tiempo + p.servicio;
        p.respuesta = p.inicio - p.llegada;
        p.retorno = p.fin - p.llegada;
        p.espera = p.retorno - p.servicio;
        tiempo = p.fin;
    }
}

// ---------- Mostrar tabla ----------
void mostrar_tabla(const vector<Process> &procs) {
    cout << left << setw(6) << "PID" 
         << setw(10) << "Llegada" 
         << setw(10) << "Servicio"
         << setw(10) << "Inicio" 
         << setw(8)  << "Fin"
         << setw(12) << "Respuesta"
         << setw(10) << "Espera"
         << setw(10) << "Retorno"
         << "\n";
    cout << string(76, '-') << "\n";

    double prom_resp=0, prom_esp=0, prom_ret=0;
    for (const auto &p : procs) {
        cout << setw(6) << p.pid
             << setw(10) << p.llegada
             << setw(10) << p.servicio
             << setw(10) << p.inicio
             << setw(8)  << p.fin
             << setw(12) << p.respuesta
             << setw(10) << p.espera
             << setw(10) << p.retorno
             << "\n";
        prom_resp += p.respuesta;
        prom_esp  += p.espera;
        prom_ret  += p.retorno;
    }
    int n = procs.size();
    cout << "\nPromedios: "
         << "Respuesta=" << prom_resp/n 
         << ", Espera=" << prom_esp/n 
         << ", Retorno=" << prom_ret/n 
         << "\n";
}

int main() {
    cout << "Simulador SOI U01 - Paso 2: FCFS\n\n";

    int n = read_int("Número de procesos: ", 1);
    vector<Process> procs;
    for (int i = 0; i < n; ++i) {
        cout << "\n-- Proceso " << (i+1) << " --\n";
        int pid = read_int("PID (entero): ");
        int llegada = read_int("Llegada (tiempo entero >= 0): ", 0);
        int servicio = read_int("Servicio (CPU total requerido, entero >= 1): ", 1);
        procs.emplace_back(pid, llegada, servicio);
    }

    // Ejecutar FCFS
    ejecutar_FCFS(procs);

    cout << "\nSalida (tabla completa - FCFS):\n\n";
    mostrar_tabla(procs);

    cout << "\n(Paso 2 completado: FCFS implementado)\n";
    return 0;
}
