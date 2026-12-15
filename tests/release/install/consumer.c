/* A C application of the installed libdetent_reader: the linked library's detent_version(), then the
 * installed detent/version.h's release, one per line (clean_install.sh compares both with the source). */
#include <detent/reader.h>
#include <detent/version.h>
#include <stdio.h>

int main(void) {
  printf("%s\n%s\n", detent_version(), DETENT_VERSION_STRING);
  return detent_abi_version() == DETENT_ABI_VERSION ? 0 : 1;
}
