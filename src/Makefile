# --- Компиляторы и флаги ---
CC         = gcc
CXX        = g++
CFLAGS     = -Wall -Werror -Wextra -std=c11 -fPIC
CXXFLAGS   = -Wall -Werror -Wextra -std=c++20 -fPIC
GCOV_FLAGS = -fprofile-arcs -ftest-coverage
CURSES_LIBS = -lncurses

# --- Настройка QT и MOC ---
PKG_CONFIG ?= pkg-config
QT_VERSION_CHK := $(shell $(PKG_CONFIG) --modversion Qt6Widgets 2>/dev/null)

ifdef QT_VERSION_CHK
    QT_MODULES = Qt6Widgets Qt6Gui Qt6Core
    CXXFLAGS  += -DQT6
    MOC_PATH   := $(shell $(PKG_CONFIG) --variable=libexecdir Qt6Core)/moc
    MOC        = $(shell [ -f $(MOC_PATH) ] && echo $(MOC_PATH) || echo "/usr/lib/qt6/libexec/moc")
else
    QT_MODULES = Qt5Widgets
    MOC        = moc
endif

QT_FLAGS = $(shell $(PKG_CONFIG) --cflags $(QT_MODULES))
QT_LIBS  = $(shell $(PKG_CONFIG) --libs $(QT_MODULES))

# --- Директории ---
SNAKE_DIR   = brick_game/snake
TETRIS_DIR  = brick_game/tetris
CLI_DIR     = gui/cli
DESKTOP_DIR = gui/desktop
BUILD_DIR   = ./build
DOCS_DIR    = docs

# --- Установка ---
PREFIX      ?= ../build
DESTDIR     ?=
INSTALL_DIR  = $(DESTDIR)$(PREFIX)

# --- Исполняемые файлы ---
S_CLI_EXE  = $(BUILD_DIR)/s21_snake_cli
T_CLI_EXE  = $(BUILD_DIR)/s21_tetris_cli
S_DESK_EXE = $(BUILD_DIR)/s21_snake_desktop
T_DESK_EXE = $(BUILD_DIR)/s21_tetris_desktop

# --- Основные цели ---
.PHONY: all cli desktop clean test gcov_report install uninstall dvi dist style cppcheck valgrind check

all: cli desktop

cli: $(S_CLI_EXE) $(T_CLI_EXE)

desktop: $(S_DESK_EXE) $(T_DESK_EXE)

# --- Линковка ---
$(S_CLI_EXE): main_cli.o ui_cli.o snake_model.o snake_interface.o | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(CURSES_LIBS)

$(T_CLI_EXE): main_cli.o ui_cli.o logic.o | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@ $(CURSES_LIBS)

$(S_DESK_EXE): main_snake.o gui.o gui_moc.o snake_model.o | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(QT_LIBS)

$(T_DESK_EXE): main_tetris.o gui.o gui_moc.o logic.o | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(QT_LIBS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# --- MOC правила ---
gui_moc.cpp: $(DESKTOP_DIR)/gui.h
	@echo "Generating MOC from $<"
	$(MOC) $< -o $@

gui_moc.o: gui_moc.cpp
	$(CXX) $(CXXFLAGS) $(QT_FLAGS) -Wno-error=deprecated-copy -c $< -o $@

# --- Компиляция объектов ---
logic.o: $(TETRIS_DIR)/logic.c
	$(CC) $(CFLAGS) -c $< -o $@

ui_cli.o: $(CLI_DIR)/UI.c
	$(CC) $(CFLAGS) -c $< -o $@

main_cli.o: $(CLI_DIR)/main_cli.c
	$(CC) $(CFLAGS) -c $< -o $@

snake_model.o: $(SNAKE_DIR)/snake_model.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

snake_interface.o: $(SNAKE_DIR)/snake_interface.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Объекты десктопного интерфейса (Qt)
gui.o: $(DESKTOP_DIR)/gui.cpp
	$(CXX) $(CXXFLAGS) $(QT_FLAGS) -c $< -o $@

main_snake.o: $(DESKTOP_DIR)/main_snake.cpp
	$(CXX) $(CXXFLAGS) $(QT_FLAGS) -c $< -o $@

main_tetris.o: $(DESKTOP_DIR)/main_tetris.cpp
	$(CXX) $(CXXFLAGS) $(QT_FLAGS) -c $< -o $@

# --- Тесты и отчеты ---
test: clean_objs
	$(CXX) $(CXXFLAGS) $(GCOV_FLAGS) $(SNAKE_DIR)/snake_model.cpp tests/snake_test.cpp -o snake_test -lgtest -lgtest_main -pthread
	./snake_test

gcov_report: test
	mkdir -p report
	gcovr -r . --html --html-details -o report/index.html --exclude-throw-branches --exclude-unreachable-branches --filter "$(SNAKE_DIR)/.*"
	rm -f *.gcno *.gcda snake_test

# --- Установка / Удаление ---
install: all
	@echo "Installing to: $(INSTALL_DIR)"
	mkdir -p $(INSTALL_DIR)
	install -m 755 $(S_CLI_EXE) $(T_CLI_EXE) $(S_DESK_EXE) $(T_DESK_EXE) $(INSTALL_DIR)/

uninstall:
	rm -f $(addprefix $(INSTALL_DIR)/, s21_snake_cli s21_tetris_cli s21_snake_desktop s21_tetris_desktop)

# --- Служебные цели ---
clean: clean_objs
	rm -rf $(BUILD_DIR) report $(DOCS_DIR) snake_test
	rm -f snake_highscore.txt max_score.txt s21_brick_game_v2.0.tar.gz gui_moc.cpp

clean_objs:
	rm -f *.o *.gcno *.gcda gui_moc.cpp

dvi:
	doxygen Doxyfile || echo "Doxygen missing"

dist: clean
	mkdir -p s21_brick_game_v2.0
	cp -r brick_game gui tests Makefile Doxyfile main.md s21_brick_game_v2.0/
	tar -cvzf s21_brick_game_v2.0.tar.gz s21_brick_game_v2.0
	rm -rf s21_brick_game_v2.0

style:
	find . -name "*.cpp" -o -name "*.h" -o -name "*.c" | xargs clang-format -n --style=Google

cppcheck:
	cppcheck --library=qt --enable=all --suppress=missingIncludeSystem --suppress=unusedFunction brick_game/snake

valgrind: test
	valgrind --leak-check=full ./snake_test

check: clean style cppcheck valgrind
	@echo "All checks passed!"