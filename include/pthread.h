// %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%  
// % Project	:	GUSI				-	Grand Unified Socket Interface                    
// % File		:	GUSIPThread.nw		-	Pthreads wrappers                           
// % Author	:	Matthias Neeracher                                           
// % Language	:	C++                                                        
// %                                                                       
// % $Log: GUSIPThread.nw,v $                                              
// % Revision 1.6  1999/07/07 04:17:42  neeri                              
// % Final tweaks for 2.0b3                                                
// %                                                                       
// % Revision 1.5  1999/06/30 07:42:07  neeri                              
// % Getting ready to release 2.0b3                                        
// %                                                                       
// % Revision 1.4  1999/05/30 03:06:55  neeri                              
// % MPW compiler compatibility, recursive mutex locks                     
// %                                                                       
// % Revision 1.3  1999/03/17 09:05:12  neeri                              
// % Added GUSITimer, expanded docs                                        
// %                                                                       
// % Revision 1.2  1998/08/01 21:32:10  neeri                              
// % About ready for 2.0a1                                                 
// %                                                                       
// % Revision 1.1  1998/01/25 21:02:51  neeri                              
// % Engine implemented, except for signals & scheduling                   
// %                                                                       
// %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%  
//                                                                         
// \documentstyle[noweb]{article}                                          
// \begin{document}                                                        
// \section{Pthreads Wrappers}                                             
//                                                                         
// As opposed to POSIX.1, with which I think I'm reasonable competent by now,
// I have little practical experience, let alone in-depth familiarity with 
// Pthreads, so I'm going by what I learned from                           
//                                                                         
// \begin{itemize}                                                         
// \item Reading B. Nicols, D. Buttlar, and Jacqueline Proulx, Farrell,    
//       _Pthreads Programming_, O'Reilly & Associates                     
// \item Taking a few glimpses at Chris Provenzano's pthreads implementation.
// \item Reading the news:comp.programming.threads newsgroup.              
// \end{itemize}                                                           
//                                                                         
// If you believe that I've misunderstood Pthreads in my implementation, feel free
// to contact me.                                                          
//                                                                         
// As opposed to most other modules, the header files we're generating here don't
// have GUSI in its name.                                                  
//                                                                         
// <pthread.h>=                                                            
#ifndef _PTHREAD_H_
#define _PTHREAD_H_

#include <sys/cdefs.h>
#include <sys/types.h>
#include <sys/time.h>
#include <GUSIPThread.h>

__BEGIN_DECLS
// [[pthread_attr_init]] initializes an attribute object with the          
// default values.                                                         
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_attr_init(pthread_attr_t * attr);
// [[pthread_attr_destroy]] destroys an attribute object.                  
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_attr_destroy(pthread_attr_t * attr);
// The detach state defines whether a thread will be defined joinable or   
// detached.                                                               
//                                                                         
// <Pthreads function declarations>=                                       
enum {
	PTHREADS_CREATE_JOINABLE,
	PTHREADS_CREATE_DETACHED
};

int pthread_attr_getdetachstate(const pthread_attr_t * attr, int * state);
int pthread_attr_setdetachstate(pthread_attr_t * attr, int state);
// The stack size defines how much stack space will be allocated. Stack overflows
// typically lead to utterly nasty crashes.                                
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_attr_getstacksize(const pthread_attr_t * attr, size_t * size);
int pthread_attr_setstacksize(pthread_attr_t * attr, size_t size);
// \subsection{Creation and Destruction of PThreads}                       
//                                                                         
// First, we define wrapper to map the different calling conventions of Pthreads 
// and Macintosh threads.                                                  
//                                                                         
// <Pthreads function declarations>=                                       
__BEGIN_DECLS
typedef void * (*GUSIPThreadProc)(void *);
__END_DECLS
// [[pthread_create]] stuffs the arguments in a [[CreateArg]] and creates the
// context.                                                                
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_create(
		pthread_t * thread, 
		const pthread_attr_t * attr, GUSIPThreadProc proc, void * arg);
