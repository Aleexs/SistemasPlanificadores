#pragma once
#include "procesos.hpp"
#include <string>
#include <vector>

struct GanttEntry{
  int pid = -1;
  std::string nombre;
  double inicio = 0.0;
  double final = 0.0;
  int nivel = 0;
  int queue = -1;
};

struct SchedulingResultado{
  std::vector<Procesos> procesos;
  std::vector<GanttEntry> gantt;
  double prom_tiempo_Espera = 0.0;
  double prom_turnaround_tiempo = 0.0;
  double cpu_idle_tiempo = 0.0;
};