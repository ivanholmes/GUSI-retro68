/* Retro68 plumbing for GUSI 2:
   - RetroConsole-backed GUSI console device (dev:console / dev:stdin/out/err)
   - newlib stdio syscall layer routed through GUSI descriptors
*/

#include "GUSIInternal.h"
#include "GUSIBasics.h"
#include "GUSIDevice.h"
#include "GUSIDescriptor.h"
#include "GUSIDiag.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <Processes.h>

extern "C" {
ssize_t _consolewrite(int fd, const void *buf, size_t count);
ssize_t _consoleread(int fd, void *buf, size_t count);
}

/* --- RetroConsole device ------------------------------------------------- */

static void GUSIRetroConsoleStat(struct stat * buf)
{
	buf->st_dev			=	'dev ';
	buf->st_ino			=	'cons';
	buf->st_mode		=	S_IFCHR | 0666;
	buf->st_nlink		=	1;
	buf->st_uid			=	0;
	buf->st_gid			=	0;
	buf->st_rdev		=	0;
	buf->st_size		=	0;
	buf->st_atime		=	time(nil);
	buf->st_mtime		=	buf->st_atime;
	buf->st_ctime		=	buf->st_atime;
	buf->st_blksize		=	0;
	buf->st_blocks		=	0;
	buf->st_flags		=	0;
}

class GUSIRetroConsoleSocket : public GUSISocket {
public:
	GUSIRetroConsoleSocket() {}
	virtual ssize_t		read(const GUSIScatterer & buffer);
	virtual ssize_t		write(const GUSIGatherer & buffer);
	virtual int			isatty();
	virtual int			fstat(struct stat * buf);
	virtual bool		Supports(ConfigOption config);
};

ssize_t GUSIRetroConsoleSocket::read(const GUSIScatterer & buffer)
{
	int len = buffer.Length();
	if (len <= 0)
		return 0;
	void * buf = buffer.Buffer();
	if (!buf)
		return GUSISetPosixError(ENOMEM);
	ssize_t n = _consoleread(0, buf, len);
	if (n < 0)
		return GUSISetPosixError(EIO);
	return n;
}

ssize_t GUSIRetroConsoleSocket::write(const GUSIGatherer & buffer)
{
	int len = buffer.Length();
	if (len <= 0)
		return 0;
	const void * buf = buffer.Buffer();
	if (!buf)
		return GUSISetPosixError(ENOMEM);
	ssize_t n = _consolewrite(1, buf, len);
	if (n < 0)
		return GUSISetPosixError(EIO);
	return n;
}

int GUSIRetroConsoleSocket::isatty()
{
	return 1;
}

int GUSIRetroConsoleSocket::fstat(struct stat * buf)
{
	GUSIRetroConsoleStat(buf);
	return 0;
}

bool GUSIRetroConsoleSocket::Supports(ConfigOption config)
{
	return config == kSimpleCalls;
}

class GUSIRetroConsoleDevice : public GUSIDevice {
public:
	static GUSIRetroConsoleDevice * Instance();
	virtual bool		Want(GUSIFileToken & file);
	virtual GUSISocket * open(GUSIFileToken & file, int flags);
	virtual int			stat(GUSIFileToken & file, struct stat * buf);
protected:
	GUSIRetroConsoleDevice() {}
	static GUSIRetroConsoleDevice * sInstance;
};

GUSIRetroConsoleDevice * GUSIRetroConsoleDevice::sInstance;

GUSIRetroConsoleDevice * GUSIRetroConsoleDevice::Instance()
{
	if (!sInstance)
		sInstance = new GUSIRetroConsoleDevice;
	return sInstance;
}

GUSIDevice * GUSIMakeRetro68ConsoleDevice()
{
	return GUSIRetroConsoleDevice::Instance();
}

bool GUSIRetroConsoleDevice::Want(GUSIFileToken & file)
{
	if (!file.IsDevice())
		return false;
	switch (file.WhichRequest()) {
	case GUSIFileToken::kWillOpen:
	case GUSIFileToken::kWillStat:
		return file.StrStdStream(file.Path()) != GUSIFileToken::kNoStdStream;
	default:
		return false;
	}
}

