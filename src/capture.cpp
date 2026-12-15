#include "captura.hpp"

#include <dirent.h>
#include <unistd.h>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <iostream>


std::unordered_map<int,CapturaProcesos::Snapshot>
CapturaProcesos::tomarSnapshot(){
  std::unordered_map<int, Snapshot> snap;

  DIR* dir = opendir("/proc");
  if(!dir) return snap;

  dirent* entry = nullptr;
  while((entry = readdir(dir)) != nullptr){
    char* final = nullptr;
    long pid_l = std::strtol(entry->d_name, &final, 10);
    if(final == entry->d_name || *final != '\0' || pid_l <= 0) continue;
    int pid = static_cast<int>(pid_l);

    std::ifstream f("/proc/" + std::to_string(pid) + "/stat");
    if(!f) continue;

    std::string line;
    std::getline(f, line);

    size_t lp = line.find('(');
    size_t rp = line.rfind(')');
    if(lp == std::string::npos || rp == std::string::npos || rp <= lp)
      continue;

    std::string nombre = line.substr(lp + 1, rp - lp - 1);
    std::string rest = line.substr(rp + 2);

    std::istringstream iss(rest);
    std::vector<std::string> flds;
    std::string tok;
    while(iss >> tok) flds.push_back(tok);
    if(flds.size() < 20 || flds[0].empty()) continue;

    try{
      Snapshot s;
      s.estado = flds[0][0];
      s.utime = std::stoull(flds[11]);
      s.stime = std::stoull(flds[12]);
      s.prioridad = std::stoi(flds[15]);
      s.iniciotime = std::stoull(flds[19]);
      s.nombre = std::move(nombre);
      snap[pid] = std::move(s);
    } catch(...){
      continue;
    }
  }
  closedir(dir);
  return snap;
}

bool  CapturaProcesos::esThleerK(int pid){
  std::ifstream f("/proc/" + std::to_string(pid) + "/cmdline");
  if(!f) return true;
  std::string content;
  std::getline(f, content);
  return content.empty();
}

std::vector<Procesos>  CapturaProcesos::captura(double delta_ms){
  auto snap1 = tomarSnapshot();
  std::this_thread::sleep_for(
    std::chrono::milliseconds(static_cast<long>(delta_ms)));
  auto snap2 = tomarSnapshot();

  long ticks = sysconf(_SC_CLK_TCK);
  if(ticks <= 0) ticks = 100;

  std::vector<Procesos> out;
  out.reserve(snap2.size());

  for(const auto& kv : snap2){
    int pid = kv.first;
    const Snapshot& s2 = kv.second;

    auto it = snap1.find(pid);
    if(it == snap1.end()) continue;
    const Snapshot& s1 = it->second;

    if(s1.iniciotime != s2.iniciotime) continue;

    if(s2.estado != 'R' && s2.estado != 'S' && s2.estado != 'D') continue;

    if(esThleerK(pid)) continue;

    
    if(s2.prioridad < 0) continue;

    unsigned long long du =(s2.utime >= s1.utime) ?(s2.utime - s1.utime) : 0;
    unsigned long long ds =(s2.stime >= s1.stime) ?(s2.stime - s1.stime) : 0;
    double rafaga = static_cast<double>(du + ds) / static_cast<double>(ticks);

    if(rafaga <= 0.0) continue;

    Procesos p;
    p.pid = pid;
    p.nombre = s2.nombre;
    p.estado = s2.estado;
    p.rafaga = rafaga;
    p.tiempo_Llegada = 0.0;
    p.prioridad = s2.prioridad;
    p.proc_iniciotime_jiffies = s2.iniciotime;
    out.push_back(std::move(p));
  }
  return out;
}
