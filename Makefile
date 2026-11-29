# ==============================================================================
# FtNmap
# ==============================================================================

# General ----------------------------------------------------------------------
TITLE := FtNmap
NAME  := ft_nmap
LOGO  := resources/logo_file.txt

# System -----------------------------------------------------------------------
OS_ARCH   := $(shell uname -m)
OS_KERNEL := $(shell uname -s)
OS_TYPE   := $(OS_KERNEL)-$(OS_ARCH)

# Configuration ----------------------------------------------------------------
VERBOSE ?= 0

ifeq ($(VERBOSE), 0)
    SILENT := @
else
    SILENT :=
endif

DEBUG ?= 0

# Resources --------------------------------------------------------------------
ifeq ($(DEBUG), 1)
	BIN_DIR := bin/debug
else
	BIN_DIR := bin/release
endif

OBJ_DIR := $(BIN_DIR)/objs
DEP_DIR := $(BIN_DIR)/deps
LIB_DIR := libs
INC_DIR := src
SRC_DIR := src

 ASS_EXT := .s
 ASM_EXT := .asm
 OBJ_EXT := .o
 DEP_EXT := .d
SLIB_EXT := .a
DLIB_EXT := .so
   C_EXT := .c
 CPP_EXT := .cpp
 EXE_EXT :=

EXE         := $(BIN_DIR)/$(NAME)$(EXE_EXT)
EXE_SYMLINK := $(BIN_DIR)/$(NAME)__$(OS_TYPE)$(EXE_EXT)

# Files ------------------------------------------------------------------------
# https://www.gnu.org/software/make/manual/make.html#File-Name-Functions
# https://www.gnu.org/software/make/manual/make.html#Substitution-Refs

ASM_SRCS := $(addsuffix $(ASM_EXT), \
	$(addprefix $(LIB_DIR)/, \
		\
	) \
	$(addprefix $(SRC_DIR)/, \
		\
	) \
)
C_SRCS := $(addsuffix $(C_EXT), \
	$(addprefix $(LIB_DIR)/, \
		\
	) \
	$(addprefix $(SRC_DIR)/, \
		\
	) \
)
CPP_SRCS := $(addsuffix $(CPP_EXT), \
	$(addprefix $(SRC_DIR)/, \
		components/reporter/reporter \
		components/scanner/probe \
		components/scanner/scanner \
		components/scanner/scan \
		core/array/array \
		core/bitset/bitset \
		core/logger/logger \
		core/network/network \
		core/network/packet \
		core/network/socket \
		core/queue/queue \
		core/string/string \
		core/time/time \
		shared/settings/settings \
		application \
		main \
	) \
)

SRCS := $(ASM_SRCS) $(C_SRCS) $(CPP_SRCS)

ASM_OBJS := $(addprefix $(OBJ_DIR)/, $(ASM_SRCS:$(ASM_EXT)=$(OBJ_EXT)))
  C_OBJS := $(addprefix $(OBJ_DIR)/, $(  C_SRCS:$(  C_EXT)=$(OBJ_EXT)))
CPP_OBJS := $(addprefix $(OBJ_DIR)/, $(CPP_SRCS:$(CPP_EXT)=$(OBJ_EXT)))

OBJS := $(ASM_OBJS) $(C_OBJS) $(CPP_OBJS)

  C_DEPS := $(addprefix $(DEP_DIR)/, $(  C_SRCS:$(  C_EXT)=$(DEP_EXT)))
CPP_DEPS := $(addprefix $(DEP_DIR)/, $(CPP_SRCS:$(CPP_EXT)=$(DEP_EXT)))

DEPS := $(C_DEPS) $(CPP_DEPS)

# Directories ------------------------------------------------------------------
INC_DIRS := $(INC_DIR) $(addprefix $(LIB_DIR)/, \
	\
)

LIB_DIRS := $(addprefix $(LIB_DIR)/, \
	\
)

OBJ_DIRS := $(sort $(dir $(OBJS)))
DEP_DIRS := $(sort $(dir $(DEPS)))

DIRS := $(OBJ_DIRS) $(DEP_DIRS)

# Compiler ---------------------------------------------------------------------
# https://www.gnu.org/software/make/manual/make.html#Implicit-Variables

# Assembler compiler (ex: nasm)
AS       := nasm
# Assembler flags
ASFLAGS  := -f elf64

# Archive compiler
AR       := ar
# Archive flags
ARFLAGS  := rcs

# Preprocessor flags
PPFLAGS  := -MMD -MP

#
# https://gcc.gnu.org/onlinedocs/gcc/Option-Summary.html
#
# Warning: -Wall -Werror -Wextra -std=c++98
# Debug: -Og -g -pg -fsanitize=address
# Optimization: -O3/-Ofast
# Library: -fpic/-FPIC -fpie/-fPIE
#

