#pragma once

#define OCM_VERSION_MAJOR 0
#define OCM_VERSION_MINOR 0
#define OCM_VERSION_PATCH 0

#define OCM_STR_HELPER(x) #x
#define OCM_STR(x) OCM_STR_HELPER(x)
#define OCM_VERSION_STR  OCM_STR(OCM_VERSION_MAJOR) "." OCM_STR(OCM_VERSION_MINOR) "." OCM_STR(OCM_VERSION_PATCH) "\0"
#define OCM_VERSION_STR_NSTOP OCM_STR(OCM_VERSION_MAJOR) "." OCM_STR(OCM_VERSION_MINOR) "." OCM_STR(OCM_VERSION_PATCH)


// Check if the given version is older than the current version.
#define VERSION_OLDER(major, minor, patch) (\
					(major < OCM_VERSION_MAJOR) || \
					(major == OCM_VERSION_MAJOR && minor < OCM_VERSION_MINOR) || \
					(major == OCM_VERSION_MAJOR && minor == OCM_VERSION_MINOR && patch < OCM_VERSION_PATCH))

// Check if the given version is newer than the current version.
#define VERSION_EQUAL(major, minor, patch) (major == OCM_VERSION_MAJOR && minor == OCM_VERSION_MINOR && patch == OCM_VERSION_PATCH)

// Check if the given version is newer than the current version.
#define VERSION_NEWER(major, minor, patch) (\
					(OCM_VERSION_MAJOR < major) || \
					(major == OCM_VERSION_MAJOR && OCM_VERSION_MINOR < minor ) || \
					(major == OCM_VERSION_MAJOR && minor == OCM_VERSION_MINOR && OCM_VERSION_PATCH < patch))


#define VERSION_OLDER_EQUAL(major, minor, patch) !VERSION_NEWER(major, minor, patch)

#define VERSION_NEWER_EQUAL(major, minor, patch) !VERSION_OLDER(major, minor, patch)