#pragma once
#include "simulation.hpp"
#include <vector>

class Scheduler{
public:
  virtual ~Scheduler() = default;
  virtual SchedulingResultado simular(std::vector<Procesos> procesos) = 0;

protected:
  SchedulingResultado buildResult(std::vector<Procesos> procesos,std::vector<GanttEntry> gantt,
    bool apropiativo) const;
};