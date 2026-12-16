CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread -Iinclude -Iplanificadores -MMD -MP
TARGET := simulador

SRCS := main.cpp \
    $(wildcard src/*.cpp) \
    $(wildcard planificadores/*.cpp)

OBJS := $(SRCS:.cpp=.o)

DEPS := $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET) simulador_gui

-include $(DEPS)

.PHONY: all clean
IMGUI_DIR ?= external/imgui
GUI_SRCS := gui/main_gui.cpp $(wildcard planificadores/*.cpp) src/capture.cpp src/scheduler.cpp
IMGUI_SRCS := $(addprefix $(IMGUI_DIR)/,imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp backends/imgui_impl_glfw.cpp backends/imgui_impl_opengl3.cpp)
.PHONY: gui
gui: simulador_gui
simulador_gui: $(GUI_SRCS) $(IMGUI_SRCS) $(wildcard include/*.hpp planificadores/*.hpp)
	$(CXX) $(filter-out -MMD -MP,$(CXXFLAGS)) -I$(IMGUI_DIR) -I$(IMGUI_DIR)/backends $(GUI_SRCS) $(IMGUI_SRCS) -o $@ $$(pkg-config --cflags --libs glfw3) -lGL -ldl
