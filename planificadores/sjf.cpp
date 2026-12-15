#include "sjf.hpp"
#include <algorithm>
#include <limits>

SchedulingResultado SJF::simular(std::vector<Procesos> procesos){
  std::vector<GanttEntry> gantt;

  if(procesos.empty()){
    return buildResult({},{},false);
  }

  std::sort(procesos.begin(), procesos.end(),
    [](const Procesos& a, const Procesos& b){
      if(a.tiempo_Llegada != b.tiempo_Llegada)
        return a.tiempo_Llegada < b.tiempo_Llegada;
      return a.rafaga < b.rafaga;
    });

  const int n = static_cast<int>(procesos.size());
  std::vector<bool> finalizado(n, false);
  int completado = 0;
  double tiempo = 0.0;
  const double EPS = 1e-9;

  while(completado < n){
    int mejor = -1;
    for(int i = 0; i < n; ++i){
      if(finalizado[i]) continue;
      if(procesos[i].tiempo_Llegada > tiempo + EPS)
        continue;
      if(mejor == -1 ||
        procesos[i].rafaga < procesos[mejor].rafaga){
        mejor = i;
      }
    }

    if(mejor == -1){
      double sgte_Llegada = std::numeric_limits<double>::max();
      for(int i = 0; i < n; ++i){
        if(!finalizado[i] && procesos[i].tiempo_Llegada < sgte_Llegada)
          sgte_Llegada = procesos[i].tiempo_Llegada;
      }
      if(sgte_Llegada > tiempo + EPS){
        gantt.push_back({-1, "Idle", tiempo, sgte_Llegada, 0, -1});
        tiempo = sgte_Llegada;
      }
      continue;
    }

    const Procesos& p = procesos[mejor];
    double inicio = tiempo;
    double final = tiempo + p.rafaga;
    gantt.push_back({p.pid, p.nombre, inicio, final, 0, -1});

    tiempo = final;
    finalizado[mejor] = true;
    ++completado;
  }

  return buildResult(std::move(procesos), std::move(gantt),false);
}