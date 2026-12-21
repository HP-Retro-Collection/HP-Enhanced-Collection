/* config.h de libdvdcss 1.4.3 pour MSVC (importateur_dvd.exe, Windows 7+) : comme celui de l'agent DVD (mingw), sans les
   en-t?tes POSIX absents de MSVC (unistd.h, strings.h) */
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_IO_H 1
#define HAVE_MEMORY_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_WINDOWS_H 1
#define HAVE_WINIOCTL_H 1
#define HAVE_BROKEN_MKDIR 1
#define PACKAGE "libdvdcss"
#define PACKAGE_NAME "libdvdcss"
#define PACKAGE_STRING "libdvdcss 1.4.3"
#define PACKAGE_TARNAME "libdvdcss"
#define PACKAGE_VERSION "1.4.3"
#define VERSION "1.4.3"
#define STDC_HEADERS 1
#define LIBDVDCSS_STATIC 1
#define PATH_MAX 260
#include <basetsd.h>
typedef SSIZE_T ssize_t;
