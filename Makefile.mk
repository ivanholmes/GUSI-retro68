#######################################################################
# 	$Id: Makefile.mk,v 1.1.1.1 1996/11/03 02:43:32 neeri Exp $
#
#	Project	:	GUSI 2				-	Grand Unified Socket Interface
#	File	:	Makefile			-	Build examples
#	Author	:	Matthias Neeracher		Language	:	dmake
#	
#	$Log: Makefile.mk,v $
# Revision 1.1.1.1  1996/11/03  02:43:32  neeri
# Imported into CVS
#
#######################################################################

#######################################################################
# Build rules
#
all source tests .PHONY	: src html obj ":src:Makefile.mk"
	Directory :src
		Set OldEcho {Echo}
		Set Echo 0
		BuildProgram $@ 
		Set Echo {OldEcho}
	Directory ::

":src:Makefile.mk" : ":web:Makefile.nw"   
	nountangle -make -t -RMakefile.mk :web:Makefile.nw > :src:Makefile.mk

src	html obj :
	NewFolder $@
