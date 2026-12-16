#include "captura.hpp"
#include "ui.hpp"
#include "sjf.hpp"
#include "priority.hpp"
#include "rr.hpp"
#include "mlq.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <exception>
#include <algorithm>
#include <limits>

namespace{
  constexpr double EPS = 1e-9;
  constexpr double MIN_TIEMPO = 0.001;
  constexpr double MAX_RAFAGA = 20.0;
  constexpr double MAX_LLEGADA = 60.0;
  constexpr double MAX_QUANTUM = 1.0;
  constexpr double MAX_TIEMPO = 120.0;
  constexpr double MAX_BLOQUES = 10000;

  Procesos* findByPid(std::vector<Procesos>& v, int pid){
    for(auto& p : v) if(p.pid == pid) return &p;
    return nullptr;
  }

  bool cargaValida(const std::vector<Procesos>& base, double quantum){
    if(!std::isfinite(quantum) || quantum <= EPS) return false;
    double bloques = 0.0;
    double total = 0.0;
    double llegada = 0.0;
    for(const auto& p : base){
      if(!std::isfinite(p.rafaga) || p.rafaga < 1e-6 ||
         !std::isfinite(p.tiempo_Llegada) || p.tiempo_Llegada < 0.0)
        return false;
      bloques += std::ceil(p.rafaga / quantum) + 1.0;
      total += p.rafaga;
      llegada = std::max(llegada, p.tiempo_Llegada);
    }
    return bloques <= MAX_BLOQUES && total + llegada <= MAX_TIEMPO;
  }
}

int main(){
  std::vector<Procesos> base;
  std::cout << "Capturando procesos reales (/proc) con delta 2000 ms...\n";
  try{
    base = CapturaProcesos::captura(2000.0);
  }catch(const std::exception& e){
    std::cerr << "Error en captura: " << e.what() << "\n";
  }

  if(base.empty()){
    std::cout << "No se capturaron procesos. Cargando set de prueba.\n";
    base = {
      {101, "chrome", 'R', 5.0, 0.0, 10, 0},
      {102, "firefox", 'S', 3.0, 1.0, 15, 0},
      {103, "bash", 'S', 2.0, 2.0, 20, 0},
      {104, "vim", 'D', 1.0, 3.0, 5, 0},
      {105, "gcc", 'R', 4.0, 4.0, 12, 0},
    };
  }
  std::cout << "Procesos base cargados: " << base.size() << "\n";

  double quantum_rr = 0.1;
double quantum_mlq = 0.1;

  while(std::cin){
    UI::printHeader("TABLA BASE");
    UI::printBaseTable(base);

    if(cargaValida(base, quantum_rr) && cargaValida(base, quantum_mlq)){
      try{
        SJF sjf;
        Priority prio;
        RR rr(quantum_rr);
        MLQ mlq(quantum_mlq);

        auto r_sjf = sjf.simular(base);
        auto r_prio = prio.simular(base);
        auto r_rr = rr.simular(base);
        auto r_mlq = mlq.simular(base);

        UI::printResult("SJF (No Apropiativo)", r_sjf, false);
        UI::printGantt(r_sjf);
        UI::printResult("Priority (No Apropiativo)", r_prio, false, true);
        UI::printGantt(r_prio);
        UI::printResult("RR (Apropiativo)", r_rr, true);
        UI::printGantt(r_rr);
        UI::printResult("MLQ (Multilevel Queue)", r_mlq, true, false, true);
        UI::printGantt(r_mlq, true);
      }catch(const std::exception& e){
        std::cerr << "Error en simulacion: " << e.what() << "\n";
      }
    }else{
      std::cout << "Simulacion omitida: carga o quantum fuera de los limites.\n"
                << "Modifique los procesos o aumente el quantum.\n";
    }

    UI::printMenu();
    int opt;
    if(!UI::leerEntero("", 1, 6, opt)) break;
    if(opt == 6) break;

    switch(opt){
      case 1:{
        Procesos p{};
        if(!UI::leerEntero("PID: ", 1, std::numeric_limits<int>::max(), p.pid)) break;
        if(findByPid(base, p.pid)){
          std::cout << "PID ya existe.\n";
          break;
        }
        if(!UI::leerNombre(p.nombre)) break;
        p.estado = 'R';
        if(!UI::leerTiempo("Rafaga (s): ", MIN_TIEMPO, MAX_RAFAGA, p.rafaga)) break;
        if(!UI::leerTiempo("Llegada (s): ", 0.0, MAX_LLEGADA, p.tiempo_Llegada)) break;
        if(!UI::leerEntero("PR [0-39]: ", 0, 39, p.prioridad)) break;
        base.push_back(p);
        std::cout << "Proceso agregado.\n";
        break;
      }
      case 2:{
        int pid;
        if(!UI::leerEntero("PID a eliminar: ", 1, std::numeric_limits<int>::max(), pid)) break;
        auto it = std::find_if(base.begin(), base.end(),
          [pid](const Procesos& p){ return p.pid == pid; });
        if(it == base.end()) std::cout << "PID no encontrado.\n";
        else{
          base.erase(it);
          std::cout << "Eliminado.\n";
        }
        break;
      }
      case 3:{
        int pid;
        if(!UI::leerEntero("PID a modificar: ", 1, std::numeric_limits<int>::max(), pid)) break;
        Procesos* p = findByPid(base, pid);
        if(!p){ std::cout << "PID no encontrado.\n"; break; }
        int sub;
        if(!UI::leerEntero("1) Rafaga 2) Llegada: ", 1, 2, sub)) break;
        if(sub == 1){
          if(!UI::leerTiempo("Nueva Rafaga (s): ", MIN_TIEMPO, MAX_RAFAGA, p->rafaga)) break;
        }else{
          if(!UI::leerTiempo("Nueva Llegada (s): ", 0.0, MAX_LLEGADA, p->tiempo_Llegada)) break;
        }
        std::cout << "Proceso modificado.\n";
        break;
      }
      case 4:{
        int pid;
        if(!UI::leerEntero("PID: ", 1, std::numeric_limits<int>::max(), pid)) break;
        Procesos* p = findByPid(base, pid);
        if(!p){ std::cout << "PID no encontrado.\n"; break; }
        if(!UI::leerEntero("Nuevo PR [0-39]: ", 0, 39, p->prioridad)) break;
        std::cout << "Prioridad modificada.\n";
        break;
      }
      case 5:{
        std::cout << "Quantum actual RR=" << quantum_rr
                  << " MLQ=" << quantum_mlq << "\n";
        double nuevo_rr;
        if(!UI::leerTiempo("Nuevo quantum RR: ", MIN_TIEMPO, MAX_QUANTUM, nuevo_rr)) break;
        double nuevo_mlq;
        if(!UI::leerTiempo("Nuevo quantum MLQ: ", MIN_TIEMPO, MAX_QUANTUM, nuevo_mlq)) break;
        if(!cargaValida(base, nuevo_rr) || !cargaValida(base, nuevo_mlq)){
          std::cout << "Configuracion fuera de los limites. Quantum sin cambios.\n";
          break;
        }
        quantum_rr = nuevo_rr;
        quantum_mlq = nuevo_mlq;
        std::cout << "Quantum modificado.\n";
        break;
      }
    }
  }
  if(!std::cin){
    std::cout << "\nFin de entrada.\n";
  }
  std::cout << "Saliendo.\n";
  return 0;
}