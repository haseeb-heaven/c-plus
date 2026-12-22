export const SAFELIB_HEADERS = {
  '/cplus/sdk/cplus_libc.h': `#ifndef CPLUS_LIBC_H
#define CPLUS_LIBC_H
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#endif
`,
  '/cplus/sdk/cplus_safecrt_upstream.h': `#ifndef CPLUS_SAFECRT_UPSTREAM_H
#define CPLUS_SAFECRT_UPSTREAM_H
#include <stddef.h>
#endif
`
};
