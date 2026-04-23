/* M1 SiN360 Version Definition
 * Single source of truth for firmware version
 */

#ifndef VERSION_H
#define VERSION_H

// Version components
#define M1_VERSION_MAJOR    0
#define M1_VERSION_MINOR    9
#define M1_VERSION_BUILD    0
#define M1_VERSION_RC       5

// Version string for build system
#define M1_VERSION_STRING   "0.9.0.5"

// Combined version number (for comparisons)
#define M1_VERSION_NUMBER   ((M1_VERSION_MAJOR << 24) | (M1_VERSION_MINOR << 16) | (M1_VERSION_BUILD << 8) | M1_VERSION_RC)

#endif /* VERSION_H */