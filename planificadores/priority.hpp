#pragma once
#include "scheduler.hpp"

class Priority : public Scheduler{
public:
  SchedulingResultado simular(std::vector<Procesos> procesos) override;
};