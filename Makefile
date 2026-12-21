# Cool Boarders 2 for Windows. In PowerShell, cmd or Git Bash:
#
#   make setup      once: get the compiler (112 MB)
#   make            build the game, the workshop and the course picker, and put cb2.exe, cb2workshop.exe and cb2pick.exe here
#   make help       all the commands
#
# Needs Git for Windows (for its shell) and a make: `choco install make`, or the compiler's own mingw32-make.
# The PS1 files (the decompilation) have a makefile of their own: ps1.mk.

ifeq ($(OS),Windows_NT)
  # not the bash.exe of WSL, which Windows finds first
  GIT_SH := $(firstword $(wildcard C:/PROGRA~1/Git/bin/bash.exe) $(wildcard $(subst \,/,$(LOCALAPPDATA))/Programs/Git/bin/bash.exe))
  ifneq ($(GIT_SH),)
    SHELL := $(GIT_SH)
  endif
endif
SH := $(or $(GIT_SH),sh)

.PHONY: all game workshop picker help setup release test check ps1 clean distclean
.NOTPARALLEL:

all: game workshop picker

game:
	@$(SH) port/build.sh
	@cp build/port/cb2.exe . || { echo "cb2.exe is running: close it and try again"; exit 1; }

workshop:
	@$(SH) editor/build.sh
	@cp build/editor/cb2workshop.exe . || { echo "cb2workshop.exe is running: close it and try again"; exit 1; }

picker:
	@$(SH) picker/build.sh
	@cp build/picker/cb2pick.exe . || { echo "cb2pick.exe is running: close it and try again"; exit 1; }

help:
	@echo "make setup      get the compiler (once, 112 MB)"
	@echo "make            build the game and the workshop"
	@echo "make game       only the game: cb2.exe"
	@echo "make workshop   only the workshop: cb2workshop.exe"
	@echo "make picker     only the course picker: cb2pick.exe"
	@echo "make release    the two zips of a release in release/: the game, and the HD textures"
	@echo "make test       test without playing (needs the discs in original_rom/)"
	@echo "make clean      delete what was built, and all in release/ but its zips; the next build makes it again"
	@echo ""
	@echo "For work on the decompilation (docs/DEVELOPMENT.md):"
	@echo "make ps1        build the PS1 files and compare them with the disc (WSL)"
	@echo "make check      everything: both compilers, the PS1 files, all tests"
	@echo "make distclean  make clean, and the PS1 build and the split assembly too"
	@echo ""
	@echo "No command touches your discs, saves, boards, settings or playlist."

setup:
	@$(SH) tools/port/get_gcc.sh

release: all
	@$(SH) tools/release.sh

test:
	@$(SH) tools/test.sh

check:
	@$(SH) tools/check.sh

ps1:
	@$(SH) tools/ps1.sh

clean:
	@$(SH) tools/clean.sh

distclean:
	@$(SH) tools/clean.sh all