GUSISocket * GUSIRetroConsoleDevice::open(GUSIFileToken &, int)
{
	GUSISocket * sock = new GUSIRetroConsoleSocket;
	if (!sock)
		GUSISetPosixError(ENOMEM);
	return sock;
}

int GUSIRetroConsoleDevice::stat(GUSIFileToken &, struct stat * buf)
{
	GUSIRetroConsoleStat(buf);
	return 0;
}

/* --- GUSI stdio hooks ---------------------------------------------------- */

extern "C" void GUSIStdioClose()
{
	fflush(NULL);
}

extern "C" void GUSIStdioFlush()
{
	fflush(NULL);
}

extern "C" void GUSISetupConsoleStdio()
{
}

/* --- newlib syscall layer ------------------------------------------------- */

struct _reent;
extern "C" int *__errno(void);

static int GUSISetNewlibError(int result)
{
	int error = errno;
	*__errno() = error;
	return result;
}

/* Translate newlib open flags (O_RDONLY=0, O_WRONLY=1, O_RDWR=2,
   O_NONBLOCK=0x4000) to GUSI/BSD flags. */
static int GUSITranslateOpenFlags(int flags)
{
	int out;
	switch (flags & 3) {
	case 0:		out = O_RDONLY; break;
	case 1:		out = O_WRONLY; break;
	case 2:		out = O_RDWR;	break;
	default:	out = O_RDONLY; break;
	}
	if (flags & 0x0008) out |= O_APPEND;
	if (flags & 0x0200) out |= O_CREAT;
	if (flags & 0x0400) out |= O_TRUNC;
	if (flags & 0x0800) out |= O_EXCL;
	if (flags & 0x4000) out |= O_NONBLOCK;
	return out;
}

static int GUSITranslateBackFlags(int flags)
{
	int out;
	switch (flags & O_ACCMODE) {
	case O_RDONLY:	out = 0; break;
	case O_WRONLY:	out = 1; break;
	case O_RDWR:	out = 2; break;
	default:		out = 0; break;
	}
	if (flags & O_APPEND)	out |= 0x0008;
	if (flags & O_CREAT)	out |= 0x0200;
	if (flags & O_TRUNC)	out |= 0x0400;
	if (flags & O_EXCL)	out |= 0x0800;
	if (flags & O_NONBLOCK)	out |= 0x4000;
	return out;
}

/* Mirror of the newlib struct stat layout on this target. GUSI's public
   struct stat has a different layout, so _stat_r/_fstat_r convert. */
struct GUSINewlibStat {
	dev_t		st_dev;
	ino_t		st_ino;
	mode_t		st_mode;
	nlink_t		st_nlink;
	uid_t		st_uid;
	gid_t		st_gid;
	dev_t		st_rdev;
	off_t		st_size;
	struct timespec	st_atim;
	struct timespec	st_mtim;
	struct timespec	st_ctim;
	blksize_t	st_blksize;
	blkcnt_t	st_blocks;
	long		st_spare4[2];
};

static void GUSIConvertStat(const struct stat & from, void * toPtr)
{
	GUSINewlibStat * to = static_cast<GUSINewlibStat *>(toPtr);
	to->st_dev		= from.st_dev;
	to->st_ino		= from.st_ino;
	to->st_mode		= from.st_mode;
	to->st_nlink	= from.st_nlink;
	to->st_uid		= from.st_uid;
	to->st_gid		= from.st_gid;
	to->st_rdev		= from.st_rdev;
	to->st_size		= from.st_size;
	to->st_atim.tv_sec	= from.st_atime;
	to->st_atim.tv_nsec	= 0;
	to->st_mtim.tv_sec	= from.st_mtime;
	to->st_mtim.tv_nsec	= 0;
	to->st_ctim.tv_sec	= from.st_ctime;
	to->st_ctim.tv_nsec	= 0;
	to->st_blksize	= from.st_blksize;
	to->st_blocks	= from.st_blocks;
	to->st_spare4[0] = 0;
	to->st_spare4[1] = 0;
}

