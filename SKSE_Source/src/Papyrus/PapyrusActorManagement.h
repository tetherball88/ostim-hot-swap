#pragma once
#include "ActorManagement.h"
#include "Settings.h"
#include <SKSE/SKSE.h>

extern OstimNG_API::Thread::IThreadInterface* g_ostimAPI;

namespace HotSwap::Papyrus::ActorManagement {

    bool CanAddActor(RE::StaticFunctionTag*, int threadID, RE::Actor* actor) {
        if (!g_ostimAPI) { SKSE::log::error("CanAddActor: OStim API not available"); return false; }
        return HotSwap::ActorManagement::canAddActor(
            static_cast<uint32_t>(threadID), actor, g_ostimAPI);
    }

    bool CanRemoveActor(RE::StaticFunctionTag*, int threadID, int position) {
        if (!g_ostimAPI) { SKSE::log::error("CanRemoveActor: OStim API not available"); return false; }
        return HotSwap::ActorManagement::canRemoveActor(
            static_cast<uint32_t>(threadID),
            static_cast<uint32_t>(position),
            g_ostimAPI);
    }

    bool CanSwapActors(RE::StaticFunctionTag*, int threadID, int posA, int posB) {
        if (!g_ostimAPI) { SKSE::log::error("CanSwapActors: OStim API not available"); return false; }
        return HotSwap::ActorManagement::canSwapActors(
            static_cast<uint32_t>(threadID),
            static_cast<uint32_t>(posA),
            static_cast<uint32_t>(posB),
            g_ostimAPI);
    }

