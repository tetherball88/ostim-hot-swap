/*
 * OStimHotSwap Public API — loaded at runtime via LoadLibraryA + GetProcAddress.
 *
 * Drop this header into your SKSE plugin project. Call OHSFindFunctions() once
 * during initialization (e.g., SKSE kDataLoaded message). If it returns true,
 * the OHS* function pointers are ready to use.
 *
 * ABI safety: Only plain C types (uint32_t, int32_t, bool, function pointers)
 * cross the DLL boundary. Safe to include from any compiler or CRT linkage.
 */

#pragma once
#include <cstdint>
#include <windows.h>

using OHSMigrationCallback = void (*)(int32_t newThreadID, void* context);

#ifndef OSTIMHOTSWAP_BUILDING

inline bool (*OHSCanAddActor)(uint32_t threadID, uint32_t actorFormID) = nullptr;
inline bool (*OHSCanRemoveActor)(uint32_t threadID, uint32_t position) = nullptr;
inline bool (*OHSCanSwapActors)(uint32_t threadID, uint32_t posA, uint32_t posB) = nullptr;

inline int32_t (*OHSAddActorToThread)(uint32_t threadID, uint32_t actorFormID,
                                      OHSMigrationCallback onComplete, void* context) = nullptr;
inline int32_t (*OHSAddActorsToThread)(uint32_t threadID, const uint32_t* actorFormIDs, uint32_t actorCount,
                                       OHSMigrationCallback onComplete, void* context) = nullptr;

inline int32_t (*OHSRemoveActorFromThread)(uint32_t threadID, uint32_t position,
                                           OHSMigrationCallback onComplete, void* context) = nullptr;
inline int32_t (*OHSRemoveActorsFromThread)(uint32_t threadID, const uint32_t* positions, uint32_t positionCount,
                                            OHSMigrationCallback onComplete, void* context) = nullptr;

inline int32_t (*OHSSwapActors)(uint32_t threadID, uint32_t posA, uint32_t posB,
                                OHSMigrationCallback onComplete, void* context) = nullptr;

inline uint32_t (*OHSGetSwapPartners)(uint32_t threadID, uint32_t actorFormID,
                                      uint32_t* outPositions, uint32_t maxPositions) = nullptr;

inline uint32_t (*OHSGetAddableActors)(uint32_t threadID, float radius,
                                       uint32_t* outActorFormIDs, uint32_t maxActors) = nullptr;

inline int32_t (*OHSMigrateThread)(uint32_t threadID, const uint32_t* actorFormIDs, uint32_t actorCount,
                                   OHSMigrationCallback onComplete, void* context) = nullptr;
inline int32_t (*OHSAddActorToThreadEx)(uint32_t threadID, uint32_t actorFormID, const char* startingSceneID,
                                        OHSMigrationCallback onComplete, void* context) = nullptr;
inline int32_t (*OHSAddActorsToThreadEx)(uint32_t threadID, const uint32_t* actorFormIDs, uint32_t actorCount,
                                         const char* startingSceneID,
                                         OHSMigrationCallback onComplete, void* context) = nullptr;
inline int32_t (*OHSMigrateThreadToScene)(uint32_t threadID, const uint32_t* actorFormIDs, uint32_t actorCount,
                                          const char* startingSceneID,
                                          OHSMigrationCallback onComplete, void* context) = nullptr;

inline void (*OHSAddActorWithUI)(uint32_t threadID) = nullptr;
inline void (*OHSRemoveActorWithUI)(uint32_t threadID) = nullptr;
inline void (*OHSSwapActorsWithUI)(uint32_t threadID) = nullptr;

inline bool OHSFindFunctions() {
    HMODULE hDLL = LoadLibraryA("OStimHotSwap");
    if (!hDLL) return false;

    OHSCanAddActor = reinterpret_cast<bool (*)(uint32_t, uint32_t)>(
        GetProcAddress(hDLL, "OHSCanAddActor"));
    OHSCanRemoveActor = reinterpret_cast<bool (*)(uint32_t, uint32_t)>(
        GetProcAddress(hDLL, "OHSCanRemoveActor"));
    OHSCanSwapActors = reinterpret_cast<bool (*)(uint32_t, uint32_t, uint32_t)>(
        GetProcAddress(hDLL, "OHSCanSwapActors"));

    OHSAddActorToThread = reinterpret_cast<int32_t (*)(uint32_t, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSAddActorToThread"));
    OHSAddActorsToThread = reinterpret_cast<int32_t (*)(uint32_t, const uint32_t*, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSAddActorsToThread"));

    OHSRemoveActorFromThread = reinterpret_cast<int32_t (*)(uint32_t, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSRemoveActorFromThread"));
    OHSRemoveActorsFromThread = reinterpret_cast<int32_t (*)(uint32_t, const uint32_t*, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSRemoveActorsFromThread"));

    OHSSwapActors = reinterpret_cast<int32_t (*)(uint32_t, uint32_t, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSSwapActors"));

    OHSGetSwapPartners = reinterpret_cast<uint32_t (*)(uint32_t, uint32_t, uint32_t*, uint32_t)>(
        GetProcAddress(hDLL, "OHSGetSwapPartners"));

    OHSGetAddableActors = reinterpret_cast<uint32_t (*)(uint32_t, float, uint32_t*, uint32_t)>(
        GetProcAddress(hDLL, "OHSGetAddableActors"));

    OHSMigrateThread = reinterpret_cast<int32_t (*)(uint32_t, const uint32_t*, uint32_t, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSMigrateThread"));
    OHSAddActorToThreadEx = reinterpret_cast<int32_t (*)(uint32_t, uint32_t, const char*, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSAddActorToThreadEx"));
    OHSAddActorsToThreadEx = reinterpret_cast<int32_t (*)(uint32_t, const uint32_t*, uint32_t, const char*, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSAddActorsToThreadEx"));
    OHSMigrateThreadToScene = reinterpret_cast<int32_t (*)(uint32_t, const uint32_t*, uint32_t, const char*, OHSMigrationCallback, void*)>(
        GetProcAddress(hDLL, "OHSMigrateThreadToScene"));

    OHSAddActorWithUI = reinterpret_cast<void (*)(uint32_t)>(
        GetProcAddress(hDLL, "OHSAddActorWithUI"));
    OHSRemoveActorWithUI = reinterpret_cast<void (*)(uint32_t)>(
        GetProcAddress(hDLL, "OHSRemoveActorWithUI"));
    OHSSwapActorsWithUI = reinterpret_cast<void (*)(uint32_t)>(
        GetProcAddress(hDLL, "OHSSwapActorsWithUI"));

    return OHSCanAddActor != nullptr && OHSSwapActors != nullptr;
}

#endif

