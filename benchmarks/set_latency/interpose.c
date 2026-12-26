// Phase probe for detent set: loaded with DYLD_INSERT_LIBRARIES into detent and detent-authority, it
// timestamps the calls that can hold a set (flushes, file and socket I/O, blocking waits) on the
// system-wide CLOCK_UPTIME_RAW and writes one line per call to $SETPROBE_OUT/<program>.<pid>.log.
// Flushes and long waits carry their callers' return addresses (image and offset) for atos.
#define _DARWIN_C_SOURCE
#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/event.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#define INTERPOSE(replacement, replacee)                                                              \
	__attribute__((used)) static const struct {                                                       \
		const void *a, *b;                                                                            \
	} interpose_##replacee __attribute__((section("__DATA,__interpose"))) = {(const void *)&replacement, \
																			  (const void *)&replacee}

enum { kFrames = 8, kCapacity = 1 << 15, kWaitNs = 200000 };

typedef struct {
	uint64_t start, duration, thread;
	const char *kind;
	int64_t fd, arg, result;
	int frames;
	void *frame[kFrames];
} Event;

static Event g_events[kCapacity];
static int g_count, g_out = -1, g_enabled = -1;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static uint64_t now(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

static int enabled(void) {
	if (g_enabled < 0) g_enabled = getenv("SETPROBE_OUT") != NULL;
	return g_enabled;
}

static void flush_locked(void) {
	if (!g_count) return;
	if (g_out < 0) {
		char path[1024];
		snprintf(path, sizeof path, "%s/%s.%d.log", getenv("SETPROBE_OUT"), getprogname(), getpid());
		g_out = open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
	}
	char line[2048];
	for (int i = 0; i < g_count; ++i) {
		const Event *e = &g_events[i];
		int n = snprintf(line, sizeof line, "%llu %llu %llu %s %lld %lld %lld", (unsigned long long)e->start,
						 (unsigned long long)e->duration, (unsigned long long)e->thread, e->kind, (long long)e->fd,
						 (long long)e->arg, (long long)e->result);
		for (int f = 0; f < e->frames && n < (int)sizeof line - 256; ++f) {
			Dl_info info;
			if (dladdr(e->frame[f], &info) && info.dli_fname)
				n += snprintf(line + n, sizeof line - n, " %s@%p@%p", info.dli_fname, info.dli_fbase, e->frame[f]);
		}
		line[n++] = '\n';
		if (g_out >= 0) write(g_out, line, (size_t)n);
	}
	g_count = 0;
}

static void record(const char *kind, uint64_t start, int64_t fd, int64_t arg, int64_t result, int frames) {
	const uint64_t end = now();
	Event e = {start, end - start, 0, kind, fd, arg, result, 0, {0}};
	pthread_threadid_np(NULL, &e.thread);
	if (frames) e.frames = backtrace(e.frame, kFrames);
	pthread_mutex_lock(&g_lock);
	if (g_count == kCapacity) flush_locked();
	g_events[g_count++] = e;
	pthread_mutex_unlock(&g_lock);
}

static void child_after_fork(void) {
	g_count = 0; // the parent writes what it recorded; the child starts its own file
	g_out = -1;
}

__attribute__((constructor)) static void probe_start(void) {
	if (!enabled()) return;
	pthread_atfork(NULL, NULL, child_after_fork);
	record("start", now(), -1, 0, 0, 0);
}

__attribute__((destructor)) static void probe_end(void) {
	if (!enabled()) return;
	record("exit", now(), -1, 0, 0, 0);
	pthread_mutex_lock(&g_lock);
	flush_locked();
	pthread_mutex_unlock(&g_lock);
}

// Writes the buffer at most every 500 ms from an event loop's wait, so a daemon's file stays current.
static void maybe_flush(void) {
	static uint64_t last;
	const uint64_t t = now();
	if (t - last < 500000000ull) return;
	last = t;
	pthread_mutex_lock(&g_lock);
	flush_locked();
	pthread_mutex_unlock(&g_lock);
}

static int probe_fcntl(int fd, int cmd, ...) {
	va_list ap;
	va_start(ap, cmd);
	void *arg = va_arg(ap, void *);
	va_end(ap);
	if (!enabled() || (cmd != F_FULLFSYNC && cmd != F_BARRIERFSYNC)) return fcntl(fd, cmd, arg);
	const uint64_t t = now();
	const int r = fcntl(fd, cmd, arg);
	record(cmd == F_FULLFSYNC ? "fullfsync" : "barrierfsync", t, fd, 0, r, 1);
	return r;
}
INTERPOSE(probe_fcntl, fcntl);

static int probe_fsync(int fd) {
	const uint64_t t = now();
	const int r = fsync(fd);
	if (enabled()) record("fsync", t, fd, 0, r, 1);
	return r;
}
INTERPOSE(probe_fsync, fsync);

extern int fdatasync(int fd);
static int probe_fdatasync(int fd) {
	const uint64_t t = now();
	const int r = fdatasync(fd);
	if (enabled()) record("fdatasync", t, fd, 0, r, 1);
	return r;
}
INTERPOSE(probe_fdatasync, fdatasync);

#define IO(name, kind, signature, call, fdarg, bytes)                         \
	static ssize_t probe_##name signature {                                   \
		const uint64_t t = now();                                             \
		const ssize_t r = call;                                               \
		if (enabled()) record(kind, t, fdarg, (int64_t)(bytes), r, 0);         \
		return r;                                                             \
	}                                                                         \
	INTERPOSE(probe_##name, name)

IO(read, "read", (int fd, void *b, size_t n), read(fd, b, n), fd, n);
IO(write, "write", (int fd, const void *b, size_t n), write(fd, b, n), fd, n);
IO(readv, "readv", (int fd, const struct iovec *v, int c), readv(fd, v, c), fd, c);
IO(writev, "writev", (int fd, const struct iovec *v, int c), writev(fd, v, c), fd, c);
IO(pread, "pread", (int fd, void *b, size_t n, off_t o), pread(fd, b, n, o), fd, n);
IO(pwrite, "pwrite", (int fd, const void *b, size_t n, off_t o), pwrite(fd, b, n, o), fd, n);
IO(preadv, "preadv", (int fd, const struct iovec *v, int c, off_t o), preadv(fd, v, c, o), fd, c);
IO(pwritev, "pwritev", (int fd, const struct iovec *v, int c, off_t o), pwritev(fd, v, c, o), fd, c);
IO(recv, "recv", (int fd, void *b, size_t n, int f), recv(fd, b, n, f), fd, n);
IO(send, "send", (int fd, const void *b, size_t n, int f), send(fd, b, n, f), fd, n);
IO(recvfrom, "recvfrom", (int fd, void *b, size_t n, int f, struct sockaddr *a, socklen_t *l),
   recvfrom(fd, b, n, f, a, l), fd, n);
IO(sendto, "sendto", (int fd, const void *b, size_t n, int f, const struct sockaddr *a, socklen_t l),
   sendto(fd, b, n, f, a, l), fd, n);
IO(recvmsg, "recvmsg", (int fd, struct msghdr *m, int f), recvmsg(fd, m, f), fd, f);
IO(sendmsg, "sendmsg", (int fd, const struct msghdr *m, int f), sendmsg(fd, m, f), fd, f);

static int probe_connect(int fd, const struct sockaddr *a, socklen_t l) {
	const uint64_t t = now();
	const int r = connect(fd, a, l);
	if (enabled()) record("connect", t, fd, 0, r, 0);
	return r;
}
INTERPOSE(probe_connect, connect);

static int probe_accept(int fd, struct sockaddr *a, socklen_t *l) {
	const uint64_t t = now();
	const int r = accept(fd, a, l);
	if (enabled()) record("accept", t, fd, 0, r, 0);
	return r;
}
INTERPOSE(probe_accept, accept);

static int probe_close(int fd) {
	const uint64_t t = now();
	const int r = close(fd);
	if (enabled()) record("close", t, fd, 0, r, 0);
	return r;
}
INTERPOSE(probe_close, close);

// An exec replaces the image without running destructors: what this one recorded is written first.
static int probe_execve(const char *path, char *const argv[], char *const envp[]) {
	if (enabled()) {
		record("exec", now(), -1, 0, 0, 0);
		pthread_mutex_lock(&g_lock);
		flush_locked();
		pthread_mutex_unlock(&g_lock);
	}
	return execve(path, argv, envp);
}
INTERPOSE(probe_execve, execve);

static int probe_rename(const char *from, const char *to) {
	const uint64_t t = now();
	const int r = rename(from, to);
	if (enabled()) record("rename", t, -1, 0, r, 1);
	return r;
}
INTERPOSE(probe_rename, rename);

static int probe_renameat(int a, const char *from, int b, const char *to) {
	const uint64_t t = now();
	const int r = renameat(a, from, b, to);
	if (enabled()) record("renameat", t, b, 0, r, 1);
	return r;
}
INTERPOSE(probe_renameat, renameat);

// Waits: recorded when they block at least kWaitNs, with the caller for the ones that sleep.
static int64_t timeout_ns(const struct timespec *t) {
	return t ? (int64_t)t->tv_sec * 1000000000 + t->tv_nsec : -1;
}

static int probe_kevent(int kq, const struct kevent *c, int nc, struct kevent *e, int ne, const struct timespec *t) {
	const uint64_t start = now();
	const int r = kevent(kq, c, nc, e, ne, t);
	if (enabled()) {
		if (now() - start >= kWaitNs) record("kevent", start, kq, timeout_ns(t), r, 0);
		maybe_flush();
	}
	return r;
}
INTERPOSE(probe_kevent, kevent);

static int probe_kevent64(int kq, const struct kevent64_s *c, int nc, struct kevent64_s *e, int ne, unsigned flags,
						  const struct timespec *t) {
	const uint64_t start = now();
	const int r = kevent64(kq, c, nc, e, ne, flags, t);
	if (enabled()) {
		if (now() - start >= kWaitNs) record("kevent64", start, kq, timeout_ns(t), r, 0);
		maybe_flush();
	}
	return r;
}
INTERPOSE(probe_kevent64, kevent64);

static int probe_poll(struct pollfd *f, nfds_t n, int timeout) {
	const uint64_t start = now();
	const int r = poll(f, n, timeout);
	if (enabled() && now() - start >= kWaitNs) record("poll", start, n ? f[0].fd : -1, timeout, r, 1);
	return r;
}
INTERPOSE(probe_poll, poll);

static int probe_nanosleep(const struct timespec *t, struct timespec *left) {
	const uint64_t start = now();
	const int r = nanosleep(t, left);
	if (enabled()) record("nanosleep", start, -1, timeout_ns(t), r, 1);
	return r;
}
INTERPOSE(probe_nanosleep, nanosleep);

static int probe_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) {
	const uint64_t start = now();
	const int r = pthread_cond_wait(c, m);
	if (enabled() && now() - start >= kWaitNs) record("condwait", start, -1, -1, r, 1);
	return r;
}
INTERPOSE(probe_cond_wait, pthread_cond_wait);

static int probe_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *t) {
	const uint64_t start = now();
	const int r = pthread_cond_timedwait(c, m, t);
	if (enabled() && now() - start >= kWaitNs) record("condtimedwait", start, -1, timeout_ns(t), r, 1);
	return r;
}
INTERPOSE(probe_cond_timedwait, pthread_cond_timedwait);

extern int __ulock_wait(uint32_t operation, void *address, uint64_t value, uint32_t timeout_us);
static int probe_ulock_wait(uint32_t operation, void *address, uint64_t value, uint32_t timeout_us) {
	const uint64_t start = now();
	const int r = __ulock_wait(operation, address, value, timeout_us);
	if (enabled() && now() - start >= kWaitNs) record("ulockwait", start, -1, timeout_us, r, 1);
	return r;
}
INTERPOSE(probe_ulock_wait, __ulock_wait);
