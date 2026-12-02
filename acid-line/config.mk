##############################################################################
# Project Configuration
#

PROJECT := acid_line
PROJECT_TYPE := synth

##############################################################################
# Sources
#

# C sources
CSRC = header.c

# C++ sources
CXXSRC = unit.cc

# List ASM source files here
ASMSRC = 

ASMXSRC = 

##############################################################################
# Include Paths
#

UINCDIR  = 

##############################################################################
# Library Paths
#

ULIBDIR = 

##############################################################################
# Libraries
#

ULIBS  = -lm
ULIBS += -lc
# Intègre les routines d'aide du compilateur dans l'unité (aucune dépendance à libgcc_s)
ULIBS += -static-libgcc

##############################################################################
# Macros
#

UDEFS = 

