#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <queue>
using namespace std;

// -------------------------
// Estructuras y funciones CPU
// -------------------------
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
        return a.llegada < b.llegada;
    });

    int tiempo = 0;
    for (auto &p : procs) {
        if (tiempo < p.llegada) tiempo = p.llegada;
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
        return a.llegada < b.llegada;
    });

    int tiempo = 0;
    int n = procs.size();
    vector<bool> added(n, false);
    vector<Process *> listaListos;
    int completados = 0;

    while (completados < n) {
        for (int i = 0; i < n; i++) {
            if (!added[i] && procs[i].llegada <= tiempo) {
                listaListos.push_back(&procs[i]);
                added[i] = true;
            }
        }

        if (listaListos.empty()) {
            tiempo++;
            continue;
        }

        auto it = min_element(listaListos.begin(), listaListos.end(),
                              [](Process *a, Process *b) {
                                  return a->servicio < b->servicio;
                              });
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
        return a.llegada < b.llegada;
    });

    int tiempo = 0;
    int idx = 0, completados = 0;
    int n = procs.size();
    queue<Process *> cola;

    while (completados < n) {
        while (idx < n && procs[idx].llegada <= tiempo) {
            cola.push(&procs[idx]);
            idx++;
        }

        if (cola.empty()) {
            tiempo++;
            continue;
        }

        Process *p = cola.front();
        cola.pop();

        if (p->inicio == -1) p->inicio = tiempo;

        int uso = min(quantum, p->restante);
        p->restante -= uso;
        tiempo += uso;

        while (idx < n && procs[idx].llegada <= tiempo) {
            cola.push(&procs[idx]);
            idx++;
        }

        if (p->restante > 0) {
            cola.push(p);
        } else {
            p->fin = tiempo;
            p->respuesta = p->inicio - p->llegada;
            p->retorno = p->fin - p->llegada;
            p->espera = p->retorno - p->servicio;
            completados++;
        }
    }
}

// ---------- Mostrar tabla CPU ----------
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

    double prom_resp = 0, prom_esp = 0, prom_ret = 0;
    for (auto &p : procs) {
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
    int n = procs.size();
    if (n > 0) {
        cout << fixed << setprecision(2);
        cout << "\nPromedios: Respuesta=" << prom_resp / n
             << ", Espera=" << prom_esp / n
             << ", Retorno=" << prom_ret / n << "\n";
        cout.unsetf(ios::fixed);
    }
}

// -------------------------
// Estructuras y funciones MEMORIA
// -------------------------
struct Block {
    long inicio;
    long tam;
    bool libre;
    int pid; // -1 si libre

    Block(long i=0, long t=0, bool l=true, int p=-1)
        : inicio(i), tam(t), libre(l), pid(p) {}
};

vector<Block> init_mem(long total) {
    vector<Block> mem;
    mem.push_back(Block(0, total, true, -1));
    return mem;
}

// ---------- First-Fit ----------
bool first_fit(vector<Block> &mem, int pid, long tam) {
    for (size_t i = 0; i < mem.size(); i++) {
        if (mem[i].libre && mem[i].tam >= tam) {
            long sobrante = mem[i].tam - tam;
            mem[i].libre = false;
            mem[i].pid = pid;
            mem[i].tam = tam;
            if (sobrante > 0) {
                Block nuevo(mem[i].inicio + tam, sobrante, true, -1);
                mem.insert(mem.begin() + i + 1, nuevo);
            }
            return true;
        }
    }
    return false;
}

// ---------- Best-Fit ----------
bool best_fit(vector<Block> &mem, int pid, long tam) {
    int idx = -1;
    long mejor = numeric_limits<long>::max();

    for (size_t i = 0; i < mem.size(); i++) {
        if (mem[i].libre && mem[i].tam >= tam && mem[i].tam < mejor) {
            mejor = mem[i].tam;
            idx = i;
        }
    }

    if (idx == -1) return false; // no hay bloque suficiente

    long sobrante = mem[idx].tam - tam;
    mem[idx].libre = false;
    mem[idx].pid = pid;
    mem[idx].tam = tam;

    if (sobrante > 0) {
        Block nuevo(mem[idx].inicio + tam, sobrante, true, -1);
        mem.insert(mem.begin() + idx + 1, nuevo);
    }
    return true;
}

// Liberar memoria
void liberar(vector<Block> &mem, int pid) {
    for (auto &b : mem) {
        if (!b.libre && b.pid == pid) {
            b.libre = true;
            b.pid = -1;
        }
    }
    for (size_t i = 0; i + 1 < mem.size();) {
        if (mem[i].libre && mem[i+1].libre) {
            mem[i].tam += mem[i+1].tam;
            mem.erase(mem.begin() + i + 1);
        } else {
            i++;
        }
    }
}

// Mostrar memoria
void mostrar_memoria(const vector<Block> &mem) {
    cout << "\nEstado de la memoria:\n";
    cout << left << setw(8) << "Inicio"
         << setw(10) << "Tamaño"
         << setw(8) << "Libre"
         << setw(6) << "PID" << "\n";
    cout << string(36, '-') << "\n";
    for (auto &b : mem) {
        cout << setw(8) << b.inicio
             << setw(10) << b.tam
             << setw(8) << (b.libre ? "Si" : "No")
             << setw(6) << (b.libre ? -1 : b.pid)
             << "\n";
    }
}

// -------------------------
// Main
// -------------------------
int main() {
    cout << "Simulador SOI U01 - CPU y Memoria\n\n";

    // ---- CPU ----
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
    for (int i = 0; i < n; i++) {
        cout << "\n-- Proceso " << (i+1) << " --\n";
        int pid = read_int("PID (entero): ");
        int llegada = read_int("Llegada (>=0): ", 0);
        int servicio = read_int("Servicio (>=1): ", 1);
        procs.emplace_back(pid, llegada, servicio);
    }

    if (algoritmo == "FCFS") ejecutar_FCFS(procs);
    else if (algoritmo == "SPN") ejecutar_SPN(procs);
    else {
        int quantum = read_int("Quantum (>=1): ", 1);
        ejecutar_RR(procs, quantum);
    }

    cout << "\nSalida (tabla completa - " << algoritmo << "):\n\n";
    mostrar_tabla(procs);

    // ---- MEMORIA ----
    long memoria_total = read_int("\nTamaño total de memoria (bytes): ", 1);
    vector<Block> memoria = init_mem(memoria_total);

    string estrategia;
    while (true) {
        cout << "Selecciona estrategia de memoria (FF o BF): ";
        if (!(cin >> estrategia)) return 0;
        estrategia = to_upper_copy(estrategia);
        if (estrategia == "FF" || estrategia == "BF") break;
        cout << "Opción inválida.\n";
    }

    int m = read_int("Número de solicitudes de memoria: ", 0);
    for (int i = 0; i < m; i++) {
        cout << "\n-- Solicitud " << (i+1) << " --\n";
        int pid = read_int("PID del proceso: ");
        long tam = read_int("Tamaño solicitado: ", 1);
        bool ok;
        if (estrategia == "FF") ok = first_fit(memoria, pid, tam);
        else ok = best_fit(memoria, pid, tam);

        if (ok) cout << "Asignación OK\n";
        else cout << "Fallo de asignación\n";
        mostrar_memoria(memoria);
    }

    int liberar_pid = read_int("\nPID a liberar (o -1 para no liberar): ");
    if (liberar_pid != -1) {
        liberar(memoria, liberar_pid);
        mostrar_memoria(memoria);
    }

    return 0;
}
