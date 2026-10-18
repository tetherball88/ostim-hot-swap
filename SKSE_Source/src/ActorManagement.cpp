#include "ActorManagement.h"
#include "Settings.h"
#include "Utils/MessageBox.h"
#include <SKSE/SKSE.h>

bool g_ostimSupportsMigrateToScene = false;

namespace {
    void SendNotification(const char* text) {
        auto* queue = RE::UIMessageQueue::GetSingleton();
        if (!queue) return;
        auto* data = static_cast<RE::HUDData*>(
            queue->CreateUIMessageData(RE::InterfaceStrings::GetSingleton()->hudData));
        if (!data) return;
        data->type = RE::HUD_MESSAGE_TYPE::kNotification;
        data->text = text;
        queue->AddMessage(RE::InterfaceStrings::GetSingleton()->hudMenu, RE::UI_MESSAGE_TYPE::kUpdate, data);
    }

    struct LegacySceneMigrateContext {
        API*        api = nullptr;
        std::string targetSceneID;
        void (*userCallback)(int32_t, void*) = nullptr;
        void*       userContext = nullptr;
    };

    void OnLegacySceneMigrateComplete(int32_t newThreadID, void* rawCtx) {
        std::unique_ptr<LegacySceneMigrateContext> ctx(static_cast<LegacySceneMigrateContext*>(rawCtx));
        if (ctx && newThreadID >= 0 && ctx->api && !ctx->targetSceneID.empty()) {
            ctx->api->NavigateToSearchResult(static_cast<uint32_t>(newThreadID), ctx->targetSceneID.c_str());
        }
        if (ctx && ctx->userCallback) {
            ctx->userCallback(newThreadID, ctx->userContext);
        }
    }
}

namespace HotSwap::ActorManagement {

    int32_t migrateThreadCompat(uint32_t threadID, const uint32_t* actorFormIDs, uint32_t actorCount,
                                const char* startingSceneID, API* api,
                                void (*onComplete)(int32_t, void*), void* context,
                                int startDelayMs) {
        if (!api || !actorFormIDs || actorCount == 0) {
            if (onComplete) onComplete(-1, context);
            return -1;
        }
        const bool hasExplicitScene = (startingSceneID && startingSceneID[0] != '\0');
        if (!hasExplicitScene) {
            return api->MigrateThread(threadID, actorFormIDs, actorCount, onComplete, context, startDelayMs);
        }
        if (g_ostimSupportsMigrateToScene) {
            return api->MigrateThreadToScene(threadID, actorFormIDs, actorCount, startingSceneID, onComplete, context, startDelayMs);
        }
        // Legacy OStim API v1 fallback: never touch vtable slot 32; migrate via v1 and warp on completion.
        SKSE::log::info("migrateThreadCompat: OStim API v1 detected — migrating thread {} then navigating to '{}'",
                        threadID, startingSceneID);
        if (onComplete) {
            auto* legacyCtx = new LegacySceneMigrateContext{api, startingSceneID, onComplete, context};
            return api->MigrateThread(threadID, actorFormIDs, actorCount, &OnLegacySceneMigrateComplete, legacyCtx, startDelayMs);
        }
        int32_t newID = api->MigrateThread(threadID, actorFormIDs, actorCount, nullptr, nullptr, startDelayMs);
        if (newID >= 0) {
            api->NavigateToSearchResult(static_cast<uint32_t>(newID), startingSceneID);
        }
        return newID;
    }

    // ---- Validation ----

    bool canAddActor(uint32_t threadID, RE::Actor* actor, API* api) {
        if (!actor) {
            SKSE::log::warn("canAddActor: null actor");
            return false;
        }
        uint32_t formID = actor->GetFormID();
        SKSE::log::trace("canAddActor: threadID={} actor={:X}", threadID, formID);

        // Already in THIS thread?
        if (api->GetActorPosition(threadID, formID) != -1) {
            SKSE::log::debug("canAddActor: actor {:X} already in thread {}", formID, threadID);
            return false;
        }

        // Locked in another thread?
        if (api->IsActorInAnyThread(formID)) {
            SKSE::log::debug("canAddActor: actor {:X} is locked in another thread", formID, threadID);
            return false;
        }

        // Would a compatible scene exist for the new actor set?
        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        uint32_t ids[kMaxActors + 1];
        for (uint32_t i = 0; i < count; i++) ids[i] = buf[i].formID;
        ids[count] = formID;

        bool compatible = api->HasCompatibleNode(threadID, ids, count + 1);
        SKSE::log::debug("canAddActor: HasCompatibleNode={} for actor {:X} in thread {}", compatible, formID, threadID);
        return compatible;
    }

