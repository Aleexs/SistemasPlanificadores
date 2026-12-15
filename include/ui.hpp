#pragma once
#include "simulation.hpp"
#include <string>
#include <vector>

namespace UI{

void printHeader(const std::string& text);
void printBaseTable(const std::vector<Procesos>& procs);
void printResult(const std::string& title,const SchedulingResultado& r,bool apropiativo,
        bool mostrar_prioridad = false,
        bool mostrar_mlq = false);

void printGantt(const SchedulingResultado& r,bool mostrar_mlq = false);
void printMenu();

int leerInt(const std::string& prompt);
double leerDouble(const std::string& prompt);
std::string leerLine(const std::string& prompt);

double leerNoNegativoDouble(const std::string& prompt);
double leerPositivoDouble(const std::string& prompt);
int leerPriority(const std::string& prompt);

bool confirmar(const std::string& prompt);

}