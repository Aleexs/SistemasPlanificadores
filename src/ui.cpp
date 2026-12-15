#include "ui.hpp"
#include <iostream>
#include <iomanip>
#include <limits>
#include <string>

namespace UI{

  void printHeader(const std::string& text){
    std::cout << "\n================ " << text << " ================\n";
  }

  void printBaseTable(const std::vector<Procesos>& procs){
    std::cout << std::left
        << std::setw(8) << "PID"
        << std::setw(22) << "Nombre"
        << std::setw(10) << "Rafaga"
        << std::setw(10) << "Llegada"
        << std::setw(6) << "PR"
        << "\n" << std::string(56, '-') << "\n";
    for(const auto& p : procs){
      std::cout << std::left
          << std::setw(8) << p.pid
          << std::setw(22) << p.nombre.substr(0, 21)
          << std::setw(10) << std::fixed << std::setprecision(2)
                  << p.rafaga
          << std::setw(10) << p.tiempo_Llegada
          << std::setw(6) << p.prioridad
          << "\n";
    }
  }

  void printResult(const std::string& title,
          const SchedulingResultado& r,
          bool apropiativo,
          bool mostrar_prioridad,
          bool mostrar_mlq){
    printHeader(title);

    std::cout << std::left
        << std::setw(8) << "PID"
        << std::setw(18) << "Nombre";
    if(mostrar_prioridad) std::cout << std::setw(5) << "PR";
    if(mostrar_mlq) std::cout << std::setw(3) << "Q";
    std::cout << std::setw(8) << "Burst"
        << std::setw(8) << "Lleg"
        << std::setw(8) << "Ini"
        << std::setw(8) << "Fin"
        << std::setw(8) << "Wait"
        << std::setw(8) << "TAT";
    if(apropiativo){
      std::cout << std::setw(8) << "RT"
          << std::setw(6) << "Segs"
          << std::setw(6) << "Pre";
    }
    std::cout << "\n";

    int width = 74
        +(mostrar_prioridad ? 5 : 0)
        +(mostrar_mlq ? 3 : 0)
        +(apropiativo ? 20 : 0);
    std::cout << std::string(width, '-') << "\n";

    for(const auto& p : r. procesos){
      if(p.segmentos == 0) continue;

      int queue_of_p = -1;
      if(mostrar_mlq){
        for(const auto& g : r.gantt){
          if(g.pid == p.pid){ queue_of_p = g.queue; break; }
        }
      }

      std::cout << std::left
          << std::setw(8) << p.pid
          << std::setw(18) << p.nombre.substr(0, 17);
      if(mostrar_prioridad) std::cout << std::setw(5) << p.prioridad;
      if(mostrar_mlq) std::cout << std::setw(3)
                    <<(queue_of_p >= 0
                        ? std::to_string(queue_of_p)
                        : "-");
      std::cout << std::setw(8) << std::fixed << std::setprecision(2)
                    << p.rafaga
          << std::setw(8) << p.tiempo_Llegada
          << std::setw(8) << p.tiempo_Inicio
          << std::setw(8) << p.tiempo_Fin
          << std::setw(8) << p.tiempo_Espera
          << std::setw(8) << p.turnaround_tiempo;
      if(apropiativo){
        std::cout << std::setw(8) << p.tiempo_Respuesta
            << std::setw(6) << p.segmentos
            << std::setw(6) << p.preemptions;
      }
      std::cout << "\n";
    }

    std::cout << std::fixed << std::setprecision(2)
        << "Promedio Wait: " << r.prom_tiempo_Espera
        << " | Promedio TAT: " << r.prom_turnaround_tiempo
        << " | CPU Idle: " << r.cpu_idle_tiempo << "\n";
  }

  void printGantt(const SchedulingResultado& r, bool mostrar_mlq){
    std::cout << "Gantt: ";
    for(const auto& g : r.gantt){
      std::cout << "[" << std::fixed << std::setprecision(2)
          << g.inicio << "-" << g.final << "] ";
      if(g.pid == -1){
        std::cout << "<Idle> ";
      } else{
        if(mostrar_mlq)
          std::cout << "Q" << g.queue << ":";
        std::cout << "P" << g.pid << "(" << g.nombre << ") ";
      }
    }
    std::cout << "\n";
  }

  void printMenu(){
    std::cout << "\n=========== MENU ===========\n"
        << "1. Agregar proceso\n"
        << "2. Eliminar proceso\n"
        << "3. Modificar datos base(Burst / Llegada)\n"
        << "4. Modificar PR(Priority)\n"
        << "5. Modificar Quantum(RR / MLQ)\n"
        << "6. Salir\n"
        << "Opcion: ";
  }

  int leerInt(const std::string& prompt){
    int v;
    while(true){
      std::cout << prompt;
      if(std::cin >> v) return v;
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      std::cout << "Entrada invalida. Reintente.\n";
    }
  }

  double leerDouble(const std::string& prompt){
    double v;
    while(true){
      std::cout << prompt;
      if(std::cin >> v) return v;
      std::cin.clear();
      std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
      std::cout << "Entrada invalida. Reintente.\n";
    }
  }

  std::string leerLine(const std::string& prompt){
    std::cout << prompt;
    std::string s;
    std::cin >> std::ws;
    std::getline(std::cin, s);
    return s;
  }

  int leerNonNegativeInt(const std::string& prompt){
    while(true){
      int v = leerInt(prompt);
      if(v >= 0) return v;
      std::cout << " [ERROR] Debe ser >= 0. Reintente.\n";
    }
  }

  int leerPriority(const std::string& prompt){
  while(true){
    int v = leerInt(prompt);
    if(v >= 0 && v <= 39) return v;
    std::cout << " [ERROR] PR debe estar en [0, 39] "
         << "(20 + nice, nice in [-20, 19]). Reintente.\n";
    }
  }

  double leerNoNegativoDouble(const std::string& prompt){
    while(true){
      double v = leerDouble(prompt);
      if(v >= 0.0) return v;
      std::cout << " [ERROR] Debe ser >= 0. Reintente.\n";
    }
  }

  double leerPositivoDouble(const std::string& prompt){
    while(true){
      double v = leerDouble(prompt);
      if(v > 0.0) return v;
      std::cout << " [ERROR] Debe ser > 0. Reintente.\n";
    }
  }

  bool confirmar(const std::string& prompt){
    while(true){
      std::cout << prompt;
      std::string s;
      if(!(std::cin >> s)){
        std::cin.clear();
        return false;
      }
      if(s == "s" || s == "S" || s == "si" || s == "Si" || s == "SI")
        return true;
      if(s == "n" || s == "N" || s == "no" || s == "No" || s == "NO")
        return false;
      std::cout << " Responda 's' o 'n'.\n";
    }
  }

} // nombrespace UI