#include "captura.hpp"
#include <iostream>
#include <exception>
#include "sjf.hpp"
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

  std::cout << "TABLA BASE\nPID Nombre Rafaga Llegada PR\n";
  for(const auto& p : base) std::cout << p.pid << " " << p.nombre << " " << p.rafaga << " " << p.tiempo_Llegada << " " << p.prioridad << "\n";
  SJF sjf; auto r = sjf.simular(base);
  double w=0,t=0;
  std::cout << "SJF: PID Inicio Fin Espera Retorno\n";
  for(const auto& p:r){ std::cout << p.pid << " " << p.tiempo_Inicio << " " << p.tiempo_Fin << " " << p.tiempo_Espera << " " << p.turnaround_tiempo << "\n"; w+=p.tiempo_Espera; t+=p.turnaround_tiempo; }
  if(!r.empty()) std::cout << "Promedio Wait: " << w/r.size() << " | Promedio TAT: " << t/r.size() << "\n";
}
