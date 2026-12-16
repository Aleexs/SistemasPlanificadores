# Simulador de Planificadores de CPU

Proyecto académico de Sistemas Operativos desarrollado por un equipo de tres integrantes en C++17 para Linux. Permite comparar algoritmos clásicos de planificación utilizando procesos reales del sistema o datos de prueba, mediante una interfaz de consola y una interfaz gráfica con Dear ImGui.

![Interfaz gráfica del simulador](docs/capturas/sjf.png)

## Características

- Captura de procesos desde `/proc` mediante dos muestras separadas por 2 segundos.
- Simulación de SJF, Priority, Round Robin y Multilevel Queue (MLQ).
- Registro, modificación y eliminación de procesos; quantum configurable para RR y MLQ.
- Diagramas de Gantt, métricas por proceso y comparación de resultados.
- Interfaz gráfica con pestañas, colores por PID o cola, zoom y detalle de segmentos.
- Exportación de los resultados de los cuatro algoritmos a CSV.
- Validaciones de entrada y límites de carga para evitar simulaciones excesivas.

## Algoritmos

| Algoritmo | Política |
| --- | --- |
| SJF | No apropiativo; selecciona la menor ráfaga entre los procesos disponibles. |
| Priority | No apropiativo; un valor numérico de prioridad menor representa mayor prioridad. |
| Round Robin | Apropiativo; cola FIFO con quantum configurable. |
| MLQ | Clasificación por percentiles de ráfaga; tres colas procesadas secuencialmente: Q0 con RR, Q1 con SJF y Q2 con FCFS. |

La captura calcula el incremento de tiempo de CPU de cada proceso entre ambas muestras, dividido por `sysconf(_SC_CLK_TCK)`. Esta actividad reciente se utiliza como estimación de la ráfaga; no representa una predicción exacta de su próxima ejecución. Los procesos capturados se simulan con llegada inicial cero. El programa no modifica la planificación real del sistema operativo.

## Instalación y compilación

### Requisitos

- Linux con acceso a `/proc`.
- Compilador G++ compatible con C++17 y GNU Make.
- Para la GUI: Git, Dear ImGui, GLFW, OpenGL y pkg-config.

En Ubuntu/Debian:

```bash
sudo apt install g++ make git libglfw3-dev libgl1-mesa-dev pkg-config
```

En Fedora:

```bash
sudo dnf install gcc-c++ make git glfw-devel mesa-libGL-devel pkgconf-pkg-config
```

Clona este repositorio y abre una terminal en el directorio que contiene el `Makefile`.

### Interfaz de consola (CLI)

```bash
make -j4
./simulador
```

La CLI no necesita las bibliotecas gráficas.

### Interfaz gráfica (GUI)

Descarga la versión de Dear ImGui utilizada para la integración, si aún no está instalada en el proyecto:

```bash
mkdir -p external
git clone --depth 1 --branch v1.91.9b https://github.com/ocornut/imgui.git external/imgui
make gui
./simulador_gui
```

El Makefile espera encontrar `external/imgui/imgui.cpp`. Si ImGui se encuentra en otra ubicación, se puede indicar mediante `make gui IMGUI_DIR=ruta/a/imgui`.

Para eliminar los archivos de compilación y ambos ejecutables:

```bash
make clean
```

## Uso de la interfaz gráfica

1. Inicia el programa con `./simulador_gui`. Se carga un conjunto de ejemplo.
2. Pulsa **Capturar /proc (2 s)** para obtener procesos reales o **Cargar ejemplo** para volver a los datos de prueba.
3. En **Procesos**, agrega registros o selecciona una fila para modificarla o eliminarla.
4. Consulta las pestañas **SJF**, **Priority**, **Round Robin** y **MLQ**. En RR y MLQ, pulsa Enter después de editar el quantum para aplicarlo.
5. Utiliza el zoom y despliega los segmentos exactos del Gantt para examinar la ejecución.
6. Abre **Comparacion** para consultar las métricas promedio o pulsa **Exportar CSV** para guardar los resultados.

![Gestión de procesos](docs/capturas/procesos.png)

## Unidades y validaciones

Todos los tiempos de simulación se expresan en **segundos**. Por ejemplo, `0.001` equivale a 1 ms y `0.100` a 100 ms. La presentación utiliza tres decimales.

| Campo de entrada manual | Rango |
| --- | --- |
| PID | 1 a INT_MAX, sin duplicados |
| Nombre | No vacío ni compuesto únicamente por espacios |
| Ráfaga | 0.001 a 20 s |
| Llegada | 0 a 60 s |
| Prioridad | 0 a 39 |
| Quantum RR / MLQ | 0.001 a 1 s (inicial: 0.100 s) |

