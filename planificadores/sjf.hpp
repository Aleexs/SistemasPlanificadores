#pragma once
#include "scheduler.hpp"

class SJF : public Scheduler{
public:
  SchedulingResultado simular(std::vector<Procesos> procesos) override;
};