// %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%  
// % Project	:	GUSI				-	Grand Unified Socket Interface                    
// % File		:	GUSIPPC.nw			-	Program-Program Communications                 
// % Author	:	Matthias Neeracher                                           
// % Language	:	C++                                                        
// %                                                                       
// % $Log: GUSIPPC.nw,v $                                                  
// % Revision 1.1  1999/03/17 09:05:12  neeri                              
// % Added GUSITimer, expanded docs                                        
// %                                                                       
// %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%  
//                                                                         
// \documentstyle[noweb]{article}                                          
// \begin{document}                                                        
// \section{The GUSI PPC Socket Class}                                     
//                                                                         
// The [[GUSIPPCSocket]] class implements communication via the Program-Program
// Communications Toolbox (For a change, the PPC does not stand for ``PowerPC'' 
// here).                                                                  
//                                                                         
// We give PPC sockets their own official looking header.                  
//                                                                         
// <sys/ppc.h>=                                                            
#include <PPCToolbox.h>

struct sockaddr_ppc {
	sa_family_t		sppc_family;	/* AF_PPC */
	LocationNameRec	sppc_location;
	PPCPortRec		sppc_port;
};
