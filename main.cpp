#include "captura.hpp"
#include <iostream>
#include <exception>
#include "ui.hpp"
#include "sjf.hpp"
#include "priority.hpp"
#include "rr.hpp"
#include "mlq.hpp"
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

  UI::printHeader("TABLA BASE");
  UI::printBaseTable(base);
  SJF sjf;
  auto r_sjf = sjf.simular(base);
  UI::printResult("SJF", r_sjf, false);
  UI::printGantt(r_sjf);
  Priority priority;
  auto r_priority = priority.simular(base);
  UI::printResult("Priority", r_priority, false, true);
  UI::printGantt(r_priority);
  RR rr(2.0);
  auto r_rr = rr.simular(base);
  UI::printResult("RR", r_rr, true);
  UI::printGantt(r_rr);
  MLQ mlq(2.0);
  auto r_mlq = mlq.simular(base);
  UI::printResult("MLQ", r_mlq, true, false, true);
  UI::printGantt(r_mlq, true);
}
