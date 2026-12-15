/* Automated GUSI runtime tests for Retro68 / Mac OS 9.
   Prints PASS/FAIL lines to the console and writes GUSITEST:results.txt. */

#define GUSI_SOURCE
#include <GUSIConfig.h>
#include <GUSIDescriptor.h>
#include <GUSIBasics.h>
#include <GUSIContext.h>
#include <GUSITimer.h>
#include <sys/cdefs.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>
#include <Files.h>
#include <LowMem.h>

__BEGIN_DECLS
void GUSIwithOTInetSockets();
void GUSIwithNullSockets();
__END_DECLS

extern "C" void GUSISetupFactories()
{
	GUSIwithOTInetSockets();
}

extern "C" void GUSISetupDevices()
{
	GUSIwithNullSockets();
}

static GUSIConfiguration::FileSuffix sSuffices[] = {
	"txt", 'TEXT', 'ttxt',
	"", '????', '????'
};

extern "C" void GUSISetupConfig()
{
	GUSIConfiguration * config =
		GUSIConfiguration::CreateInstance(GUSIConfiguration::kNoResource);

	config->ConfigureSuffices(
		sizeof(sSuffices)/sizeof(GUSIConfiguration::FileSuffix)-1, sSuffices);
}

#define TEST_RESULT "results.txt"
#define TEST_TMP    "gusi_io.tmp"
#define TEST_TMP2   "gusi_io2.tmp"
#define TEST_DIR    "gusi_dir"

static FILE * gResults;
static int gPass;
static int gFail;
static char gDetail[160];

static void report(const char * name, bool ok, const char * detail)
{
	if (ok) {
		++gPass;
		printf("PASS %s\n", name);
		if (gResults)
			fprintf(gResults, "PASS %s\n", name);
	} else {
		++gFail;
		printf("FAIL %s: %s\n", name, detail ? detail : "failed");
		if (gResults)
			fprintf(gResults, "FAIL %s: %s\n", name, detail ? detail : "failed");
	}
	if (gResults)
		fflush(gResults);
	fflush(stdout);
}

static bool test_console_write()
{
	const char msg[] = "GUSITEST console write\n";
	ssize_t n = write(1, msg, sizeof(msg)-1);
	if (n != (ssize_t)(sizeof(msg)-1))
		return false;
	return write(2, msg, sizeof(msg)-1) == (ssize_t)(sizeof(msg)-1);
}

static bool test_file_io()
{
	unlink(TEST_TMP);
	unlink(TEST_TMP2);
	int fd = open(TEST_TMP, O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fd < 0)
		return false;
	const char msg[] = "hello gusi";
	ssize_t n = write(fd, msg, 10);
	if (n != 10) { close(fd); return false; }
	if (lseek(fd, 0, SEEK_SET) != 0) { close(fd); return false; }
	char buf[32];
	memset(buf, 0, sizeof(buf));
	n = read(fd, buf, 10);
	if (n != 10 || memcmp(buf, msg, 10) != 0) { close(fd); return false; }
	struct stat st;
	if (fstat(fd, &st) != 0 || st.st_size != 10) { close(fd); return false; }
	if (close(fd) != 0)
		return false;
	if (stat(TEST_TMP, &st) != 0 || st.st_size != 10)
		return false;
	if (rename(TEST_TMP, TEST_TMP2) != 0)
		return false;
	if (stat(TEST_TMP, &st) == 0 || errno != ENOENT)
		return false;
	if (unlink(TEST_TMP2) != 0)
		return false;
	return stat(TEST_TMP2, &st) != 0;
}

static bool test_stdio_file()
{
	const char * path = TEST_TMP;
	remove(path);
	FILE * f = fopen(path, "w");
	if (!f)
		return false;
	if (fputs("stdio works\n", f) < 0) { fclose(f); return false; }
	if (fclose(f) != 0)
		return false;
	f = fopen(path, "r");
	if (!f)
		return false;
	char buf[32];
	memset(buf, 0, sizeof(buf));
	bool ok = fgets(buf, sizeof(buf), f) != NULL && strcmp(buf, "stdio works\n") == 0;
	fclose(f);
	if (remove(path) != 0)
		ok = false;
	return ok;
}

