AUTOMAKE_OPTIONS = subdir-objects

## expr_cpp removed because automake 1.6 on cygwin has problems
## processing C++ yacc rule files.

noinst_PROGRAMS = expr_c
## @EXPR_CPP@
## EXTRA_PROGRAMS  = expr_cpp

EXTRA_DIST = expr_c.tc gram_c.h \
			 expr_cpp17.tc gram_cpp17.yy scan_cpp17.ll run_cpp17_example \
			 expr_cpp17.in expr_cpp17.expected \
			 expr_cpp17_errors.in expr_cpp17_errors.expected \
			 expr_cpp17_syntax.in expr_cpp17_syntax.expected

## expr_c_DEPENDENCIES = $(top_builddir)/treecc
BUILT_SOURCES = expr_c.c  expr_c.h gram_c.c gram_c.h

expr_c_SOURCES = gram_c.y scan_c.l
nodist_expr_c_SOURCES = expr_c.c expr_c.h

expr_c.c expr_c.h: $(srcdir)/expr_c.tc
	$(top_builddir)/treecc -o expr_c.c -h expr_c.h $(srcdir)/expr_c.tc

gram_c.c gram_c.h: gram_c.y

## expr_cpp_SOURCES = expr_cpp.cc gram_cpp.yy scan_cpp.ll
##
## expr_cpp.cc expr_cpp.h: expr_cpp.tc
## 	$(top_builddir)/treecc $(srcdir)/expr_cpp.tc

if BUILD_EXPR_CPP17
noinst_PROGRAMS += expr_cpp17 expr_cpp17_shared expr_cpp17_arena
BUILT_SOURCES += expr_cpp17.cc expr_cpp17.h gram_cpp17.cc gram_cpp17.hh scan_cpp17.cc \
				 $(nodist_expr_cpp17_shared_SOURCES) \
				 $(nodist_expr_cpp17_arena_SOURCES)
TESTS = run_cpp17_example
endif

nodist_expr_cpp17_SOURCES = expr_cpp17.cc expr_cpp17.h gram_cpp17.cc gram_cpp17.hh scan_cpp17.cc
expr_cpp17_CXXFLAGS = $(CXX17_FLAGS)

nodist_expr_cpp17_shared_SOURCES = shared/expr_cpp17.cc shared/expr_cpp17.h \
								   shared/gram_cpp17.cc shared/gram_cpp17.hh \
								   shared/scan_cpp17.cc
expr_cpp17_shared_CXXFLAGS = $(CXX17_FLAGS)

nodist_expr_cpp17_arena_SOURCES = arena/expr_cpp17.cc arena/expr_cpp17.h \
								  arena/gram_cpp17.cc arena/gram_cpp17.hh \
								  arena/scan_cpp17.cc
expr_cpp17_arena_CXXFLAGS = $(CXX17_FLAGS)

expr_cpp17.cc: $(srcdir)/expr_cpp17.tc
	$(top_builddir)/treecc -o expr_cpp17.cc -h expr_cpp17.h $(srcdir)/expr_cpp17.tc

gram_cpp17.cc: $(srcdir)/gram_cpp17.yy
	$(BISON) -d -o gram_cpp17.cc $(srcdir)/gram_cpp17.yy

scan_cpp17.cc: $(srcdir)/scan_cpp17.ll
	$(FLEX) -o scan_cpp17.cc $(srcdir)/scan_cpp17.ll

expr_cpp17.h: expr_cpp17.cc

gram_cpp17.hh: gram_cpp17.cc

shared/expr_cpp17.cc: $(srcdir)/expr_cpp17.tc
	$(MKDIR_P) shared
	$(top_builddir)/treecc -O ownership=shared -o shared/expr_cpp17.cc -h shared/expr_cpp17.h $(srcdir)/expr_cpp17.tc

shared/gram_cpp17.cc: $(srcdir)/gram_cpp17.yy
	$(MKDIR_P) shared
	$(BISON) -d -o shared/gram_cpp17.cc $(srcdir)/gram_cpp17.yy

shared/scan_cpp17.cc: $(srcdir)/scan_cpp17.ll
	$(MKDIR_P) shared
	$(FLEX) -o shared/scan_cpp17.cc $(srcdir)/scan_cpp17.ll

shared/expr_cpp17.h: shared/expr_cpp17.cc

shared/gram_cpp17.hh: shared/gram_cpp17.cc

arena/expr_cpp17.cc: $(srcdir)/expr_cpp17.tc
	$(MKDIR_P) arena
	$(top_builddir)/treecc -O ownership=arena -o arena/expr_cpp17.cc -h arena/expr_cpp17.h $(srcdir)/expr_cpp17.tc

arena/gram_cpp17.cc: $(srcdir)/gram_cpp17.yy
	$(MKDIR_P) arena
	$(BISON) -d -o arena/gram_cpp17.cc $(srcdir)/gram_cpp17.yy

arena/scan_cpp17.cc: $(srcdir)/scan_cpp17.ll
	$(MKDIR_P) arena
	$(FLEX) -o arena/scan_cpp17.cc $(srcdir)/scan_cpp17.ll

arena/expr_cpp17.h: arena/expr_cpp17.cc

arena/gram_cpp17.hh: arena/gram_cpp17.cc

AM_YFLAGS = -d

CLEANFILES = expr_c.c expr_c.h expr_cpp.cc expr_cpp.h expr_cs.cs \
			 gram_c.c gram_c.h gram_cpp.cc gram_cpp.h \
			 scan_c.c scan_cpp.cc \
			 expr_cpp17.cc expr_cpp17.h gram_cpp17.cc gram_cpp17.hh scan_cpp17.cc \
			 $(nodist_expr_cpp17_shared_SOURCES) \
			 $(nodist_expr_cpp17_arena_SOURCES)

gram_cpp.cc: gram_cpp.yy

MAINTAINERCLEANFILES = Makefile.in
