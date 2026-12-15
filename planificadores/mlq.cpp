#include "mlq.hpp"
#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>

MLQ::MLQ(double quantum) : quantum_(quantum){
  if(quantum <= 0.0)
    throw std::invalid_argument("MLQ: quantum debe ser > 0");
}


std::vector<GanttEntry> MLQ::runRR(const std::vector<Procesos>& procs,double tiempo_Inicio, int q) const{

  std::vector<GanttEntry> gantt;
  if(procs.empty()) return gantt;
  const double EPS = 1e-9;
  std::vector<Procesos> ordenar = procs;
  std::sort(ordenar.begin(), ordenar.end(),[](const Procesos& a, const Procesos& b){
    if(a.tiempo_Llegada != b.tiempo_Llegada)
      return a.tiempo_Llegada < b.tiempo_Llegada;
    return a.pid < b.pid;
  });

  int n = static_cast<int>(ordenar.size());
  std::vector<double> restante(n);
  for(int i = 0; i < n; ++i)
    restante[i] = ordenar[i].rafaga;

  std::queue<int> listo;
  int sgte_llegada = 0;
  double tiempo = tiempo_Inicio;
  int completado = 0;

  while(completado < n){
    while(sgte_llegada < n && ordenar[sgte_llegada].tiempo_Llegada <= tiempo + EPS){
      listo.push(sgte_llegada);
      ++sgte_llegada;
    }

    if(listo.empty()){
      if(sgte_llegada < n){
        double next_t = ordenar[sgte_llegada].tiempo_Llegada;
        if(next_t > tiempo + EPS){
          gantt.push_back({-1, "Idle", tiempo, next_t, q, q});
          tiempo = next_t;
        }
      }
      continue;
    }

    int idx = listo.front();
    listo.pop();

    double slice = std::min(quantum_, restante[idx]);
    double s = tiempo, e = tiempo + slice;
    gantt.push_back({ordenar[idx].pid, ordenar[idx].nombre, s, e, q, q});
    tiempo = e;
    restante[idx] -= slice;

    while(sgte_llegada < n && ordenar[sgte_llegada].tiempo_Llegada <= tiempo + EPS){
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
  return gantt;
}

std::vector<GanttEntry> MLQ::runSJF(const std::vector<Procesos>& procs,double tiempo_Inicio,int q) const{
  std::vector<GanttEntry> gantt;
  if(procs.empty()) return gantt;

  const double EPS = 1e-9;
  std::vector<Procesos> ordenar = procs;
  std::sort(ordenar.begin(), ordenar.end(),[](const Procesos& a, const Procesos& b){
    if(a.tiempo_Llegada != b.tiempo_Llegada)
      return a.tiempo_Llegada < b.tiempo_Llegada;
    return a.rafaga < b.rafaga;
  });

  int n = static_cast<int>(ordenar.size());
  std::vector<bool> finalizado(n, false);
  int completado = 0;
  double tiempo = tiempo_Inicio;

  while(completado < n){
    int mejor = -1;
    for(int i = 0; i < n; ++i){
      if(finalizado[i])
        continue;
      if(ordenar[i].tiempo_Llegada > tiempo + EPS)
        continue;
      if(mejor == -1 || ordenar[i].rafaga < ordenar[mejor].rafaga)
        mejor = i;
    }

    if(mejor == -1){
      double sgte_Llegada = std::numeric_limits<double>::max();
      for(int i = 0; i < n; ++i)
        if(!finalizado[i] && ordenar[i].tiempo_Llegada < sgte_Llegada)
          sgte_Llegada = ordenar[i].tiempo_Llegada;
      if(sgte_Llegada > tiempo + EPS){
        gantt.push_back({-1, "Idle", tiempo, sgte_Llegada, q, q});
        tiempo = sgte_Llegada;
      }
      continue;
    }

    const Procesos& p = ordenar[mejor];
    gantt.push_back({p.pid, p.nombre, tiempo, tiempo + p.rafaga, q, q});
    tiempo += p.rafaga;
    finalizado[mejor] = true;
    ++completado;
  }
  return gantt;
}

std::vector<GanttEntry> MLQ::runFCFS(const std::vector<Procesos>& procs,double tiempo_Inicio, int q) const{
  std::vector<GanttEntry> gantt;
  if(procs.empty())
    return gantt;

  const double EPS = 1e-9;
  std::vector<Procesos> ordenar = procs;
  std::sort(ordenar.begin(), ordenar.end(),[](const Procesos& a, const Procesos& b){
    if(a.tiempo_Llegada != b.tiempo_Llegada)
      return a.tiempo_Llegada < b.tiempo_Llegada;
    return a.pid < b.pid;
  });

  double tiempo = tiempo_Inicio;
  for(const auto& p : ordenar){
    if(p.tiempo_Llegada > tiempo + EPS){
      gantt.push_back({-1, "Idle", tiempo, p.tiempo_Llegada, q, q});
      tiempo = p.tiempo_Llegada;
    }
    gantt.push_back({p.pid, p.nombre, tiempo, tiempo + p.rafaga, q, q});
    tiempo += p.rafaga;
  }
  return gantt;
}


SchedulingResultado MLQ::simular(std::vector<Procesos> procesos){
  std::vector<GanttEntry> gantt;
  if(procesos.empty())
    return buildResult({},{},true);

  std::vector<double> rafagas;
  rafagas.reserve(procesos.size());
  for(const auto& p : procesos) rafagas.push_back(p.rafaga);
  std::sort(rafagas.begin(), rafagas.end());

  int n = static_cast<int>(rafagas.size());
  double p33 = rafagas[(n * 33) / 100];
  double p66 = rafagas[(n * 66) / 100];

  if(p33 == p66){
    auto it = std::upper_bound(rafagas.begin(), rafagas.end(), p33);
    if(it != rafagas.end())
      p66 = *it;
}

  std::vector<Procesos> Q0, Q1, Q2;
  for(const auto& p : procesos){
    if(p.rafaga <= p33) 
      Q0.push_back(p);
    else if(p.rafaga <= p66)
      Q1.push_back(p);
    else
      Q2.push_back(p);
  }

  double tiempo = 0.0;

  auto appfinal = [&](const std::vector<GanttEntry>& frag){
    for(const auto& g : frag){
      gantt.push_back(g);
      if(g.final > tiempo) tiempo = g.final;
    }
  };

  if(!Q0.empty()) 
    appfinal(runRR(Q0, tiempo, 0));
  if(!Q1.empty())
    appfinal(runSJF(Q1, tiempo, 1));
  if(!Q2.empty())
    appfinal(runFCFS(Q2, tiempo, 2));

  return buildResult(std::move(procesos), std::move(gantt),true);
}