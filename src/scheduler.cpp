#include "scheduler.hpp"
#include <limits>

SchedulingResultado Scheduler::buildResult(std::vector<Procesos> procesos,std::vector<GanttEntry> gantt,bool apropiativo) const{
  SchedulingResultado result;

  double total_tiempo = 0.0;
  double idle_tiempo = 0.0;
  for(const auto& g : gantt){
    if(g.final > total_tiempo)
      total_tiempo = g.final;
    if(g.pid == -1)
      idle_tiempo +=(g.final - g.inicio);
  }

  for(auto& p : procesos){
    double first_inicio = std::numeric_limits<double>::max();
    double last_final = -1.0;
    int segs = 0;

    for(const auto& g : gantt){
      if(g.pid == p.pid){
        if(g.inicio < first_inicio) first_inicio = g.inicio;
        if(g.final > last_final) last_final = g.final;
        ++segs;
      }
    }

    if(segs == 0){
      p.segmentos = 0;
      p.preemptions = 0;
      continue;
    }

    p.tiempo_Inicio = first_inicio;
    p.tiempo_Fin = last_final;
    p.segmentos = segs;
    p.preemptions = segs - 1;
    p.turnaround_tiempo = p.tiempo_Fin - p.tiempo_Llegada;
    p.tiempo_Espera = p.turnaround_tiempo - p.rafaga;
    if(p.tiempo_Espera < 0.0) p.tiempo_Espera = 0.0; // clamp FP

    p.tiempo_Respuesta = apropiativo
            ?(p.tiempo_Inicio - p.tiempo_Llegada)
            : p.tiempo_Espera;
    if(p.tiempo_Respuesta < 0.0) p.tiempo_Respuesta = 0.0;
  }

  double sum_w = 0.0, sum_t = 0.0;
  int count = 0;
  for(const auto& p : procesos){
    if(p.segmentos > 0){
      sum_w += p.tiempo_Espera;
      sum_t += p.turnaround_tiempo;
      ++count;
    }
  }
  if(count > 0){
    result.prom_tiempo_Espera = sum_w / count;
    result.prom_turnaround_tiempo = sum_t / count;
  }

  result.cpu_idle_tiempo = idle_tiempo;
  result.procesos = std::move(procesos);
  result.gantt = std::move(gantt);
  return result;
}