#pragma once
#include <string>

struct Procesos{
  int pid = -1;
  std::string nombre;
  char estado = 'R';
  double rafaga = 0.0;
  double tiempo_Llegada = 0.0;
  int prioridad = 20;
  unsigned long long proc_iniciotime_jiffies = 0;

  double tiempo_Inicio = 0.0;
  double tiempo_Fin = 0.0;
  double tiempo_Espera = 0.0;
  double turnaround_tiempo = 0.0;
  double tiempo_Respuesta = 0.0;
  int segmentos = 0;
  int preemptions = 0;
};