extern "C" {

ssize_t _read_r(struct _reent *, int fd, void * buf, size_t count)
{
	ssize_t n = read(fd, buf, count);
	return n < 0 ? GUSISetNewlibError(-1) : n;
}

ssize_t _write_r(struct _reent *, int fd, const void * buf, size_t count)
{
	ssize_t n = write(fd, buf, count);
	return n < 0 ? GUSISetNewlibError(-1) : n;
}

int _open_r(struct _reent *, const char * name, int flags, int mode)
{
	int fd = open(name, GUSITranslateOpenFlags(flags), mode);
	return fd < 0 ? GUSISetNewlibError(-1) : fd;
}

int _close_r(struct _reent *, int fd)
{
	int r = close(fd);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

off_t _lseek_r(struct _reent *, int fd, off_t offset, int whence)
{
	off_t r = lseek(fd, offset, whence);
	return r == (off_t)-1 ? (off_t)GUSISetNewlibError(-1) : r;
}

int _fstat_r(struct _reent *, int fd, void * buf)
{
	struct stat gs;
	int r = fstat(fd, &gs);
	if (r < 0)
		return GUSISetNewlibError(-1);
	GUSIConvertStat(gs, buf);
	return 0;
}

int _stat_r(struct _reent *, const char * name, void * buf)
{
	struct stat gs;
	int r = stat(name, &gs);
	if (r < 0)
		return GUSISetNewlibError(-1);
	GUSIConvertStat(gs, buf);
	return 0;
}

int _isatty_r(struct _reent *, int fd)
{
	int r = isatty(fd);
	if (r < 0)
		return GUSISetNewlibError(0);
	return r;
}

int _fcntl_r(struct _reent *, int fd, int cmd, int arg)
{
	if (cmd == F_SETFL)
		arg = GUSITranslateOpenFlags(arg);
	int r = fcntl(fd, cmd, arg);
	if (r < 0)
		return GUSISetNewlibError(-1);
	if (cmd == F_GETFL)
		r = GUSITranslateBackFlags(r);
	return r;
}

int _mkdir_r(struct _reent *, const char * name, int mode)
{
	int r = mkdir(name, mode);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

int _unlink_r(struct _reent *, const char * name)
{
	int r = unlink(name);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

int _rename_r(struct _reent *, const char * from, const char * to)
{
	int r = rename(from, to);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

int _link_r(struct _reent *, const char * from, const char * to)
{
	int r = link(from, to);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

int _gettimeofday_r(struct _reent *, struct timeval * tp, void *)
{
	int r = gettimeofday(tp, nil);
	return r < 0 ? GUSISetNewlibError(-1) : 0;
}

int _getentropy_r(struct _reent *, void *, size_t)
{
	errno = ENOSYS;
	return GUSISetNewlibError(-1);
}

int _kill_r(struct _reent *, pid_t pid, int sig)
{
	if (pid == 42) {
		_exit(42);
		return 0;
	}
	errno = EINVAL;
	return GUSISetNewlibError(-1);
}

pid_t _getpid_r(struct _reent *)
{
	return 42;
}

int _fork_r(struct _reent *)
{
	errno = ENOSYS;
	return GUSISetNewlibError(-1);
}

int _execve_r(struct _reent *, const char *, char *const *, char *const *)
{
	errno = ENOSYS;
	return GUSISetNewlibError(-1);
}

int _times_r(struct _reent *, void *)
{
	errno = EACCES;
	return GUSISetNewlibError(-1);
}

int _wait_r(struct _reent *, int *)
{
	errno = ECHILD;
	return GUSISetNewlibError(-1);
}

void * _sbrk_r(struct _reent *, ptrdiff_t increment)
{
	return NewPtrClear(increment);
}

void _exit(int status)
{
	(void)status;
	ExitToShell();
	for (;;)
		;
}

int creat(const char * name, ...)
{
	return open(name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
}

} /* extern "C" */