// A thread can either be detached, in which case it will just go away after it's 
// done, or it can be joinable, in which case it will wait for [[pthread_join]]
// to be called.                                                           
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_detach(pthread_t thread);
// [[pthread_join]] waits for the thread to die and optionally returns its last
// words.                                                                  
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_join(pthread_t thread, void **value);
// [[pthread_exit]] ends the existence of a thread.                        
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_exit(void *value);
// \subsection{Pthread thread specific data}                               
//                                                                         
// Thread specific data offers a possibility to quickly look up a value that may be 
// different for every thread.                                             
//                                                                         
// [[pthread_key_create]] creates an unique key visible to all threads in a 
// process.                                                                
//                                                                         
// <Pthreads function declarations>=                                       
__BEGIN_DECLS
typedef void (*GUSIPThreadKeyDestructor)(void *);
__END_DECLS

int pthread_key_create(pthread_key_t * key, GUSIPThreadKeyDestructor destructor);
// [[pthread_key_delete]] deletes a key, but does not call any destructors.
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_key_delete(pthread_key_t key);
// [[pthread_getspecific]] returns the thread specific value for a key.    
//                                                                         
// <Pthreads function declarations>=                                       
void * pthread_getspecific(pthread_key_t key);
// [[pthread_setspecific]] sets a new thread specific value for a key.     
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_setspecific(pthread_key_t key, void * value);
// \subsection{Synchronization mechanisms of PThreads}                     
//                                                                         
// Since we're only dealing with cooperative threads, all synchronization  
// mechanisms can be implemented using means that might look naive to a student
// of computer science, but that actually work perfectly well in our case. 
//                                                                         
// We currently don't support mutex and condition variable attributes.     
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_mutex_init(pthread_mutex_t * mutex, const pthread_mutexattr_t *);
int pthread_mutex_destroy(pthread_mutex_t * mutex);
// Lock may create the queue if it was allocated statically. Mutexes are implemented
// as a queue of context, with the frontmost context holding the lock. Simple enough,
// isn't it?                                                               
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_mutex_lock(pthread_mutex_t * mutex);
// <Pthreads function declarations>=                                       
int pthread_mutex_trylock(pthread_mutex_t * mutex);
// Unlocking pops us off the queue and wakes up the new lock owner.        
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_mutex_unlock(pthread_mutex_t * mutex);
// Condition variables in some respects work very similar to mutexes.      
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_cond_init(pthread_cond_t * cond, const pthread_condattr_t *);
int pthread_cond_destroy(pthread_cond_t * cond);
// [[pthread_cond_wait]] releases the mutex, sleeps on the condition variable,
// and reacquires the mutex.                                               
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_cond_wait(pthread_cond_t * cond, pthread_mutex_t * mutex);
// [[pthread_cond_timedwait]] adds a timeout value (But it still could block
// indefinitely trying to reacquire the mutex). Note that the timeout specifies
// an absolute wakeup time, not an interval.                               
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_cond_timedwait(
		pthread_cond_t * cond, pthread_mutex_t * mutex, 
		const struct timespec * patience);
// [[pthread_cond_signal]] wakes up a context from the queue. Since we typically
// still hold the associated mutex, it would be a bad idea (though not a disastrous
// one) to put a yield in here.                                            
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_cond_signal(pthread_cond_t * cond);
// [[pthread_cond_broadcast]] wakes up a the entire queue (but only one context
// will get the mutex).                                                    
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_cond_broadcast(pthread_cond_t * cond);
// \subsection{Pthread varia}                                              
//                                                                         
// [[pthread_self]] returns the current thread.                            
//                                                                         
// <Pthreads function declarations>=                                       
pthread_t pthread_self(void);
// [[pthread_equal]] compares two thread handles.                          
//                                                                         
// <Pthreads function declarations>=                                       
int pthread_equal(pthread_t t1, pthread_t t2);
// [[pthread_once]] calls a routines, guaranteeing that it will be called exactly
// once per process.                                                       
//                                                                         
// <Pthreads function declarations>=                                       
__BEGIN_DECLS
typedef void (*GUSIPThreadOnceProc)(void);
__END_DECLS

int pthread_once(pthread_once_t * once_block, GUSIPThreadOnceProc proc);
__END_DECLS

#endif /* _PTHREAD_H_ */
