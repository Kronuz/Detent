// detent_version(): the release and commit of the linked library, whatever headers the caller compiled
// against (docs/design/release-candidate.md D12).
#include "detent/reader.h"
#include "detent/version.h"

extern "C" const char *detent_version(void) { return DETENT_VERSION_STRING "+" DETENT_SOURCE_COMMIT; }
