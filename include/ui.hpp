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

bool leerLinea(const std::string& prompt, std::string& linea);
bool leerEntero(const std::string& prompt, int minimo, int maximo, int& valor);
bool leerTiempo(const std::string& prompt, double minimo, double maximo, double& valor);
bool leerNombre(std::string& nombre);

}