    std::vector<RE::Actor*> getAddableActors(uint32_t threadID, float radius, API* api) {
        std::vector<RE::Actor*> candidates;
        if (!api) return candidates;

        if (radius <= 0.f) {
            radius = 2000.f;
        }

        // Resolve center actor: thread's first actor if possible, fallback to PlayerCharacter
        RE::Actor* centerActor = nullptr;
        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);
        if (count > 0 && buf[0].formID != 0) {
            centerActor = RE::TESForm::LookupByID<RE::Actor>(buf[0].formID);
        }
        if (!centerActor) {
            centerActor = RE::PlayerCharacter::GetSingleton();
        }
        if (!centerActor) return candidates;

        const auto centerPos = centerActor->GetPosition();

        // Also check the player if this is an NPC thread so the player can join via UI
        if (auto* player = RE::PlayerCharacter::GetSingleton()) {
            if (player != centerActor && player->GetPosition().GetDistance(centerPos) <= radius) {
                if (canAddActor(threadID, player, api)) {
                    candidates.push_back(player);
                }
            }
        }

        if (auto* processLists = RE::ProcessLists::GetSingleton()) {
            processLists->ForEachHighActor([&](RE::Actor* a) {
                if (a && !a->IsPlayerRef() && !a->IsDead() && a->GetPosition().GetDistance(centerPos) <= radius) {
                    if (canAddActor(threadID, a, api)) {
                        candidates.push_back(a);
                    }
                }
                return RE::BSContainer::ForEachResult::kContinue;
            });
        }

        // Sort candidates by distance from centerActor
        std::sort(candidates.begin(), candidates.end(), [&](RE::Actor* a, RE::Actor* b) {
            return a->GetPosition().GetDistance(centerPos) < b->GetPosition().GetDistance(centerPos);
        });

