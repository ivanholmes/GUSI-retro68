/*  Metrowerks Standard Library  Version 2.4  1998 March 10  */

/*  $Date: 1999/05/29 06:30:53 $ 
 *  $Revision: 1.4 $ 
 *  $NoKeywords: $ 
 *
 *		Copyright © 1995-1998 Metrowerks, Inc.
 *		All rights reserved.
 */
 
/*
 *	errno.h
*/

#ifndef _ERRNO_H
#define _ERRNO_H

#ifdef __MWERKS__
#include <cerrno>
#else
#include <mpw/errno.h>
#endif

#include <sys/errno.h>

#if defined(__cplusplus) && defined(_MSL_USING_NAMESPACE) && (__MSL__ < 0x5000)
	using namespace std;
#endif

#endif

/*
 * Change record
 * hh 971206 Created.
*/
