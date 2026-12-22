/* detent get's agent stand-in for launch.sh: writes its argv and its environment exactly as exec passed
 * them (compiled, so no shell adds a variable), then exits 3 so detent get does not wait for a
 * generation. The record goes to $LAUNCH_RECORD, else to ./launch-record.orphan. */
#include <stdio.h>
#include <stdlib.h>

extern char **environ;

int main(int argc, char **argv) {
	const char *path = getenv("LAUNCH_RECORD");
	FILE *out = fopen(path ? path : "launch-record.orphan", "w");
	if (!out)
		return 4;
	for (int i = 0; i < argc; i++)
		fprintf(out, "argv[%d]=%s\n", i, argv[i]);
	for (char **entry = environ; *entry; entry++)
		fprintf(out, "env %s\n", *entry);
	fclose(out);
	return 3;
}
