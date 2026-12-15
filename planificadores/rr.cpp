#include "rr.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <stdexcept>

RR::RR(double quantum) : quantum_(quantum){
  if(!std::isfinite(quantum) || quantum <= 1e-9)
    throw std::invalid_argument("RR: quantum debe ser > 0");
}


SchedulingResultado RR::simular(std::vector<Procesos> procesos){
  std::vector<GanttEntry> gantt;
  if(procesos.empty()) return buildResult({},{},true);

  const double EPS = 1e-9;
  const int n = static_cast<int>(procesos.size());

  std::sort(procesos.begin(), procesos.end(),[](const Procesos& a, const Procesos& b){
    if(a.tiempo_Llegada != b.tiempo_Llegada)
      return a.tiempo_Llegada < b.tiempo_Llegada;
    return a.pid < b.pid;
  });

  std::vector<double> restante(n);
  for(int i = 0; i < n; ++i) restante[i] = procesos[i].rafaga;

  std::queue<int> listo;
  int sgte_llegada = 0;
  double tiempo = 0.0;
  int completado = 0;

  while(completado < n){
    while(sgte_llegada < n &&
        procesos[sgte_llegada].tiempo_Llegada <= tiempo + EPS){
      listo.push(sgte_llegada);
      ++sgte_llegada;
    }

    if(listo.empty()){
      if(sgte_llegada < n){
        double next_t = procesos[sgte_llegada].tiempo_Llegada;
        if(next_t > tiempo + EPS){
          gantt.push_back({-1, "Idle", tiempo, next_t, 0, -1});
          tiempo = next_t;
        }
      }
      continue;
    }

    int idx = listo.front();
    listo.pop();

    double slice = std::min(quantum_, restante[idx]);
    double inicio = tiempo;
    double final = tiempo + slice;

    gantt.push_back({procesos[idx].pid, procesos[idx].nombre,inicio, final, 0, -1});

    tiempo = final;
    restante[idx] -= slice;

    while(sgte_llegada < n && procesos[sgte_llegada].tiempo_Llegada <= tiempo + EPS){
      listo.push(sgte_llegada);
      ++sgte_llegada;
    }

    if(restante[idx] <= EPS){
      restante[idx] = 0.0;
      ++completado;
    }
    else{
      listo.push(idx);
    }
  }

  return buildResult(std::move(procesos), std::move(gantt),true);
}