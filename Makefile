# ================================================================
#  RouteOptimizer — Makefile
#  Ride & Delivery Route Optimizer (DSA C++ Project)
# ================================================================
#  Targets:
#    make          — Build for current platform (auto-detected)
#    make linux    — Force Linux build
#    make windows  — Force Windows cross-compile (mingw)
#    make clean    — Remove compiled binaries
#    make run      — Build and run (Linux/Mac)
# ================================================================

CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

# Source files
SRC      := main.cpp
HEADERS  := Types.h DSA.h Graph.h App.h GUI.h OrderList.h

# SFML libraries
SFML_LIBS := -lsfml-graphics -lsfml-window -lsfml-system

# Detect OS
ifeq ($(OS),Windows_NT)
    TEST_BIN := route_tests.exe
    TARGET   := RouteOptimizer.exe
    SFML_DIR ?= C:/SFML
    INCLUDES := -I$(SFML_DIR)/include
    LDFLAGS  := -L$(SFML_DIR)/lib $(SFML_LIBS) -mwindows
    RM       := del /Q
else
    UNAME := $(shell uname -s)
    TEST_BIN := route_tests
    TARGET   := RouteOptimizer
    INCLUDES :=
    LDFLAGS  := $(SFML_LIBS)
    RM       := rm -f
    ifeq ($(UNAME),Darwin)
        # macOS: point SFML_DIR at an SFML 2.x installation
        SFML_DIR ?= /usr/local
        INCLUDES  += -I$(SFML_DIR)/include
        LDFLAGS    = -L$(SFML_DIR)/lib $(SFML_LIBS)
    endif
endif

# ── Default target ────────────────────────────────────────────
.PHONY: all linux windows clean run fonts

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	@echo "Compiling RouteOptimizer..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRC) -o $(TARGET) $(LDFLAGS)
	@echo "Build successful: ./$(TARGET)"

# ── Explicit Linux target ────────────────────────────────────
linux: $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRC) -o RouteOptimizer $(SFML_LIBS)
	@echo "Linux build done: ./RouteOptimizer"

# ── Windows cross-compile (from Linux using mingw) ───────────
windows: $(SRC) $(HEADERS)
	x86_64-w64-mingw32-g++ $(CXXFLAGS) \
	    -I$(SFML_DIR)/include \
	    $(SRC) -o RouteOptimizer.exe \
	    -L$(SFML_DIR)/lib \
	    -lsfml-graphics -lsfml-window -lsfml-system \
	    -mwindows -static-libgcc -static-libstdc++
	@echo "Windows build done: RouteOptimizer.exe"

# ── Create fonts folder (download a free font) ───────────────
fonts:
	@mkdir -p fonts
	@echo "Place a TTF font (e.g. arial.ttf) in the fonts/ folder."
	@echo "On Linux: cp /usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf fonts/arial.ttf"
	@echo "On Windows: copy C:\\Windows\\Fonts\\arial.ttf fonts\\"

# ── Run (Linux/Mac) ───────────────────────────────────────────
run: $(TARGET)
	./$(TARGET)

# ── Clean ─────────────────────────────────────────────────────
clean:
	$(RM) $(TARGET) $(TEST_BIN)
	@echo "Cleaned."

.PHONY: test
test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): tests/route_tests.cpp $(filter-out GUI.h,$(HEADERS))
	$(CXX) $(CXXFLAGS) -I. $< -o $@
