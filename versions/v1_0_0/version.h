#pragma once

#define BIBLIO_VER_MAJOR 1
#define BIBLIO_VER_MINOR 0
#define BIBLIO_VER_PATCH 0
#define BIBLIO_VER_STAGE "Base Release"
#define BIBLIO_VER_STR "1.0.0"
#define BIBLIO_VER_WIDE L"1.0.0"

namespace Biblio::VersionInfo {
constexpr int kMajor = BIBLIO_VER_MAJOR;
constexpr int kMinor = BIBLIO_VER_MINOR;
constexpr int kPatch = BIBLIO_VER_PATCH;
constexpr const char* kStage = BIBLIO_VER_STAGE;
constexpr const char* kVersionString = BIBLIO_VER_STR;
constexpr const wchar_t* kVersionWide = BIBLIO_VER_WIDE;
} // namespace Biblio::VersionInfo
