#include "captura.hpp"
#include "sjf.hpp"
#include "priority.hpp"
#include "rr.hpp"
#include "mlq.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <iostream>
#include <cstdio>
#include <exception>

namespace{
  const char* nombres[] = {"SJF", "Priority", "Round Robin", "MLQ"};
  std::vector<Procesos> base;
  SchedulingResultado resultados[4];
  double quantum_rr = 0.1, quantum_mlq = 0.1;
  bool listo = false;
  std::string mensaje;
  int seleccionado = -1;
  int pid = 1, prioridad = 20;
  char nombre[128] = "";
  double rafaga = 0.01, llegada = 0;
  double quantum_edicion[2] = {0.1,0.1};
  float zoom[4] = {1,1,1,1};

  bool rango(double v, double a, double b){
    return std::isfinite(v) && v >= a && v <= b;
  }
  bool cargaValida(double q){
    if(!rango(q, 0.001, 1)) return false;
    double bloques = 0, total = 0, ultima = 0;
    for(const auto& p : base){
      if(!std::isfinite(p.rafaga) || p.rafaga < 1e-6 ||
         !std::isfinite(p.tiempo_Llegada) || p.tiempo_Llegada < 0) return false;
      bloques += std::ceil(p.rafaga/q)+1;
      total += p.rafaga;
      ultima = std::max(ultima,p.tiempo_Llegada);
    }
    return bloques <= 10000 && total + ultima <= 120;
  }
  void simular(){
    listo = false;
    if(base.empty() || !cargaValida(quantum_rr) || !cargaValida(quantum_mlq)){
      mensaje = "Sin resultados: carga vacia o fuera de limites."; return;
    }
    try{
      SJF sjf; Priority prio; RR rr(quantum_rr); MLQ mlq(quantum_mlq);
      resultados[0] = sjf.simular(base); resultados[1] = prio.simular(base);
      resultados[2] = rr.simular(base); resultados[3] = mlq.simular(base);
      listo = true; mensaje = "Simulacion actualizada.";
    }catch(const std::exception& e){ mensaje = e.what(); }
  }
  void ejemplo(){
    base = {{101,"chrome",'R',0.05,0,10,0},{102,"firefox",'S',0.03,0.01,15,0},
      {103,"bash",'S',0.02,0.02,20,0},{104,"vim",'D',0.01,0.03,5,0},
      {105,"gcc",'R',0.04,0.04,12,0}};
    seleccionado = -1; simular();
  }
  std::string csvTexto(const std::string& s){
    std::string r = "\"";
    for(char c : s){ if(c=='\"') r += '\"'; r += c; }
    return r + '\"';
  }
  void exportar(){
    if(!listo) return;
    std::ofstream f("resultados.csv");
    f.imbue(std::locale::classic()); f << std::setprecision(15);
    f << "algoritmo,tipo,pid,nombre,estado,prioridad,cola,rafaga_s,llegada_s,inicio_s,fin_s,espera_s,tat_s,rt_s,segmentos,preemptions,wt_medio_s,tat_medio_s,idle_s,quantum_s\n";
    for(int i=0;i<4;++i){
      const auto& r = resultados[i];
      f << nombres[i] << ",resumen" << std::string(15,',') << r.prom_tiempo_Espera << ',' << r.prom_turnaround_tiempo << ',' << r.cpu_idle_tiempo << ',';
      if(i>=2) f << (i==2?quantum_rr:quantum_mlq);
      f << '\n';
      std::map<int,int> colas;
      for(const auto& g:r.gantt) colas[g.pid]=g.queue;
      for(const auto& p:r.procesos){
        f << nombres[i] << ",proceso," << p.pid << ',' << csvTexto(p.nombre) << ',' << p.estado << ',' << p.prioridad << ',';
        if(i==3 && colas.count(p.pid)) f << colas[p.pid];
        f << ',' << p.rafaga << ',' << p.tiempo_Llegada << ',' << p.tiempo_Inicio << ',' << p.tiempo_Fin << ',' << p.tiempo_Espera << ',' << p.turnaround_tiempo << ',' << p.tiempo_Respuesta << ',' << p.segmentos << ',' << p.preemptions << ",,,,\n";
      }
      for(const auto& g:r.gantt){
        f << nombres[i] << ",gantt," << g.pid << ',' << csvTexto(g.nombre) << ",,,";
        if(i==3 && g.pid!=-1) f << g.queue;
        f << ",,," << g.inicio << ',' << g.final << ",,,,,,,,,\n";
      }
    }
    f.close(); mensaje = f ? "Exportado: resultados.csv" : "Error al escribir CSV.";
  }
  void celda(const char* s){ ImGui::TableNextColumn(); ImGui::TextUnformatted(s); }
  void numero(double v){ ImGui::TableNextColumn(); ImGui::Text("%.3f",v); }
  void entero(int v){ ImGui::TableNextColumn(); ImGui::Text("%d",v); }
  void cabecera(const char* const* cols,int n){
    for(int i=0;i<n;++i) ImGui::TableSetupColumn(cols[i]);
    ImGui::TableHeadersRow();
  }
  constexpr ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;
  void procesos(){
    ImGui::SetNextItemWidth(130); ImGui::InputInt("PID",&pid);
    ImGui::InputText("Nombre",nombre,sizeof(nombre));
    ImGui::InputDouble("Rafaga (s)",&rafaga,0,0,"%.3f");
    ImGui::InputDouble("Llegada (s)",&llegada,0,0,"%.3f");
    ImGui::InputInt("Prioridad (0-39)",&prioridad);
    bool agregar = ImGui::Button("Agregar"); ImGui::SameLine(); bool editar = ImGui::Button("Modificar seleccionado");
    ImGui::SameLine(); bool borrar = ImGui::Button("Eliminar seleccionado");
    if(agregar || editar){
      auto it = std::find_if(base.begin(),base.end(),[](const Procesos& p){return p.pid==seleccionado;});
      bool duplicado = std::any_of(base.begin(),base.end(),[&](const Procesos& p){return p.pid==pid && (agregar || p.pid!=seleccionado);});
      if(pid<=0 || duplicado || std::string(nombre).find_first_not_of(" \t\r\n")==std::string::npos || !rango(rafaga,0.001,20) || !rango(llegada,0,60) || prioridad<0 || prioridad>39 || (editar && it==base.end())) mensaje="Datos invalidos o PID duplicado. Rafaga: 0.001-20 s; llegada: 0-60 s.";
      else{ Procesos p = editar?*it:Procesos{}; p.pid=pid; p.nombre=nombre; p.rafaga=rafaga; p.tiempo_Llegada=llegada; p.prioridad=prioridad;
        if(editar) *it=p; else base.push_back(p); seleccionado=pid; simular(); }
    }
    if(borrar){ auto it=std::find_if(base.begin(),base.end(),[](const Procesos& p){return p.pid==seleccionado;}); if(it!=base.end()){base.erase(it); seleccionado=-1; simular();} }
    const char* cols[]={"PID","Nombre","Estado","Rafaga (s)","Llegada (s)","PR"};
    if(ImGui::BeginTable("base",6,flags|ImGuiTableFlags_ScrollY,ImVec2(0,0))){
      cabecera(cols,6);
      for(const auto& p:base){ ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::PushID(p.pid);
        if(ImGui::Selectable(std::to_string(p.pid).c_str(),seleccionado==p.pid,ImGuiSelectableFlags_SpanAllColumns)){
          seleccionado=pid=p.pid; std::snprintf(nombre,sizeof(nombre),"%s",p.nombre.c_str()); rafaga=p.rafaga; llegada=p.tiempo_Llegada; prioridad=p.prioridad;
        } ImGui::PopID(); celda(p.nombre.c_str()); char e[]={p.estado,0}; celda(e); numero(p.rafaga); numero(p.tiempo_Llegada); entero(p.prioridad);
      } ImGui::EndTable();
    }
  }
  ImU32 color(const GanttEntry& g,int i){
    if(g.pid==-1) return IM_COL32(110,110,110,255);
    const ImU32 colores[]={IM_COL32(48,110,190,255),IM_COL32(25,140,105,255),IM_COL32(185,110,25,255),IM_COL32(130,75,170,255),IM_COL32(30,130,150,255)};
    return colores[i==3 && g.queue>=0 && g.queue<3 ? g.queue : static_cast<unsigned>(g.pid)%5];
  }
  void gantt(const SchedulingResultado& r,int i){
    if(r.gantt.empty()) return;
    double fin=0; for(const auto& g:r.gantt) fin=std::max(fin,g.final); if(fin<=0) return;
    ImGui::SliderFloat("Zoom",&zoom[i],1,20,"%.1fx");
    ImGui::TextUnformatted(i==3?"Q0 azul / Q1 verde / Q2 naranja / Idle gris":"Color por PID / Idle gris");
    float ancho=std::max(100.f,ImGui::GetContentRegionAvail().x-35)*zoom[i];
    ImGui::BeginChild("gantt",ImVec2(0,125),true,ImGuiWindowFlags_HorizontalScrollbar);
    ImVec2 pos=ImGui::GetCursorScreenPos(); auto* d=ImGui::GetWindowDrawList();
    for(const auto& g:r.gantt){ float x=pos.x+ancho*g.inicio/fin, y=pos.x+ancho*g.final/fin;
      d->AddRectFilled(ImVec2(x,pos.y+12),ImVec2(y,pos.y+58),color(g,i)); d->AddRect(ImVec2(x,pos.y+12),ImVec2(y,pos.y+58),IM_COL32(30,30,30,255));
      std::string s=g.pid==-1?"Idle":"P"+std::to_string(g.pid); if(y-x>ImGui::CalcTextSize(s.c_str()).x+8) d->AddText(ImVec2((x+y-ImGui::CalcTextSize(s.c_str()).x)/2,pos.y+28),IM_COL32_WHITE,s.c_str());
      if(ImGui::IsMouseHoveringRect(ImVec2(x,pos.y+12),ImVec2(y,pos.y+58)) && ImGui::IsWindowHovered()) ImGui::SetTooltip("%s | %.6f - %.6f s",g.nombre.c_str(),g.inicio,g.final);
    }
    for(int j=0;j<=10;++j){float x=pos.x+ancho*j/10; char t[32]; std::snprintf(t,sizeof(t),"%.3f",fin*j/10); d->AddLine(ImVec2(x,pos.y+58),ImVec2(x,pos.y+65),IM_COL32_WHITE); d->AddText(ImVec2(x,pos.y+68),IM_COL32_WHITE,t);}
    ImGui::Dummy(ImVec2(ancho+55,90)); ImGui::EndChild();
    if(ImGui::CollapsingHeader("Segmentos exactos del Gantt")){
      if(ImGui::BeginTable("segmentos",4,flags|ImGuiTableFlags_ScrollY,ImVec2(0,150))){const char* c[]={"PID","Inicio (s)","Fin (s)","Cola"}; cabecera(c,4); for(const auto& g:r.gantt){ImGui::TableNextRow(); entero(g.pid); numero(g.inicio); numero(g.final); entero(g.queue);} ImGui::EndTable();}
    }
  }
  void resultado(int i){
    if(i>=2){ double& q=i==2?quantum_rr:quantum_mlq; double& nuevo=quantum_edicion[i-2]; ImGui::SetNextItemWidth(180); if(ImGui::InputDouble("Quantum (s)",&nuevo,0,0,"%.3f",ImGuiInputTextFlags_EnterReturnsTrue)){if(rango(nuevo,0.001,1)){q=nuevo;simular();}else mensaje="Quantum permitido: 0.001 a 1 s.";} ImGui::SameLine(); ImGui::TextUnformatted("Enter para aplicar"); }
    if(!listo){ImGui::TextUnformatted("Sin resultados validos.");return;}
    const auto& r=resultados[i]; ImGui::Text("Espera media: %.3f s    Retorno medio: %.3f s    CPU Idle: %.3f s",r.prom_tiempo_Espera,r.prom_turnaround_tiempo,r.cpu_idle_tiempo);
    gantt(r,i);
    std::map<int,int> colas; for(const auto& g:r.gantt) colas[g.pid]=g.queue;
    const char* c[]={"PID","Nombre","PR","Cola","Rafaga","Llegada","Inicio","Fin","WT","TAT","RT","Seg","Pre"};
    ImGui::TextUnformatted("Tiempos en segundos");
    if(ImGui::BeginTable("resultados",13,flags|ImGuiTableFlags_ScrollY,ImVec2(0,0))){cabecera(c,13); for(const auto& p:r.procesos){ImGui::TableNextRow(); entero(p.pid); celda(p.nombre.c_str()); entero(p.prioridad); if(i==3 && colas.count(p.pid)) entero(colas[p.pid]); else celda("-"); numero(p.rafaga); numero(p.tiempo_Llegada); numero(p.tiempo_Inicio); numero(p.tiempo_Fin); numero(p.tiempo_Espera); numero(p.turnaround_tiempo); numero(p.tiempo_Respuesta); entero(p.segmentos); entero(p.preemptions);} ImGui::EndTable();}
  }
  void comparar(){if(!listo){ImGui::TextUnformatted("Sin resultados validos.");return;} const char* c[]={"Algoritmo","WT medio (s)","TAT medio (s)","Idle (s)"}; if(ImGui::BeginTable("comparacion",4,flags)){cabecera(c,4);for(int i=0;i<4;++i){ImGui::TableNextRow();celda(nombres[i]);numero(resultados[i].prom_tiempo_Espera);numero(resultados[i].prom_turnaround_tiempo);numero(resultados[i].cpu_idle_tiempo);}ImGui::EndTable();}}
}
int main(){
  if(!glfwInit()) return 1;
  GLFWwindow* ventana=glfwCreateWindow(1360,760,"CPU Scheduler",nullptr,nullptr);
  if(!ventana){glfwTerminate();return 1;} glfwMakeContextCurrent(ventana);glfwSwapInterval(1);
  IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGui::StyleColorsDark(); ImGui_ImplGlfw_InitForOpenGL(ventana,true); ImGui_ImplOpenGL3_Init("#version 130"); ejemplo();
  while(!glfwWindowShouldClose(ventana)){
    glfwPollEvents(); ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0,0)); ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("CPU Scheduler | Linux / C++17",nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse);
    if(ImGui::Button("Capturar /proc (2 s)")){try{auto nueva=CapturaProcesos::captura(2000); if(nueva.empty()) mensaje="Captura vacia; se conserva la base."; else{base=std::move(nueva);seleccionado=-1;simular();}}catch(const std::exception& e){mensaje=e.what();}}
    ImGui::SameLine(); if(ImGui::Button("Cargar ejemplo")) ejemplo(); ImGui::SameLine(); if(ImGui::Button("Exportar CSV")) {if(listo) exportar();else mensaje="No hay resultados para exportar.";}
    ImGui::TextUnformatted(mensaje.c_str());
    if(ImGui::BeginTabBar("tabs")){if(ImGui::BeginTabItem("Procesos")){procesos();ImGui::EndTabItem();}for(int i=0;i<4;++i){if(ImGui::BeginTabItem(nombres[i])){resultado(i);ImGui::EndTabItem();}}if(ImGui::BeginTabItem("Comparacion")){comparar();ImGui::EndTabItem();}ImGui::EndTabBar();}
    ImGui::End(); ImGui::Render(); int w,h;glfwGetFramebufferSize(ventana,&w,&h);glViewport(0,0,w,h);glClearColor(.12f,.12f,.12f,1);glClear(GL_COLOR_BUFFER_BIT);ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());glfwSwapBuffers(ventana);
  }
  ImGui_ImplOpenGL3_Shutdown();ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext();glfwDestroyWindow(ventana);glfwTerminate();return 0;
}
