# MAKEFILE (macutmp)

T= macutmp

ALL= $(T).x
EXTRA ?= /usr/extra
LOCAL ?= /usr/local


BINDIR		?= $(REPOROOT)/bin
INCDIR		?= $(REPOROOT)/include
LIBDIR		?= $(REPOROOT)/lib
MANDIR		?= $(REPOROOT)/man
INFODIR		?= $(REPOROOT)/info
HELPDIR		?= $(REPOROOT)/share/help
CRTDIR		?= $(CGS_CRTDIR)
VALDIR		?= $(CGS_VALDIR)
RUNDIR		?= $(CGS_RUNDIR)

CPP		?= cpp
CC		?= gcc
CXX		?= gxx
LD		?= gld
RANLIB		?= granlib
AR		?= gar
NM		?= gnm
COV		?= gcov
LORDER		?= lorder
TSORT		?= tsort
LINT		?= lint
RM		?= rm -f
TOUCH		?= touch
LINT		?= lint


DEFS +=

INCS +=

MODS +=

LIBS += -lu -lf -lsecdb -lnss

ELIBS += -lproc -liconv


DEPMODS += 
DEPMODS += 

OBJ00= utmp_main.o utmp_support.o
OBJ01= ucx.o ucttyname.o
OBJ02= uctc.o
OBJ03=

OBJ_UTMP= obj00.o obj01.o obj02.o


INCDIRS=
LIBDIRS= -L lib

RUNINFO= -rpath $(RUNDIR)
LIBINFO= $(LIBDIRS) $(LIBS)
ELIBINFO= $(EXTRA)/lib/libu.o -L$(EXTRA)/lib $(ELIBS)

# flag setting
CPPFLAGS	?= $(DEFS) $(INCDIRS) $(MAKECPPFLAGS)
CFLAGS		?= $(MAKECFLAGS)
CXXFLAGS	?= $(MAKECXXFLAGS)
ARFLAGS		?= $(MAKEARFLAGS)
LDFLAGS		?= $(MAKELDFLAGS)


.SUFFIXES:		.hh .ii .iim .ccm


default:		$(T).x

all:			$(ALL)


.c.i:
	$(CPP) $(CPPFLAGS) $< > $(*).i

.cc.ii:
	$(CPP) $(CPPFLAGS) $< > $(*).ii

.ccm.iim:
	$(CPP) $(CPPFLAGS) $< > $(*).iim

.c.s:
	$(CC) -S $(CPPFLAGS) $(CFLAGS) $<

.cc.s:
	$(CXX) -S $(CPPFLAGS) $(CXXFLAGS) $<

.c.o:
	$(COMPILE.c) $<

.cc.o:
	$(COMPILE.cc) $<

.ccm.o:
	gxx -c -x c++ -o $@ $(CPPFLAGS) $(CXXFLAGS) $<


consoleid.x:		$(OBJ_UTMP)
	$(LD) -o $@ $(LDFLAGS) $(RUNINFO) $^ $(ELIBINFO)

$(T).x:			$(OBJ_UTMP)
	$(LD) -o $@ $(LDFLAGS) $(RUNINFO) $^ $(LIBINFO)

$(T).o:			$(OBJ_UTMP)
	$(LD) -r $(LDFLAGS) -o $@ $^

$(T).nm:		$(T).o
	$(NM) $(NMFLAGS) $(T).o > $(T).nm

again:
	rm -f $(ALL)

clean:
	makeclean $(ALL)

control:
	(uname -n ; date) > Control

install:		$(T).x
	makeinstall $(T).x


obj00.o:		$(OBJ00)
	$(LD) -r $(LDFLAGS) -o $@ $^

obj01.o:		$(OBJ01)
	$(LD) -r $(LDFLAGS) -o $@ $^

obj02.o:		$(OBJ02)
	$(LD) -r $(LDFLAGS) -o $@ $^

obj03.o:		$(OBJ03)
	$(LD) -r $(LDFLAGS) -o $@ $^


obja.o:		$(OBJA)
	$(LD) -r $(LDFLAGS) -o $@ $^

objb.o:		$(OBJB)
	$(LD) -r $(LDFLAGS) -o $@ $^

objc.o:		$(OBJC)
	$(LD) -r $(LDFLAGS) -o $@ $^

objd.o:		$(OBJD)
	$(LD) -r $(LDFLAGS) -o $@ $^


utmp_main.o:		utmp_main.cc $(DEPMODS)
utmp_support.o:		utmp_support.cc

libutil.o:		libutil.dir
libutil.dir:
	makesubdir $@

umisc.o:		umisc.dir
umisc.dir:
	makesubdir $@

ureserve.o:		ureserve.dir
ureserve.dir:
	makesubdir $@

# UCDESCMISC
ucdescmisc.o:		ucdescmisc.dir
ucdescmisc.dir:
	makesubdir $@

ucx.o:			ucx.dir
ucx.dir:
	makesubdir $@

ucttyname.o:		ucttyname.cc	ucttyname.h
uctc.o:			uctc.cc		uctc.h