        SKSE::log::debug("getAddableActors: found {} candidate(s) within radius {} for thread {}",
                         candidates.size(), radius, threadID);
        return candidates;
    }

    int32_t addActorToThread(uint32_t threadID, RE::Actor* actor, API* api,
                             void (*onComplete)(int32_t, void*), void* context,
                             const char* startingSceneID) {
        SKSE::log::debug("addActorToThread: threadID={} actor={:X} startingScene='{}'",
                         threadID, actor ? actor->GetFormID() : 0, startingSceneID ? startingSceneID : "");
        if (!canAddActor(threadID, actor, api)) {
            SKSE::log::warn("addActorToThread: validation failed for actor {:X} in thread {}",
                actor ? actor->GetFormID() : 0, threadID);
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        uint32_t ids[kMaxActors + 1];
        for (uint32_t i = 0; i < count; i++) ids[i] = buf[i].formID;
        ids[count] = actor->GetFormID();

        int delay = HotSwap::Settings::GetSingleton()->GetMigrationDelayMs();
        int32_t result = migrateThreadCompat(threadID, ids, count + 1, startingSceneID, api, onComplete, context, delay);
        SKSE::log::debug("addActorToThread: MigrateThread returned {}", result);
        return result;
    }

    int32_t addActorsToThread(uint32_t threadID, const std::vector<RE::Actor*>& actors, API* api,
                              void (*onComplete)(int32_t, void*), void* context,
                              const char* startingSceneID) {
        SKSE::log::debug("addActorsToThread: threadID={} actorCount={} startingScene='{}'",
                         threadID, actors.size(), startingSceneID ? startingSceneID : "");
        if (actors.empty()) {
            SKSE::log::warn("addActorsToThread: empty actor list");
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        uint32_t ids[kMaxActors];
        for (uint32_t i = 0; i < count; i++) ids[i] = buf[i].formID;
        uint32_t newCount = count;

        for (auto* actor : actors) {
            if (!actor || newCount >= kMaxActors) {
                SKSE::log::warn("addActorsToThread: null actor or limit reached");
                if (onComplete) onComplete(-1, context);
                return -1;
            }
            if (!canAddActor(threadID, actor, api)) {
                SKSE::log::warn("addActorsToThread: validation failed for actor {:X}", actor->GetFormID());
                if (onComplete) onComplete(-1, context);
                return -1;
            }
            ids[newCount++] = actor->GetFormID();
        }

        int delay = HotSwap::Settings::GetSingleton()->GetMigrationDelayMs();
        int32_t result = migrateThreadCompat(threadID, ids, newCount, startingSceneID, api, onComplete, context, delay);
        SKSE::log::debug("addActorsToThread: MigrateThread returned {}", result);
        return result;
    }

    bool canRemoveActor(uint32_t threadID, uint32_t position, API* api) {
        SKSE::log::trace("canRemoveActor: threadID={} position={}", threadID, position);
        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        if (position >= count || count <= 1) {
            SKSE::log::debug("canRemoveActor: invalid — position={} count={}", position, count);
            return false;
        }

        uint32_t ids[kMaxActors];
        uint32_t newCount = 0;
        for (uint32_t i = 0; i < count; i++)
            if (i != position) ids[newCount++] = buf[i].formID;

        bool compatible = api->HasCompatibleNode(threadID, ids, newCount);
        SKSE::log::debug("canRemoveActor: HasCompatibleNode={} for position {} in thread {}", compatible, position, threadID);
        return compatible;
    }

    int32_t removeActorFromThread(uint32_t threadID, uint32_t position, API* api,
                                  void (*onComplete)(int32_t, void*), void* context) {
        SKSE::log::debug("removeActorFromThread: threadID={} position={}", threadID, position);
        if (!canRemoveActor(threadID, position, api)) {
            SKSE::log::warn("removeActorFromThread: validation failed for position {} in thread {}", position, threadID);
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        uint32_t ids[kMaxActors];
        uint32_t newCount = 0;
        for (uint32_t i = 0; i < count; i++)
            if (i != position) ids[newCount++] = buf[i].formID;

        int32_t result = api->MigrateThread(threadID, ids, newCount, onComplete, context, HotSwap::Settings::GetSingleton()->GetMigrationDelayMs());
        SKSE::log::debug("removeActorFromThread: MigrateThread returned {}", result);
        return result;
    }

    int32_t removeActorsFromThread(uint32_t threadID, const std::vector<uint32_t>& positions, API* api,
                                   void (*onComplete)(int32_t, void*), void* context) {
        SKSE::log::debug("removeActorsFromThread: threadID={} positionCount={}", threadID, positions.size());
        if (positions.empty()) {
            SKSE::log::warn("removeActorsFromThread: empty position list");
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        // Validate all positions first
        for (uint32_t pos : positions) {
            if (pos >= count) {
                SKSE::log::warn("removeActorsFromThread: position {} out of range (count={})", pos, count);
                if (onComplete) onComplete(-1, context);
                return -1;
            }
        }

        // Build removal set and check result would leave at least 1 actor
        std::vector<bool> remove(count, false);
        for (uint32_t pos : positions) remove[pos] = true;
        uint32_t remaining = count - static_cast<uint32_t>(positions.size());
        if (remaining < 1) {
            SKSE::log::warn("removeActorsFromThread: would remove all actors");
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        uint32_t ids[kMaxActors];
        uint32_t newCount = 0;
        for (uint32_t i = 0; i < count; i++)
            if (!remove[i]) ids[newCount++] = buf[i].formID;

        if (!api->HasCompatibleNode(threadID, ids, newCount)) {
            SKSE::log::warn("removeActorsFromThread: no compatible node for resulting actor set");
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        int32_t result = api->MigrateThread(threadID, ids, newCount, onComplete, context, HotSwap::Settings::GetSingleton()->GetMigrationDelayMs());
        SKSE::log::debug("removeActorsFromThread: MigrateThread returned {}", result);
        return result;
    }

    bool canSwapActors(uint32_t threadID, uint32_t posA, uint32_t posB, API* api) {
        SKSE::log::trace("canSwapActors: threadID={} posA={} posB={}", threadID, posA, posB);
        if (posA == posB) {
            SKSE::log::warn("canSwapActors: same position {}", posA);
            return false;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);
        if (posA >= count || posB >= count) {
            SKSE::log::warn("canSwapActors: position out of range — posA={} posB={} count={}", posA, posB, count);
            return false;
        }

        if (api->IsUnrestrictedNavigation()) {
            SKSE::log::trace("canSwapActors: unrestricted navigation, swap allowed");
            return true;
        }

        // HasCompatibleNode sorts actors internally, so passing swapped IDs would just
        // produce the same sorted order — it can't validate position-specific sex roles.
        // Check intendedSexOnly explicitly: actors must share the same sex to swap roles.
        if (api->IsIntendedSexOnly() && buf[posA].isFemale != buf[posB].isFemale) {
            SKSE::log::debug("canSwapActors: sex restriction prevents swap — posA={} posB={}", posA, posB);
            return false;
        }

        uint32_t ids[kMaxActors];
        for (uint32_t i = 0; i < count; i++) ids[i] = buf[i].formID;
        std::swap(ids[posA], ids[posB]);

        bool compatible = api->HasCompatibleNode(threadID, ids, count);
        SKSE::log::debug("canSwapActors: HasCompatibleNode={}", compatible);
        return compatible;
    }

    std::vector<uint32_t> getSwapPartners(uint32_t threadID, RE::Actor* actor, API* api) {
        SKSE::log::trace("getSwapPartners: threadID={} actor={:X}", threadID, actor ? actor->GetFormID() : 0);
        if (!actor) return {};
        int32_t pos = api->GetActorPosition(threadID, actor->GetFormID());
        if (pos == -1) {
            SKSE::log::warn("getSwapPartners: actor {:X} not found in thread {}", actor->GetFormID(), threadID);
            return {};
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        std::vector<uint32_t> partners;
        for (uint32_t i = 0; i < count; i++) {
            if (i != static_cast<uint32_t>(pos) && canSwapActors(threadID, static_cast<uint32_t>(pos), i, api))
                partners.push_back(i);
        }
        SKSE::log::debug("getSwapPartners: found {} partner(s) for actor {:X}", partners.size(), actor->GetFormID());
        return partners;
    }

    int32_t swapActors(uint32_t threadID, uint32_t posA, uint32_t posB, API* api,
                       void (*onComplete)(int32_t, void*), void* context) {
        SKSE::log::debug("swapActors: threadID={} posA={} posB={}", threadID, posA, posB);
        if (!canSwapActors(threadID, posA, posB, api)) {
            SKSE::log::warn("swapActors: validation failed for posA={} posB={} in thread {}", posA, posB, threadID);
            if (onComplete) onComplete(-1, context);
            return -1;
        }

        OstimNG_API::Thread::ActorData buf[kMaxActors];
        uint32_t count = api->GetActors(threadID, buf, kMaxActors);

        uint32_t ids[kMaxActors];
        for (uint32_t i = 0; i < count; i++) ids[i] = buf[i].formID;
        std::swap(ids[posA], ids[posB]);

        int32_t result = api->MigrateThread(threadID, ids, count, onComplete, context, HotSwap::Settings::GetSingleton()->GetMigrationDelayMs());
        SKSE::log::debug("swapActors: MigrateThread returned {}", result);
        return result;
    }


    // ---- UI flows (CommonLibSSE message boxes) ----

    void addActorWithUI(uint32_t threadID, API* api) {
        SKSE::log::debug("addActorWithUI: threadID={}", threadID);
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        std::vector<RE::Actor*> candidates;
        RE::ProcessLists::GetSingleton()->ForEachHighActor([&](RE::Actor* a) {
            if (a && !a->IsPlayerRef() && a->GetPosition().GetDistance(player->GetPosition()) <= 2000.f)
                if (canAddActor(threadID, a, api)) candidates.push_back(a);
            return RE::BSContainer::ForEachResult::kContinue;
        });

        SKSE::log::debug("addActorWithUI: {} candidate(s) found", candidates.size());
        if (candidates.empty()) {
            SendNotification("No valid actors nearby to add");
            return;
        }

        std::vector<std::string> names;
        for (auto* a : candidates) names.push_back(a->GetName());

        HotSwap::Utils::ShowMessageBox("Select actor to add", names,
            [threadID, candidates, api](uint32_t idx) {
                if (idx >= candidates.size()) return;
                SKSE::log::debug("addActorWithUI: selected idx={} actor={:X}", idx, candidates[idx]->GetFormID());
                addActorToThread(threadID, candidates[idx], api, [](int32_t newID, void*) {
                    SKSE::GetTaskInterface()->AddTask([newID]() {
                        SKSE::log::debug("addActorWithUI: migration complete, newThreadID={}", newID);
                        SendNotification(newID >= 0 ? "Actor added" : "Failed to add actor");
                    });
                });
            });
    }

    void removeActorWithUI(uint32_t threadID, API* api) {
        SKSE::log::debug("removeActorWithUI: threadID={}", threadID);
        OstimNG_API::Thread::ActorData buf[32];
        uint32_t count = api->GetActors(threadID, buf, 32);

        std::vector<std::string> names;
        std::vector<uint32_t> positions;
        for (uint32_t i = 0; i < count; i++) {
            if (canRemoveActor(threadID, i, api)) {
                auto* actor = RE::TESForm::LookupByID<RE::Actor>(buf[i].formID);
                std::string name = actor ? actor->GetName() : "Unknown";
                names.push_back(name);
                positions.push_back(i);
            }
        }

        SKSE::log::debug("removeActorWithUI: {} removable actor(s)", positions.size());
        if (positions.empty()) {
            SendNotification("No actors can be removed");
            return;
        }

        HotSwap::Utils::ShowMessageBox("Select actor to remove", names,
            [threadID, positions, api](uint32_t idx) {
                if (idx >= positions.size()) return;
                SKSE::log::debug("removeActorWithUI: selected idx={} position={}", idx, positions[idx]);
                removeActorFromThread(threadID, positions[idx], api, [](int32_t newID, void*) {
                    SKSE::GetTaskInterface()->AddTask([newID]() {
                        SKSE::log::debug("removeActorWithUI: migration complete, newThreadID={}", newID);
                        SendNotification(newID >= 0 ? "Actor removed" : "Failed to remove actor");
                    });
                });
            });
    }

    void swapActorsWithUI(uint32_t threadID, API* api) {
        OstimNG_API::Thread::ActorData buf[32];
        uint32_t count = api->GetActors(threadID, buf, 32);
        SKSE::log::debug("swapActorsWithUI: threadID={} actorCount={}", threadID, count);
        if (count < 2) { SendNotification("Not enough actors to swap"); return; }

        std::vector<std::string> names;
        for (uint32_t i = 0; i < count; i++) {
            auto* actor = RE::TESForm::LookupByID<RE::Actor>(buf[i].formID);
            names.push_back(actor ? actor->GetName() : "Unknown");
        }

        // First selection: pick actor A
        HotSwap::Utils::ShowMessageBox("Swap: select first actor", names,
            [threadID, buf, count, api](uint32_t posA) {
                if (posA >= count) return;
                SKSE::log::debug("swapActorsWithUI: selected posA={}", posA);

                std::vector<std::string> partnerNames;
                std::vector<uint32_t> partnerPositions;
                for (uint32_t i = 0; i < count; i++) {
                    if (i != posA && canSwapActors(threadID, posA, i, api)) {
                        auto* a = RE::TESForm::LookupByID<RE::Actor>(buf[i].formID);
                        partnerNames.push_back(a ? a->GetName() : "Unknown");
                        partnerPositions.push_back(i);
                    }
                }

                SKSE::log::debug("swapActorsWithUI: {} valid partner(s) for posA={}", partnerPositions.size(), posA);
                if (partnerPositions.empty()) {
                    SendNotification("No valid swap partners");
                    return;
                }

                HotSwap::Utils::ShowMessageBox("Swap: select second actor", partnerNames,
                    [threadID, posA, partnerPositions, api](uint32_t idx) {
                        if (idx >= partnerPositions.size()) return;
                        SKSE::log::debug("swapActorsWithUI: selected posB={}", partnerPositions[idx]);
                        swapActors(threadID, posA, partnerPositions[idx], api, [](int32_t newID, void*) {
                            SKSE::GetTaskInterface()->AddTask([newID]() {
                                SKSE::log::debug("swapActorsWithUI: migration complete, newThreadID={}", newID);
                                SendNotification(newID >= 0 ? "Actors swapped" : "Failed to swap actors");
                            });
                        });
                    });
            });
    }
}