static bool test_mkdir_rmdir()
{
	rmdir(TEST_DIR);
	if (mkdir(TEST_DIR, 0777) != 0)
		return false;
	struct stat st;
	if (stat(TEST_DIR, &st) != 0 || !S_ISDIR(st.st_mode))
		return false;
	if (rmdir(TEST_DIR) != 0)
		return false;
	return stat(TEST_DIR, &st) != 0;
}

static bool test_pipe_select()
{
	int fds[2];
	if (pipe(fds) != 0)
		return false;
	const char msg[] = "pipe";
	if (write(fds[1], msg, 4) != 4) {
		close(fds[0]); close(fds[1]);
		return false;
	}
	fd_set rfds;
	FD_ZERO(&rfds);
	FD_SET(fds[0], &rfds);
	struct timeval tv;
	tv.tv_sec = 0;
	tv.tv_usec = 0;
	int r = select(fds[0]+1, &rfds, NULL, NULL, &tv);
	char buf[8];
	ssize_t n = read(fds[0], buf, 4);
	close(fds[0]);
	close(fds[1]);
	return r == 1 && FD_ISSET(fds[0], &rfds) && n == 4 && memcmp(buf, msg, 4) == 0;
}

static bool test_timer()
{
	unsigned long start = LMGetTicks();
	GUSITimer timer;
	timer.Sleep(20);
	bool expired = false;
	while (!(expired = timer.Expired()) && (LMGetTicks() - start) < 180)
		GUSIContext::Yield(kGUSIPoll);
	return expired;
}

static pthread_mutex_t gMutex = PTHREAD_MUTEX_INITIALIZER;
static int gShared;

static void * test_thread_proc(void *)
{
	pthread_mutex_lock(&gMutex);
	++gShared;
	pthread_mutex_unlock(&gMutex);
	return (void *)0x1234;
}

static bool test_pthread()
{
	gShared = 0;
	pthread_t t;
	if (pthread_create(&t, NULL, test_thread_proc, NULL) != 0)
		return false;
	void * result = NULL;
	if (pthread_join(t, &result) != 0)
		return false;
	return gShared == 1 && result == (void *)0x1234;
}

static bool test_socket_create()
{
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0)
		return false;
	return close(fd) == 0;
}

static bool test_errno()
{
	struct stat st;
	errno = 0;
	if (stat("does_not_exist_xyz", &st) == 0)
		return false;
	return errno == ENOENT;
}


static bool test_dns_localhost()
{
	long id = gethostid();
	hostent * h = gethostbyname("localhost");
	if (!h || !h->h_addr_list || !h->h_addr_list[0]) {
		snprintf(gDetail, sizeof(gDetail), "gethostid=%08lx h_errno=%d", id, h_errno);
		return false;
	}
	return true;
}

static bool test_dns_external()
{
	hostent * h = gethostbyname("example.com");
	if (!h || !h->h_addr_list || !h->h_addr_list[0]) {
		snprintf(gDetail, sizeof(gDetail), "h_errno=%d", h_errno);
		return false;
	}
	return true;
}

static bool test_tcp_echo()
{
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) {
		snprintf(gDetail, sizeof(gDetail), "socket=%d errno=%d", s, errno);
		return false;
	}
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(34567);
	addr.sin_addr.s_addr = inet_addr("10.0.2.2");
	if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		snprintf(gDetail, sizeof(gDetail), "connect errno=%d", errno);
		close(s);
		return false;
	}
	const char msg[] = "GUSI-TCP";
	char buf[16];
	if (send(s, msg, 8, 0) != 8) {
		snprintf(gDetail, sizeof(gDetail), "send errno=%d", errno);
		close(s);
		return false;
	}
	ssize_t n = recv(s, buf, 8, 0);
	close(s);
	if (n != 8 || memcmp(buf, msg, 8) != 0) {
		snprintf(gDetail, sizeof(gDetail), "recv=%ld errno=%d", (long)n, errno);
		return false;
	}
	return true;
}

