#######################################################################
# 	$Id$
#
#	Project	:	GUSI 2				-	Grand Unified Socket Interface
#	File	:	Makefile			-	Build examples
#	Author	:	Matthias Neeracher		Language	:	dmake
#	
#	$Log: Makefile,v $
#######################################################################

#######################################################################
# Files
#

HEADERS	=	GUSISocket.h	GUSIDiag.h		GUSIBasics.h	GUSIBuffer.h
SOURCE	=	GUSISocket.cp	GUSIDiag.cp		GUSIBasics.cp	GUSIBuffer.cp
OBJECTS	=	$(SOURCE:s/.cp/.68K.o/)
HTML	=	$(SOURCE:s/.cp/.html/)

#######################################################################
# Directories
#

.SOURCE.nw	:	"::web"
.SOURCE.h	:	"::include"
.SOURCE.o	:	Obj
.SOURCE.html:	"::HTML"

#######################################################################
# Pattern rules
#

%.h		: %.nw
	nountangle '-c++' -t -R$*.h $< 		> $@
%.cp	: %.nw
	nountangle '-c++' -t -R$*.cp $<		> $@
%.mk	: %.nw
	nountangle -make -t -R$*.mk $<		> $@
%.html	: %.nw
	noweave -filter l2h -x -html -t4 $<	> $@
%.68K.o	: %.cp
	Set Src "{{Src}} $<"

#######################################################################
# Build rules
#
startsrc .PHONY	:
	Set Src ""
source .PHONY	:	Makefile.mk $(HEADERS) $(SOURCE)
object .PHONY	:	startsrc $(OBJECTS) 
	echo {{Src}}
html .PHONY		:	$(HTML)
