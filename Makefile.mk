#######################################################################
# 	$Id: Makefile.mk,v 1.2 1996/12/16 02:10:00 neeri Exp $
#
#	Project	:	GUSI 2				-	Grand Unified Socket Interface
#	File	:	Makefile			-	Build examples
#	Author	:	Matthias Neeracher		Language	:	dmake
#	
#	$Log: Makefile.mk,v $
#	Revision 1.2  1996/12/16 02:10:00  neeri
#	Simplified
#
# Revision 1.1.1.1  1996/11/03  02:43:32  neeri
# Imported into CVS
#
#######################################################################

#######################################################################
# Build rules
#
all source lib .PHONY	: ":src:Makefile.mk"
	Directory :src
		Set OldEcho {Echo}
		Set Echo 0
		BuildProgram $@ 
		Set Echo {OldEcho}
	Directory ::

tests .PHONY : lib ":test:Makefile.mk"
	Directory :test
		Set OldEcho {Echo}
		Set Echo 0
		BuildProgram $@ 
		Set Echo {OldEcho}
	Directory ::

":src:Makefile.mk" : ":src:Makefile.nw"   
	nountangle -make -t -RMakefile.mk :src:Makefile.nw > :src:Makefile.mk

":test:Makefile.mk" : ":test:Makefile.nw"   
	nountangle -make -t -RMakefile.mk :test:Makefile.nw > :test:Makefile.mk
