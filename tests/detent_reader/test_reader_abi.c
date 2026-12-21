/* Release 1's C ABI, frozen at the tag (docs/DEPENDENCY_UPGRADES.md, "Upgrade and rollback"): each
 * field's offset, each struct's size at least release 1's, each status value and name, the version
 * symbols and the mapping floor. Every check runs and prints one FAIL line when it differs: a change
 * to a frozen byte fails the run, never the build. Compiled as C against the shared library the
 * bindings load. */
#include "detent/reader.h"
#include "detent/version.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check_size(const char *what, size_t found, size_t expected) {
	if (found != expected) {
		printf("FAIL %s is %zu, release 1 froze %zu\n", what, found, expected);
		++failures;
	}
}
static void check_at_least(const char *what, size_t found, size_t release1) {
	if (found < release1) {
		printf("FAIL sizeof(%s) is %zu, below release 1's %zu\n", what, found, release1);
		++failures;
	}
}
static void check_text(const char *what, const char *found, const char *expected) {
	if (!found || strcmp(found, expected) != 0) {
		printf("FAIL %s is \"%s\", release 1 froze \"%s\"\n", what, found ? found : "(null)", expected);
		++failures;
	}
}
/* "<MAJOR.MINOR.PATCH>+<commit>": the release this header names and 7 to 40 lowercase hex digits. */
static void check_version(const char *version) {
	const size_t release = strlen(DETENT_VERSION_STRING);
	size_t digits = 0;
	if (!version || strncmp(version, DETENT_VERSION_STRING, release) != 0 || version[release] != '+') {
		printf("FAIL detent_version() is \"%s\", not \"" DETENT_VERSION_STRING "+<commit>\"\n", version ? version : "(null)");
		++failures;
		return;
	}
	for (const char *at = version + release + 1; *at; ++at, ++digits)
		if (!((*at >= '0' && *at <= '9') || (*at >= 'a' && *at <= 'f')))
			break;
	if (digits < 7 || digits > 40 || version[release + 1 + digits] != '\0') {
		printf("FAIL detent_version() is \"%s\": its commit is not 7 to 40 lowercase hex digits\n", version);
		++failures;
	}
}

#define OFFSET(type, field, expected) check_size("offsetof(" #type ", " #field ")", offsetof(type, field), expected)
#define STATUS(value, number) check_size(#value, (size_t)(value), number)
#define STATUS_NAME(value, name) check_text("detent_status_name(" #value ")", detent_status_name(value), name)

int main(void) {
	/* Release 1's platforms are LP64 (64-bit macOS, Linux and FreeBSD); its table is theirs. */
	if (sizeof(void *) != 8 || sizeof(size_t) != 8) {
		printf("FAIL no release-1 ABI table for this data model (pointer %zu bytes)\n", sizeof(void *));
		return 1;
	}
	check_size("DETENT_ABI_VERSION", DETENT_ABI_VERSION, 1);
	check_size("detent_abi_version()", detent_abi_version(), 1);
	check_size("DETENT_MINIMUM_MAPPING_BYTES", DETENT_MINIMUM_MAPPING_BYTES, 1055136);

	OFFSET(detent_str, data, 0);
	OFFSET(detent_str, size, 8);
	check_size("sizeof(detent_str)", sizeof(detent_str), 16); /* passed by value: never grows */

	OFFSET(detent_open_options, size, 0);
	OFFSET(detent_open_options, store, 8);
	OFFSET(detent_open_options, namespaces, 24);
	OFFSET(detent_open_options, namespace_count, 32);
	OFFSET(detent_open_options, publisher_uid, 40);
	OFFSET(detent_open_options, mapping_bytes, 48);
	check_at_least("detent_open_options", sizeof(detent_open_options), 56); /* grows by `size` */

	check_size("sizeof(detent_status)", sizeof(detent_status), 4);
	STATUS(DETENT_OK, 0);
	STATUS(DETENT_MISSING, 1);
	STATUS(DETENT_INVALID_NAME, 2);
	STATUS(DETENT_NOT_OPENED, 3);
	STATUS(DETENT_SOURCE_FAILURE, 4);
	STATUS(DETENT_UNAVAILABLE, 5);
	STATUS(DETENT_UNTRUSTED, 6);
	STATUS(DETENT_INVALID_ARGUMENT, 7);
	STATUS(DETENT_NO_MEMORY, 8);
	STATUS(DETENT_IO, 9);
	STATUS_NAME(DETENT_OK, "ok");
	STATUS_NAME(DETENT_MISSING, "missing");
	STATUS_NAME(DETENT_INVALID_NAME, "invalid_name");
	STATUS_NAME(DETENT_NOT_OPENED, "not_opened");
	STATUS_NAME(DETENT_SOURCE_FAILURE, "source_failure");
	STATUS_NAME(DETENT_UNAVAILABLE, "unavailable");
	STATUS_NAME(DETENT_UNTRUSTED, "untrusted");
	STATUS_NAME(DETENT_INVALID_ARGUMENT, "invalid_argument");
	STATUS_NAME(DETENT_NO_MEMORY, "no_memory");
	STATUS_NAME(DETENT_IO, "io");

	check_version(detent_version());

	/* Any status but DETENT_OK is an error, known or not: an open that fails writes no handle. */
	{
		detent_open_options options;
		detent_reader *reader = (detent_reader *)&options;
		detent_status status;
		memset(&options, 0, sizeof options);
		options.size = sizeof options;
		status = detent_open(&options, &reader);
		if (status == DETENT_OK) {
			printf("FAIL detent_open with no store answered DETENT_OK\n");
			++failures;
			detent_close(reader);
		}
	}

	if (failures) {
		printf("FAIL %d release-1 ABI checks\n", failures);
		return 1;
	}
	printf("release-1 ABI holds\n");
	return 0;
}
