#pragma once
#include <string>
#include <mutex>
inline std::mutex cosmeticCatalogMutex;
inline int savedCamoSelection=0;
inline bool pendingCosmeticRestore=false;
inline std::string savedCosmeticTarget;

#include <map>
inline std::map<std::string,std::string> savedWeaponSelections;
inline bool clearRestoredCamo=false;

#include <cstdint>
inline std::uint64_t cosmeticRestoreGeneration=0;
