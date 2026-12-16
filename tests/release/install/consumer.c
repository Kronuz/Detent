/* A C application of the installed libdetent_reader. With no arguments: the linked library's
 * detent_version(), then the installed detent/version.h's release, one per line (clean_install.sh
 * compares both with the source). With a store: one line per probe, "KEY[ hash=H][ switch=S]\tVALUE"
 * or "KEY...\t!STATUS" (compat/cross_version.sh compares them with a fixture's SDK reads).
 *   consumer [STORE PUBLISHER_UID KEY[,hash=H][,switch=S]...] */
#include <detent/reader.h>
#include <detent/version.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static detent_str str(const char *value) {
  detent_str out = {value, value ? strlen(value) : 0};
  return out;
}

static void probe(detent_reader *reader, char *spec) {
  const char *hash = NULL, *switch_value = NULL;
  char *key = strtok(spec, ",");
  for (char *option = strtok(NULL, ","); option; option = strtok(NULL, ",")) {
    if (strncmp(option, "hash=", 5) == 0)
      hash = option + 5;
    else if (strncmp(option, "switch=", 7) == 0)
      switch_value = option + 7;
  }
  int64_t value = 0;
  detent_status status = detent_get(reader, str(key), str(hash), str(switch_value), 0, &value);
  printf("%s%s%s%s%s\t", key, hash ? " hash=" : "", hash ? hash : "", switch_value ? " switch=" : "",
         switch_value ? switch_value : "");
  if (status == DETENT_OK)
    printf("%" PRId64 "\n", value);
  else
    printf("!%s\n", detent_status_name(status));
}

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("%s\n%s\n", detent_version(), DETENT_VERSION_STRING);
    return detent_abi_version() == DETENT_ABI_VERSION ? 0 : 1;
  }
  if (argc < 3)
    return 2;
  detent_open_options options = {0};
  options.size = sizeof options;
  options.store = str(argv[1]);
  options.publisher_uid = (uint32_t)strtoul(argv[2], NULL, 10);
  detent_reader *reader = NULL;
  detent_status status = detent_open(&options, &reader);
  if (status != DETENT_OK) {
    fprintf(stderr, "detent_open: %s\n", detent_status_name(status));
    return 1;
  }
  for (int at = 3; at < argc; ++at)
    probe(reader, argv[at]);
  detent_close(reader);
  return 0;
}
