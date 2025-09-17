// src/main.cpp
#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <queue>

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
    int restante;

    Process(int p = 0, int l = 0, int s = 0)
        : pid(p), llegada(l), servicio(s), inicio(-1), fin(-1),
          respuesta(0), espera(0), retorno(0), restante(s) {}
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
    for (char &c : s) c = toupper(c);
    return s;
}

// ---------- Algoritmo FCFS ----------
void ejecutar_FCFS(vector<Process> &procs) {
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.llegada != b.llegada) return a.llegada < b.llegada;
        return a.pid < b.pid;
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

// ---------- Algoritmo SPN (SJF no expropiativo) ----------
void ejecutar_SPN(vector<Process> &procs) {
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.llegada != b.llegada) return a.llegada < b.llegada;
        return a.servicio < b.servicio;
    });

    int tiempo = 0;
    int n = (int)procs.size();
    vector<bool> added(n, false);
    vector<Process *> listaListos;
    int completados = 0;

    while (completados < n) {
        // añadir procesos que ya llegaron y no fueron añadidos
        for (int i = 0; i < n; ++i) {
            if (!added[i] && procs[i].llegada <= tiempo) {
                listaListos.push_back(&procs[i]);
                added[i] = true;
            }
        }

        if (listaListos.empty()) {
            // si no hay listos, avanzar hasta la próxima llegada
            int nextArrival = numeric_limits<int>::max();
            for (int i = 0; i < n; ++i)
                if (!added[i]) nextArrival = min(nextArrival, procs[i].llegada);
            if (nextArrival == numeric_limits<int>::max()) break;
            tiempo = max(tiempo + 1, nextArrival);
            continue;
        }

        // elegir el proceso con menor tiempo de servicio
        auto it = min_element(listaListos.begin(), listaListos.end(),
                              [](Process *a, Process *b) { return a->servicio < b->servicio; });

        Process *p = *it;
        listaListos.erase(it);

        p->inicio = max(tiempo, p->llegada);
        p->fin = p->inicio + p->servicio;
        p->respuesta = p->inicio - p->llegada;
        p->retorno = p->fin - p->llegada;
        p->espera = p->retorno - p->servicio;

        tiempo = p->fin;
        completados++;
    }
}

// ---------- Algoritmo Round Robin ----------
void ejecutar_RR(vector<Process> &procs, int quantum) {
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.llegada != b.llegada) return a.llegada < b.llegada;
        return a.pid < b.pid;
    });

    int n = (int)procs.size();
    int tiempo = 0;
    int idx = 0;
    int completados = 0;
    queue<Process *> cola;

    while (completados < n) {
        // agregar procesos que llegan hasta el tiempo actual
        while (idx < n && procs[idx].llegada <= tiempo) {
            cola.push(&procs[idx]);
            idx++;
        }

        if (cola.empty()) {
            // si no hay procesos listos, avanzar al siguiente arribo
            if (idx < n) tiempo = procs[idx].llegada;
            else break;
            continue;
        }

        Process *p = cola.front();
        cola.pop();

        if (p->inicio == -1) p->inicio = tiempo; // primera vez que obtiene CPU

        int uso = min(quantum, p->restante);
        p->restante -= uso;
        tiempo += uso;

        // añadir procesos que arribaron mientras este proceso corría
        while (idx < n && procs[idx].llegada <= tiempo) {
            cola.push(&procs[idx]);
            idx++;
        }

        if (p->restante > 0) {
            // vuelve a la cola
            cola.push(p);
        } else {
            // terminó
            p->fin = tiempo;
            p->respuesta = p->inicio - p->llegada;
            p->retorno = p->fin - p->llegada;
            p->espera = p->retorno - p->servicio;
            completados++;
        }
    }
}

// ---------- Mostrar tabla ----------
void mostrar_tabla(const vector<Process> &procs) {
    cout << left << setw(6) << "PID"
         << setw(10) << "Llegada"
         << setw(10) << "Servicio"
         << setw(10) << "Inicio"
         << setw(8) << "Fin"
         << setw(12) << "Respuesta"
         << setw(10) << "Espera"
         << setw(10) << "Retorno"
         << "\n";
    cout << string(76, '-') << "\n";

    double prom_resp = 0.0, prom_esp = 0.0, prom_ret = 0.0;
    int n = (int)procs.size();
    for (const auto &p : procs) {
        cout << setw(6) << p.pid
             << setw(10) << p.llegada
             << setw(10) << p.servicio
             << setw(10) << p.inicio
             << setw(8) << p.fin
             << setw(12) << p.respuesta
             << setw(10) << p.espera
             << setw(10) << p.retorno
             << "\n";
        prom_resp += p.respuesta;
        prom_esp += p.espera;
        prom_ret += p.retorno;
    }

    if (n > 0) {
        cout << fixed << setprecision(2);
        cout << "\nPromedios: "
             << "Respuesta=" << (prom_resp / n)
             << ", Espera=" << (prom_esp / n)
             << ", Retorno=" << (prom_ret / n)
             << "\n";
        cout.unsetf(ios::fixed);
    }
}

int main() {
    cout << "Simulador SOI U01 - FCFS, SPN y RR (corregido)\n\n";

    string algoritmo;
    while (true) {
        cout << "Selecciona algoritmo (FCFS, SPN o RR): ";
        if (!(cin >> algoritmo)) return 0;
        algoritmo = to_upper_copy(algoritmo);
        if (algoritmo == "FCFS" || algoritmo == "SPN" || algoritmo == "RR") break;
        cout << "Opción inválida.\n";
    }

    int n = read_int("Número de procesos: ", 1);
    vector<Process> procs;
    for (int i = 0; i < n; ++i) {
        cout << "\n-- Proceso " << (i + 1) << " --\n";
        int pid = read_int("PID (entero): ");
        int llegada = read_int("Llegada (>=0): ", 0);
        int servicio = read_int("Servicio (>=1): ", 1);
        procs.emplace_back(pid, llegada, servicio);
    }

    if (algoritmo == "FCFS") {
        ejecutar_FCFS(procs);
    } else if (algoritmo == "SPN") {
        ejecutar_SPN(procs);
    } else { // RR
        int quantum = read_int("Quantum (>=1): ", 1);
        ejecutar_RR(procs, quantum);
    }

    cout << "\nSalida (tabla completa - " << algoritmo << "):\n\n";
    mostrar_tabla(procs);

    return 0;
}