    int SwapActors(RE::StaticFunctionTag*, int threadID, int posA, int posB) {
        if (!g_ostimAPI) { SKSE::log::error("SwapActors: OStim API not available"); return -1; }
        SKSE::log::debug("SwapActors: threadID={} posA={} posB={}", threadID, posA, posB);
        int result = HotSwap::ActorManagement::swapActors(
            static_cast<uint32_t>(threadID),
            static_cast<uint32_t>(posA),
            static_cast<uint32_t>(posB),
            g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("SwapActors: migration complete, newThreadID={}", newID); });
        SKSE::log::debug("SwapActors: scheduled={}", result);
        return result;
    }

    std::vector<int> GetSwapPartners(RE::StaticFunctionTag*, int threadID, RE::Actor* actor) {
        if (!g_ostimAPI) { SKSE::log::error("GetSwapPartners: OStim API not available"); return {}; }
        auto v = HotSwap::ActorManagement::getSwapPartners(
            static_cast<uint32_t>(threadID), actor, g_ostimAPI);
        return std::vector<int>(v.begin(), v.end());
    }

    void SwapActorsWithUI(RE::StaticFunctionTag*, int threadID) {
        if (!g_ostimAPI) { SKSE::log::error("SwapActorsWithUI: OStim API not available"); return; }
        HotSwap::ActorManagement::swapActorsWithUI(static_cast<uint32_t>(threadID), g_ostimAPI);
    }

    int AddActorToThread(RE::StaticFunctionTag*, int threadID, RE::Actor* actor) {
        if (!g_ostimAPI) { SKSE::log::error("AddActorToThread: OStim API not available"); return -1; }
        SKSE::log::debug("AddActorToThread: threadID={} actor={:X}", threadID, actor ? actor->GetFormID() : 0);
        int result = HotSwap::ActorManagement::addActorToThread(
            static_cast<uint32_t>(threadID), actor, g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("AddActorToThread: migration complete, newThreadID={}", newID); });
        SKSE::log::debug("AddActorToThread: scheduled={}", result);
        return result;
    }

    int AddActorToThreadEx(RE::StaticFunctionTag*, int threadID, RE::Actor* actor, RE::BSFixedString startingSceneID) {
        if (!g_ostimAPI) { SKSE::log::error("AddActorToThreadEx: OStim API not available"); return -1; }
        SKSE::log::debug("AddActorToThreadEx: threadID={} actor={:X} startingScene='{}'",
                         threadID, actor ? actor->GetFormID() : 0, startingSceneID.c_str());
        int result = HotSwap::ActorManagement::addActorToThread(
            static_cast<uint32_t>(threadID), actor, g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("AddActorToThreadEx: migration complete, newThreadID={}", newID); },
            nullptr, startingSceneID.c_str());
        SKSE::log::debug("AddActorToThreadEx: scheduled={}", result);
        return result;
    }

    int AddActorsToThread(RE::StaticFunctionTag*, int threadID, std::vector<RE::Actor*> actors) {
        if (!g_ostimAPI) { SKSE::log::error("AddActorsToThread: OStim API not available"); return -1; }
        SKSE::log::debug("AddActorsToThread: threadID={} actorCount={}", threadID, actors.size());
        int result = HotSwap::ActorManagement::addActorsToThread(
            static_cast<uint32_t>(threadID), actors, g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("AddActorsToThread: migration complete, newThreadID={}", newID); });
        SKSE::log::debug("AddActorsToThread: scheduled={}", result);
        return result;
    }

    int AddActorsToThreadEx(RE::StaticFunctionTag*, int threadID, std::vector<RE::Actor*> actors, RE::BSFixedString startingSceneID) {
        if (!g_ostimAPI) { SKSE::log::error("AddActorsToThreadEx: OStim API not available"); return -1; }
        SKSE::log::debug("AddActorsToThreadEx: threadID={} actorCount={} startingScene='{}'",
                         threadID, actors.size(), startingSceneID.c_str());
        int result = HotSwap::ActorManagement::addActorsToThread(
            static_cast<uint32_t>(threadID), actors, g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("AddActorsToThreadEx: migration complete, newThreadID={}", newID); },
            nullptr, startingSceneID.c_str());
        SKSE::log::debug("AddActorsToThreadEx: scheduled={}", result);
        return result;
    }

    void AddActorWithUI(RE::StaticFunctionTag*, int threadID) {
        if (!g_ostimAPI) { SKSE::log::error("AddActorWithUI: OStim API not available"); return; }
        HotSwap::ActorManagement::addActorWithUI(static_cast<uint32_t>(threadID), g_ostimAPI);
    }

    int RemoveActorFromThread(RE::StaticFunctionTag*, int threadID, int position) {
        if (!g_ostimAPI) { SKSE::log::error("RemoveActorFromThread: OStim API not available"); return -1; }
        SKSE::log::debug("RemoveActorFromThread: threadID={} position={}", threadID, position);
        int result = HotSwap::ActorManagement::removeActorFromThread(
            static_cast<uint32_t>(threadID),
            static_cast<uint32_t>(position),
            g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("RemoveActorFromThread: migration complete, newThreadID={}", newID); });
        SKSE::log::debug("RemoveActorFromThread: scheduled={}", result);
        return result;
    }

    int RemoveActorsFromThread(RE::StaticFunctionTag*, int threadID, std::vector<int> positions) {
        if (!g_ostimAPI) { SKSE::log::error("RemoveActorsFromThread: OStim API not available"); return -1; }
        SKSE::log::debug("RemoveActorsFromThread: threadID={} positionCount={}", threadID, positions.size());
        std::vector<uint32_t> upos(positions.begin(), positions.end());
        int result = HotSwap::ActorManagement::removeActorsFromThread(
            static_cast<uint32_t>(threadID), upos, g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("RemoveActorsFromThread: migration complete, newThreadID={}", newID); });
        SKSE::log::debug("RemoveActorsFromThread: scheduled={}", result);
        return result;
    }

    void RemoveActorWithUI(RE::StaticFunctionTag*, int threadID) {
        if (!g_ostimAPI) { SKSE::log::error("RemoveActorWithUI: OStim API not available"); return; }
        HotSwap::ActorManagement::removeActorWithUI(static_cast<uint32_t>(threadID), g_ostimAPI);
    }

    // Replace the thread's actor set with the given ordered actor array.
    // Returns 0 if scheduled, -1 on immediate failure. Migration completes asynchronously.
    int MigrateThreadToScene(RE::StaticFunctionTag*, int threadID, std::vector<RE::Actor*> actors, RE::BSFixedString startingSceneID) {
        if (!g_ostimAPI || actors.empty()) {
            SKSE::log::error("MigrateThreadToScene: OStim API not available or empty actor list");
            return -1;
        }
        SKSE::log::debug("MigrateThreadToScene: threadID={} actorCount={} startingScene='{}'",
                         threadID, actors.size(), startingSceneID.c_str());
        uint32_t ids[HotSwap::ActorManagement::kMaxActors];
        uint32_t count = 0;
        for (auto* actor : actors) {
            if (!actor || count >= HotSwap::ActorManagement::kMaxActors) {
                SKSE::log::warn("MigrateThreadToScene: null actor or actor limit reached at index {}", count);
                return -1;
            }
            ids[count++] = actor->GetFormID();
        }
        int startDelayMs = HotSwap::Settings::GetSingleton()->GetMigrationDelayMs();
        int result = HotSwap::ActorManagement::migrateThreadCompat(
            static_cast<uint32_t>(threadID), ids, count, startingSceneID.c_str(), g_ostimAPI,
            [](int32_t newID, void*) { SKSE::log::debug("MigrateThreadToScene: migration complete, newThreadID={}", newID); },
            nullptr, startDelayMs);
        SKSE::log::debug("MigrateThreadToScene: scheduled={}", result);
        return result;
    }

    int MigrateThread(RE::StaticFunctionTag* tag, int threadID, std::vector<RE::Actor*> actors) {
        return MigrateThreadToScene(tag, threadID, std::move(actors), RE::BSFixedString(""));
    }

    bool Register(RE::BSScript::IVirtualMachine* vm) {
        vm->RegisterFunction("CanAddActor",           "OStimHotSwap", CanAddActor);
        vm->RegisterFunction("CanRemoveActor",        "OStimHotSwap", CanRemoveActor);
        vm->RegisterFunction("CanSwapActors",         "OStimHotSwap", CanSwapActors);
        vm->RegisterFunction("SwapActors",            "OStimHotSwap", SwapActors);
        vm->RegisterFunction("GetSwapPartners",       "OStimHotSwap", GetSwapPartners);
        vm->RegisterFunction("SwapActorsWithUI",      "OStimHotSwap", SwapActorsWithUI);
        vm->RegisterFunction("AddActorToThread",      "OStimHotSwap", AddActorToThread);
        vm->RegisterFunction("AddActorToThreadEx",    "OStimHotSwap", AddActorToThreadEx);
        vm->RegisterFunction("AddActorsToThread",     "OStimHotSwap", AddActorsToThread);
        vm->RegisterFunction("AddActorsToThreadEx",   "OStimHotSwap", AddActorsToThreadEx);
        vm->RegisterFunction("AddActorWithUI",        "OStimHotSwap", AddActorWithUI);
        vm->RegisterFunction("RemoveActorFromThread", "OStimHotSwap", RemoveActorFromThread);
        vm->RegisterFunction("RemoveActorsFromThread","OStimHotSwap", RemoveActorsFromThread);
        vm->RegisterFunction("RemoveActorWithUI",     "OStimHotSwap", RemoveActorWithUI);
        vm->RegisterFunction("MigrateThread",         "OStimHotSwap", MigrateThread);
        vm->RegisterFunction("MigrateThreadToScene",  "OStimHotSwap", MigrateThreadToScene);
        return true;
    }
}
