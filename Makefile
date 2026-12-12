
# ============================================================
# Makefile - Suspicion : The AI Detective
# Windows + MSYS2 UCRT64 + GCC + Raylib
# ============================================================

CC       = gcc
CFLAGS   = -Wall -Wextra -std=c11 -O2
CPPFLAGS =
LDFLAGS  =
LDLIBS   =

LOGIQUE = game.c evidence.c interrogation.c ai.c investigation.c

BUILD = build

# Configuration Windows / Linux
ifeq ($(OS),Windows_NT)
    EXE    = .exe
    RAYLIB = -lraylib -lopengl32 -lgdi32 -lwinmm
    CLEAN_CMD = rm -rf $(BUILD) suspicion_console.exe suspicion.exe suspicion_tests.exe debug.exe release.exe
else
    EXE    =
    RAYLIB = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    CLEAN_CMD = rm -rf $(BUILD) suspicion_console suspicion suspicion_tests debug release
endif

# Fichiers objets
CONSOLE_OBJ = $(addprefix $(BUILD)/console/,$(LOGIQUE:.c=.o))
TEST_OBJ    = $(addprefix $(BUILD)/tests/,$(LOGIQUE:.c=.o))
GUI_OBJ     = $(addprefix $(BUILD)/gui/,$(LOGIQUE:.c=.o))
DEBUG_OBJ   = $(addprefix $(BUILD)/debug/,$(LOGIQUE:.c=.o))
RELEASE_OBJ = $(addprefix $(BUILD)/release/,$(LOGIQUE:.c=.o))

TEST_BIN = suspicion_tests$(EXE)

.PHONY: all console run tests check test gui run-gui debug release rebuild clean help

.DEFAULT_GOAL := all

all: console

# ============================================================
# CREATION DES DOSSIERS
# ============================================================

$(BUILD)/console $(BUILD)/tests $(BUILD)/gui $(BUILD)/debug $(BUILD)/release:
	mkdir -p "$@"

# ============================================================
# VERSION CONSOLE
# ============================================================

console: suspicion_console$(EXE)

suspicion_console$(EXE): $(BUILD)/console/main.o $(CONSOLE_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/console/%.o: %.c | $(BUILD)/console
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

run: console
	./suspicion_console$(EXE)

# ============================================================
# TESTS
# ============================================================

tests: $(TEST_BIN)
	./$(TEST_BIN)

check test: tests

$(TEST_BIN): $(BUILD)/tests/tests.o $(TEST_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/tests/%.o: %.c | $(BUILD)/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# ============================================================
# VERSION GRAPHIQUE - RAYLIB
# ============================================================

gui: suspicion$(EXE)

suspicion$(EXE): $(BUILD)/gui/main.o $(BUILD)/gui/interface.o $(GUI_OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(RAYLIB) $(LDLIBS)

$(BUILD)/gui/main.o: main.c | $(BUILD)/gui
	$(CC) $(CPPFLAGS) $(CFLAGS) -DUSE_GUI -MMD -MP -c $< -o $@

$(BUILD)/gui/interface.o: interface.c | $(BUILD)/gui
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/gui/%.o: %.c | $(BUILD)/gui
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

run-gui: gui
	./suspicion$(EXE)

# ============================================================
# VERSION DEBUG
# ============================================================

debug: $(BUILD)/debug/main.o $(DEBUG_OBJ)
	$(CC) $(LDFLAGS) -g -O0 -o debug$(EXE) $^ $(LDLIBS)

$(BUILD)/debug/%.o: %.c | $(BUILD)/debug
	$(CC) $(CPPFLAGS) -g -O0 -Wall -Wextra -std=c11 -MMD -MP -c $< -o $@

# ============================================================
# VERSION RELEASE
# ============================================================

release: $(BUILD)/release/main.o $(RELEASE_OBJ)
	$(CC) $(LDFLAGS) -O2 -DNDEBUG -o release$(EXE) $^ $(LDLIBS)

$(BUILD)/release/%.o: %.c | $(BUILD)/release
	$(CC) $(CPPFLAGS) -O2 -DNDEBUG -Wall -Wextra -std=c11 -MMD -MP -c $< -o $@

# ============================================================
# NETTOYAGE
# ============================================================

clean:
	$(CLEAN_CMD)

rebuild:
	$(MAKE) clean
	$(MAKE) console

# ============================================================
# AIDE
# ============================================================

help:
	@echo "============================================"
	@echo "       SUSPICION - THE AI DETECTIVE"
	@echo "============================================"
	@echo "make              : compiler la console"
	@echo "make console      : compiler la console"
	@echo "make run          : compiler et lancer la console"
	@echo "make gui          : compiler la version Raylib"
	@echo "make run-gui      : compiler et lancer le GUI"
	@echo "make tests        : lancer les tests"
	@echo "make check        : verifier les tests"
	@echo "make debug        : compiler en mode debug"
	@echo "make release      : compiler en mode release"
	@echo "make rebuild      : nettoyer et recompiler"
	@echo "make clean        : supprimer les fichiers generes"
	@echo "============================================"

# ============================================================
# DEPENDANCES AUTOMATIQUES DES HEADERS
# ============================================================

-include $(wildcard $(BUILD)/*/*.d)