static bool test_udp_echo()
{
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0)
		return false;
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(34567);
	addr.sin_addr.s_addr = inet_addr("10.0.2.2");
	const char msg[] = "GUSI-UDP";
	ssize_t sent = sendto(s, msg, 8, 0, (struct sockaddr *)&addr, sizeof(addr));
	if (sent != 8) {
		snprintf(gDetail, sizeof(gDetail), "sendto=%ld errno=%d", (long)sent, errno);
		close(s);
		return false;
	}
	fd_set rfds;
	FD_ZERO(&rfds);
	FD_SET(s, &rfds);
	struct timeval tv;
	tv.tv_sec = 5;
	tv.tv_usec = 0;
	int r = select(s+1, &rfds, NULL, NULL, &tv);
	if (r != 1) {
		snprintf(gDetail, sizeof(gDetail), "select=%d errno=%d", r, errno);
		close(s);
		return false;
	}
	char buf[16];
	struct sockaddr_in from;
	socklen_t fromlen = sizeof(from);
	ssize_t n = recvfrom(s, buf, 8, 0, (struct sockaddr *)&from, &fromlen);
	close(s);
	if (n != 8 || memcmp(buf, msg, 8) != 0) {
		snprintf(gDetail, sizeof(gDetail), "recv=%ld errno=%d", (long)n, errno);
		return false;
	}
	return true;
}

int main()
{
	gResults = fopen(TEST_RESULT, "w");
	if (!gResults) {
		printf("WARNING: could not open %s (errno %d)\n", TEST_RESULT, errno);
		gResults = fopen("results.txt", "w");
	}
	if (gResults)
		fprintf(gResults, "GUSITEST version 1\n");

	report("console_write", test_console_write(), "write(1/2) failed");
	report("file_io", test_file_io(), "open/read/write/lseek/stat/rename/unlink failed");
	report("stdio_file", test_stdio_file(), "newlib fopen/fputs/fgets/remove failed");
	report("mkdir_rmdir", test_mkdir_rmdir(), "mkdir/rmdir/stat failed");
	report("pipe_select", test_pipe_select(), "pipe/select/read failed");
	report("timer", test_timer(), "GUSITimer/GUSITime failed");
	report("pthread", test_pthread(), "pthread_create/join/mutex failed");
	report("socket_create", test_socket_create(), "socket/close failed");
	gDetail[0] = 0;
	report("dns_localhost", test_dns_localhost(), gDetail[0] ? gDetail : "gethostbyname(localhost) failed");
	gDetail[0] = 0;
	report("dns_external", test_dns_external(), gDetail[0] ? gDetail : "gethostbyname(example.com) failed");
	gDetail[0] = 0;
	report("tcp_echo", test_tcp_echo(), gDetail[0] ? gDetail : "TCP echo to 10.0.2.2:34567 failed");
	gDetail[0] = 0;
	report("udp_echo", test_udp_echo(), gDetail[0] ? gDetail : "UDP echo to 10.0.2.2:34567 failed");
	report("errno", test_errno(), "stat errno mismatch");

	printf("SUMMARY pass=%d fail=%d\n", gPass, gFail);
	if (gResults) {
		fprintf(gResults, "SUMMARY pass=%d fail=%d\n", gPass, gFail);
		fflush(gResults);
		fclose(gResults);
	}
	fflush(stdout);
	/* Make sure the result volume is flushed before returning to Finder. */
	FlushVol(NULL, 0);
	return gFail ? 1 : 0;
}
