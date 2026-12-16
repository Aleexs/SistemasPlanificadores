#pragma once
#include "procesos.hpp"
#include <vector>
#include <unordered_map>

class  CapturaProcesos{
public:
  static std::vector<Procesos> captura(double delta_ms = 2000.0);

private:
  struct Snapshot{
    unsigned long long utime = 0;
    unsigned long long stime = 0;
    unsigned long long iniciotime = 0;
    char estado = '?';
    int prioridad = 0;
    std::string nombre;
  };

  static std::unordered_map<int, Snapshot> tomarSnapshot();
  static bool esThreadK(int pid);
};
