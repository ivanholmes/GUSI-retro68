#
# $Log: GUSI.cmd,v $
# Revision 1.2  1999/03/17 09:04:58  neeri
# Added GUSITimer, expanded docs
#
# Revision 1.1  1999/02/26 02:04:14  neeri
# Added Command File
#

cover true
release 'Version 2.0b1'
booktitle 'GUSI 2 Reference Manual'
author 'Matthias Neeracher'

output GUSI.ps

file GUSI.pod
file GUSI_Install.pod 	"Installation and Configuration"
file GUSI_Common.pod	"Common Routines"
file GUSI_Sockets.pod	"Socket Specific Routines"
file GUSI_Files.pod		"File Specific Routines"
file GUSI_Threads.pod	"Threading"
file GUSI_Misc.pod		"Miscellanea"
