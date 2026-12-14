/* Minimal DCon interface for the Retro68 port.
   The implementation is in GUSIDiag (RetroConsole-backed) and GUSIDCon. */
#ifndef _DCON_STUB_H_
#define _DCON_STUB_H_
#include <stdarg.h>
#ifdef __cplusplus
extern "C" {
#endif
void dfprintf(const char *log, const char *format, ...);
void vdfprintf(const char *log, const char *format, va_list args);
#ifdef __cplusplus
}
#endif
#endif
