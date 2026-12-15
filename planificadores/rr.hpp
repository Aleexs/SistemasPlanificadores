#pragma once
#include "scheduler.hpp"

class RR : public Scheduler{
public:
  explicit RR(double quantum);
  SchedulingResultado simular(std::vector<Procesos> procesos) override;

private:
  double quantum_;
};