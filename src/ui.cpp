#include "ui.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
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
          << std::setw(10) << std::fixed << std::setprecision(3)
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

  bool leerLinea(const std::string& prompt, std::string& linea){
    std::cout << prompt;
    if(!std::getline(std::cin, linea)){
      return false;
    }
    return true;
  }

  bool leerEntero(const std::string& prompt, int minimo, int maximo, int& valor){
    std::string linea;
    while(leerLinea(prompt, linea)){
      std::istringstream entrada(linea);
      int numero;
      char extra;
      if(entrada >> numero){
        if(!(entrada >> extra) && numero >= minimo && numero <= maximo){
          valor = numero;
          return true;
        }
      }
      std::cout << "Ingrese un entero entre " << minimo
                << " y " << maximo << ".\n";
    }
    return false;
  }

  bool leerTiempo(const std::string& prompt, double minimo, double maximo, double& valor){
    std::string linea;
    while(leerLinea(prompt, linea)){
      std::istringstream entrada(linea);
      double numero;
      char extra;
      if(entrada >> numero){
        if(!(entrada >> extra) && std::isfinite(numero) &&
           numero >= minimo && numero <= maximo){
          valor = numero;
          return true;
        }
      }
      std::cout << std::defaultfloat << std::setprecision(10)
                << "Tiempo invalido. Rango: " << minimo
                << " a " << maximo << " segundos.\n";
    }
    return false;
  }

  bool leerNombre(std::string& nombre){
    std::string linea;
    while(leerLinea("Nombre: ", linea)){
      if(linea.find_first_not_of(" \t\r\n") != std::string::npos){
        nombre = linea;
        return true;
      }
      std::cout << "El nombre no puede estar vacio.\n";
    }
    return false;
  }

} // nombrespace UI
