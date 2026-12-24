/* detent get's agent stand-in for launch.sh: appends one start to its record, the fields of the exec
 * the kernel took from its parent as passed (compiled, so no shell adds a variable): the file that runs
 * by its physical path, argv, the working directory, the umask, the open descriptors below 64 with
 * their kinds, and the environment sorted bytewise. Then it fails its start as an agent does: one line
 * on its stderr, which get passes on, and exit 3, so detent get does not wait for a generation. The
 * record goes to $LAUNCH_RECORD, else to ./launch-record.orphan. */
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(__FreeBSD__)
#include <sys/sysctl.h>
#endif

extern char **environ;

/* The image the kernel runs, from the platform's own record of it (never argv[0]), resolved. */
static int executable(char *out) {
	char found[PATH_MAX];
#if defined(__APPLE__)
	uint32_t size = sizeof found;
	if (_NSGetExecutablePath(found, &size) != 0)
		return -1;
#elif defined(__FreeBSD__)
	int name[] = {CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
	size_t size = sizeof found;
	if (sysctl(name, 4, found, &size, NULL, 0) != 0)
		return -1;
#else
	ssize_t size = readlink("/proc/self/exe", found, sizeof found - 1);
	if (size < 0)
		return -1;
	found[size] = '\0';
#endif
	return realpath(found, out) ? 0 : -1;
}

static const char *kind(mode_t mode) {
	if (S_ISREG(mode)) return "file";
	if (S_ISCHR(mode)) return "character";
	if (S_ISDIR(mode)) return "directory";
	if (S_ISFIFO(mode)) return "fifo";
	if (S_ISSOCK(mode)) return "socket";
	return "other";
}

static int bytewise(const void *a, const void *b) {
	return strcmp(*(char *const *)a, *(char *const *)b);
}

int main(int argc, char **argv) {
	struct stat info[64]; /* the descriptors inherited, before this program opens one */
	int inherited[64];
	for (int fd = 0; fd < 64; fd++)
		inherited[fd] = fcntl(fd, F_GETFD) != -1 && fstat(fd, &info[fd]) == 0;
	const mode_t mask = umask(0);
	umask(mask);
	char program[PATH_MAX], cwd[PATH_MAX];
	if (executable(program) != 0)
		strcpy(program, "(unknown)");
	if (!getcwd(cwd, sizeof cwd))
		strcpy(cwd, "(unknown)");
	size_t count = 0;
	while (environ[count])
		count++;
	char **sorted = malloc((count + 1) * sizeof *sorted);
	if (!sorted)
		return 4;
	memcpy(sorted, environ, count * sizeof *sorted);
	qsort(sorted, count, sizeof *sorted, bytewise);

	const char *path = getenv("LAUNCH_RECORD");
	FILE *out = fopen(path ? path : "launch-record.orphan", "a");
	if (!out)
		return 4;
	fprintf(out, "start %s\n", program);
	for (int i = 0; i < argc; i++)
		fprintf(out, "argv[%d]=%s\n", i, argv[i]);
	fprintf(out, "cwd %s\n", cwd);
	fprintf(out, "umask %04o\n", (unsigned)mask);
	for (int fd = 0; fd < 64; fd++)
		if (inherited[fd])
			fprintf(out, "fd %d %s\n", fd, kind(info[fd].st_mode));
	for (size_t i = 0; i < count; i++)
		fprintf(out, "env %s\n", sorted[i]);
	fclose(out);
	fprintf(stderr, "detent-agent: launch_recorder: startup failed (exit 3)\n");
	return 3;
}
