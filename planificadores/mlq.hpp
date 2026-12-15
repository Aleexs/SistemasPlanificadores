#pragma once
#include "scheduler.hpp"

class MLQ : public Scheduler{
public:
  explicit MLQ(double quantum);
  SchedulingResultado simular(std::vector<Procesos> procesos) override;

private:
  double quantum_;

  std::vector<GanttEntry> runRR(const std::vector<Procesos>& procs,double tiempo_Inicio, int q) const;
  std::vector<GanttEntry> runSJF(const std::vector<Procesos>& procs,double tiempo_Inicio, int q) const;
  std::vector<GanttEntry> runFCFS(const std::vector<Procesos>& procs,double tiempo_Inicio, int q) const;
};