# C compiler
CC       := gcc
# Compiler flags
CFLAGS   := -Wall -Werror -Wextra -std=gnu23 -pipe $(addprefix -iquote, $(INC_DIRS))

# C++ compiler
CXX      := g++
# C++ compiler flags
CXXFLAGS := -Wall -Werror -Wextra -std=gnu++23 -pipe $(addprefix -iquote, $(INC_DIRS)) -Wno-deprecated

# Linker
LD       := $(CXX)
# Linker flags (ex: -shared)
LDFLAGS  := $(addprefix -L, $(LIB_DIRS))
# Linker libraries (ex: -lft -lmath -lpthread)
LDLIBS   := -lpthread -lpcap

# Debugging and Optimization
ifeq ($(DEBUG), 1)
    PPFLAGS  += -DDEBUG
    CFLAGS   += -g -O0 -fsanitize=address -fno-omit-frame-pointer
    CXXFLAGS += -g -O0 -fsanitize=address -fno-omit-frame-pointer
    LDLIBS   += -fsanitize=address
else
    CFLAGS   += -O3
    CXXFLAGS += -O3
endif

# Commands ---------------------------------------------------------------------
CAT      := cat
ECHO     := echo
LINK     := ln -fs
MKDIR    := mkdir -p
RM       := rm -rf

# Dependencies -----------------------------------------------------------------
-include $(DEPS)

# Recipes ----------------------------------------------------------------------
# https://tool.oschina.net/uploads/apidocs/make-manual/Special-Variables.html

.DEFAULT_GOAL := all

all: libs $(EXE)
	$(SILENT) $(ECHO) "$(GREEN)$(TITLE): Up-to-date$(RESET)"
	$(SILENT) $(LINK) $(EXE) $(EXE_SYMLINK)
	$(SILENT) $(CAT) $(LOGO)

clean: libs-clean
	$(SILENT) $(ECHO) "$(YELLOW)$(TITLE): Deletion$(RESET)"
	$(SILENT) $(RM) $(OBJ_DIR) $(DEP_DIR)

fclean: libs-fclean clean
	$(SILENT) $(ECHO) "$(RED)$(TITLE): Annihilation$(RESET)"
	$(SILENT) $(RM) $(BIN_DIR)

re: fclean all

# Libraries --------------------------------------------------------------------
libs:
# $(SILENT) make --no-print-directory -C $(LIB_DIR)/libft

libs-clean:
# $(SILENT) make --no-print-directory -C $(LIB_DIR)/libft clean

libs-fclean:
# $(SILENT) make --no-print-directory -C $(LIB_DIR)/libft fclean

libs-re:
# $(SILENT) make --no-print-directory -C $(LIB_DIR)/libft re

# Rules ------------------------------------------------------------------------
# https://www.gnu.org/software/make/manual/make.html#Automatic-Variables

$(NAME): all

$(EXE): $(OBJS)
	$(SILENT) $(ECHO) "$(PURPLE)$(TITLE): Linking$(RESET)"
	$(SILENT) $(LD) $(OBJS) $(LDFLAGS) $(LDLIBS) -o $@

$(OBJ_DIR)/%$(OBJ_EXT): %$(ASM_EXT) | $(DIRS)
	$(SILENT) $(ECHO) "$(BLUE)$(TITLE): Compiling -> $(WHITE)$< $(RESET)"
	$(SILENT) $(AS) $(ASFLAGS) -c $< -o $@

$(OBJ_DIR)/%$(OBJ_EXT): %$(C_EXT) | $(DIRS)
	$(SILENT) $(ECHO) "$(BLUE)$(TITLE): Compiling -> $(WHITE)$< $(RESET)"
	$(SILENT) $(CC) $(PPFLAGS) -MF $(DEP_DIR)/$*$(DEP_EXT) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%$(OBJ_EXT): %$(CPP_EXT) | $(DIRS)
	$(SILENT) $(ECHO) "$(BLUE)$(TITLE): Compiling -> $(WHITE)$< $(RESET)"
	$(SILENT) $(CXX) $(PPFLAGS) -MF $(DEP_DIR)/$*$(DEP_EXT) $(CXXFLAGS) -c $< -o $@

# Helpers ----------------------------------------------------------------------
$(DIRS):
	$(SILENT) $(MKDIR) $@

# Styles -----------------------------------------------------------------------
RED     := $(shell tput setaf 1)
GREEN   := $(shell tput setaf 2)
YELLOW  := $(shell tput setaf 3)
PINK    := $(shell tput setaf 4)
PURPLE  := $(shell tput setaf 5)
BLUE    := $(shell tput setaf 6)
WHITE   := $(shell tput setaf 7)
RESET   := $(shell tput sgr0)

# Guard ------------------------------------------------------------------------
.PHONY: \
	all       clean      fclean      re \
	libs libs-clean libs-fclean libs-re \