Se rechazan valores no finitos y se comprueba la carga global antes de simular: hasta 10 000 bloques estimados y un horizonte temporal estimado de hasta 120 segundos. Una combinación de valores individualmente válidos puede superar estos límites. Los 120 segundos corresponden al tiempo simulado, no al tiempo de ejecución del programa.

## Métricas y resultados

Las métricas se calculan a partir de la traza de ejecución mediante `Scheduler::buildResult`.

| Métrica | Definición |
| --- | --- |
| TAT (retorno) | Fin − llegada |
| WT (espera) | TAT − ráfaga |
| RT (respuesta) | Primer inicio − llegada |
| Seg | Cantidad de segmentos de ejecución del proceso |
| Pre | Segmentos menos uno, según la convención del simulador |
| Idle | Tiempo acumulado sin procesos en ejecución |

Ejemplo obtenido durante una captura real de 10 procesos, con 2.430 s de ráfaga acumulada y quantum de 0.100 s para RR y MLQ:

| Algoritmo | WT medio (s) | TAT medio (s) | Idle (s) |
| --- | ---: | ---: | ---: |
| SJF | 0.257 | 0.500 | 0.000 |
| Priority | 0.490 | 0.733 | 0.000 |
| Round Robin | 0.647 | 0.890 | 0.000 |
| MLQ | 0.257 | 0.500 | 0.000 |

Estos resultados corresponden a una carga concreta y no establecen una superioridad universal de un algoritmo sobre otro.

![Comparación de algoritmos](docs/capturas/comparacion.png)

<details>
<summary>Más capturas de los planificadores</summary>

### Priority
![Priority](docs/capturas/priority.png)

### Round Robin
![Round Robin](docs/capturas/rr.png)

### Multilevel Queue
![MLQ](docs/capturas/mlq.png)

</details>

## Exportación CSV

El botón **Exportar CSV** genera `resultados.csv` en el directorio de trabajo actual. Contiene los resultados de los cuatro algoritmos en un único archivo, con tres tipos de registros:

- `resumen`: métricas promedio, tiempo Idle y quantum cuando corresponde.
- `proceso`: datos y métricas individuales de cada proceso.
- `gantt`: segmentos de ejecución con PID, inicio, fin y cola cuando corresponde.

El archivo utiliza comas como separador y punto decimal. Puede abrirse en LibreOffice Calc, Excel o herramientas de análisis de datos. Cada exportación sobrescribe el archivo anterior; guárdalo con otro nombre si deseas conservar una ejecución. La exportación requiere resultados válidos.

## Arquitectura

```text
.
├── include/          # Estructuras de datos e interfaces
├── src/              # Captura, métricas y UI de consola
├── planificadores/   # SJF, Priority, RR y MLQ
├── gui/
│   └── main_gui.cpp  # Interfaz gráfica y exportación CSV
├── external/
│   └── imgui/        # Dependencia externa (instalación local)
├── docs/
│   └── capturas/     # Evidencias de la interfaz
├── main.cpp          # Orquestador de consola
├── Makefile
└── README.md
```

Los dos ejecutables comparten las estructuras de datos, la captura de procesos, la clase base `Scheduler` y los cuatro planificadores. La presentación gráfica se mantiene separada del núcleo de simulación, sin reemplazar la interfaz de consola.

## Alcance y limitaciones

- Simulación de una CPU lógica, sin costo de cambios de contexto.
- MLQ utiliza una clasificación fija por ráfaga y ejecución secuencial de colas; no es MLFQ.
- La captura depende de los procesos accesibles y activos durante la ventana de muestreo; la GUI se bloquea temporalmente durante dicha captura.
- El contador `Pre` representa la convención del modelo, no necesariamente cambios efectivos entre procesos distintos.
- Las pruebas funcionales y capturas disponibles no constituyen una verificación exhaustiva de todos los casos límite.

## Uso de inteligencia artificial

Se utilizó IA generativa como herramienta de asistencia para revisar validaciones, apoyar la implementación de la interfaz con Dear ImGui, desarrollar los diagramas de Gantt gráficos y la exportación CSV, adaptar el Makefile, resolver problemas de integración y preparar la documentación. La interfaz se construyó sobre el núcleo de planificación existente. El equipo realizó la integración y las pruebas funcionales en Linux y es responsable de revisar y comprender el código presentado.

## Referencias

- Silberschatz, Galvin y Gagne. *Operating System Concepts*, capítulo de planificación de CPU.
- Manual de Linux: [`proc_pid_stat(5)`](https://man7.org/linux/man-pages/man5/proc_pid_stat.5.html) y [`sysconf(3)`](https://man7.org/linux/man-pages/man3/sysconf.3.html).
- [Dear ImGui](https://github.com/ocornut/imgui).
- [GLFW](https://www.glfw.org/).

---

Proyecto académico de Sistemas Operativos · C++17 · Linux
