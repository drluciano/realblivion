#pragma once

#include "startup.h"
#include <array>
#include <cstdint>
#include <string_view>
#include <string>
#include <map>
#include <vector>
#include <algorithm>

namespace rb::survey {
using Address = std::uintptr_t;
using U32 = std::uint32_t;
using namespace std::literals::string_view_literals;

// OBSE64 0.2.2 UnrealObject.cpp and UnrealTypes.cpp. These are hypotheses
// until the live table, indices, names and owner relationships agree.
inline constexpr Address objectRva = 0x09112a60;
inline constexpr Address namesRva = 0x0906c780;
inline constexpr auto candidates = std::array{
    "IsAttacking"sv, "OnAttackStarted"sv, "SendAttackStartedEvent"sv,
    "RunPawnMeleeHitDetection"sv, "GetPawnMeleeHitboxFromBase"sv,
    "SendMeleeHitOnPairedPawn"sv, "GetLastHitResult"sv, "PairedOblivionHitEvent"sv,
    "GetActorValue"sv, "GetFloatModifiedActorValue"sv, "GetIntModifiedActorValue"sv,
    "GetHealth"sv, "BindOnActorValueChanged"sv, "GetEnemyHealthProperties"sv,
    "GetBoneIndex"sv, "GetBoneName"sv, "GetBoneTransform"sv,
    "GetSocketTransform"sv, "GetSocketLocation"sv, "DoesSocketExist"sv,
    "GetNumBones"sv, "GetComponentTransform"sv
};

// Private read-only views of the fields documented by the packaged SDK.
struct Table {
    Address chunks, unused;
    U32 capacity, count, chunkCapacity, chunkCount;
    bool operator==(const Table&) const = default;
};
struct Slot {
    Address object;
    U32 flags, cluster, serial, pad;
    bool operator==(const Slot&) const = default;
};
struct Header {
    Address vtable;
    U32 flags, index;
    Address type;
    U32 name, number;
    Address outer;
    bool operator==(const Header&) const = default;
};
struct Pool {
    Address lock;
    U32 block, used;
};
static_assert(sizeof(Table) == 32 && sizeof(Slot) == 24 && sizeof(Header) == 40 && sizeof(Pool) == 16);

inline bool aligned(Address p) {
    return p >= 0x10000 && p < 0x0000800000000000ULL && !(p & 7);
}

struct Result {
    std::string_view status = "unverified";
    U32 examined{}, unreadable{};
    std::vector<std::string> owners;
};

template<class Reader>
class Snapshot {
    Reader& read;
    Address objects, names;
    Pool pool{};
    Table table{};
    std::array<Address, 256> chunks{};
    std::map<U32, std::string> types;

    std::string name(U32 id) {
        const auto block = id >> 16;
        const auto offset = (id & 0xffffu) * 2;
        if (block > pool.block) return {};
        const auto end = block == pool.block ? pool.used : 131072u;
        Address data{};
        std::uint16_t tag{};
        if (offset + 2 > end || !read(names + 16 + block * 8, &data, sizeof(data)) ||
            !aligned(data) || !read(data + offset, &tag, sizeof(tag))) return {};
        const U32 length = tag >> 6;
        if ((tag & 1) || !length || length > 96 || offset + 2 + length > end) return {};
        std::string value(length, '\0');
        if (!read(data + offset + 2, value.data(), length)) return {};
        if (value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")
            != std::string::npos) return {};
        return value;
    }
    Address slot(U32 i) const {
        return chunks[i >> 16] + sizeof(Slot) * (i & 0xffffu);
    }
    bool live(Address p, Header& h) {
        Slot entry{};
        return aligned(p) && read(p, &h, sizeof(h)) && h.index < table.count &&
            read(slot(h.index), &entry, sizeof(entry)) && entry.object == p;
    }
    bool typeIs(Address addr, std::string_view expected) {
        Header type{};
        if (!live(addr, type) || type.number) return false;
        if (!types.contains(type.name)) types.emplace(type.name, name(type.name));
        return types.at(type.name) == expected;
    }
public:
    Snapshot(Reader& reader, Address base)
        : read(reader), objects(base + objectRva + 16), names(base + namesRva) {}

    Result collect(U32 limit = 250000) {
        Result result;
        if (!read(names, &pool, sizeof(pool)) || pool.block >= 8192 || pool.used > 131072 ||
            name(0) != "None") {
            result.status = "name-pool-unverified";
            return result;
        }
        if (!read(objects, &table, sizeof(table)) || !aligned(table.chunks) ||
            !table.count || table.count > table.capacity || !table.chunkCount ||
            table.chunkCount > chunks.size() || table.chunkCount > table.chunkCapacity ||
            table.count > table.chunkCount * 65536u ||
            !read(table.chunks, chunks.data(), table.chunkCount * sizeof(Address)) ||
            !std::all_of(chunks.begin(), chunks.begin() + table.chunkCount, aligned)) {
            result.status = "object-table-unverified";
            return result;
        }
        const auto end = (std::min)(limit, table.count);
        for (U32 i = 0; i < end; ++i) {
            if (!(i % 256) && read.expired()) break;
            ++result.examined;
            Slot a{}, b{};
            Header h{}, check{}, owner{}, ownerCheck{};
            if (!read(slot(i), &a, sizeof(a))) { ++result.unreadable; continue; }
            if (!a.object) continue;
            if (!aligned(a.object) || !read(a.object, &h, sizeof(h)) || h.index != i) {
                ++result.unreadable;
                continue;
            }
            if (h.number || !typeIs(h.type, "Function")) continue;
            const auto fn = name(h.name);
            if (std::find(candidates.begin(), candidates.end(), fn) == candidates.end()) continue;
            if (!live(h.outer, owner) || owner.number || !typeIs(owner.type, "Class")) continue;
            const auto label = name(owner.name);
            if (label.empty() || !live(h.outer, ownerCheck) || owner != ownerCheck ||
                !read(a.object, &check, sizeof(check)) || h != check ||
                !read(slot(i), &b, sizeof(b)) || a != b) {
                ++result.unreadable;
                continue;
            }
            result.owners.push_back(label + "." + fn);
            if (result.owners.size() == 128) break;
        }
        Table finalTable{};
        std::array<Address, 256> finalChunks{};
        if (!read(objects, &finalTable, sizeof(finalTable)) || finalTable != table ||
            !read(table.chunks, finalChunks.data(), table.chunkCount * sizeof(Address)) ||
            chunks != finalChunks) {
            result.owners.clear();
            result.status = "table-changed";
        } else result.status = result.examined == table.count ? "snapshot" : "partial-snapshot";
        return result;
    }
};

inline bool listen(const OBSEInterface* host, OBSEMessagingInterface::EventCallback callback) {
    if (!host || host->isEditor || host->runtimeVersion != realblivion::gameVersion ||
        host->obse64Version != realblivion::extenderVersion ||
        host->interfaceVersion != OBSEInterface::kInterfaceVersion ||
        !host->QueryInterface || !host->GetPluginHandle || !callback) return false;
    const auto handle = host->GetPluginHandle();
    if (handle == kPluginHandle_Invalid || !handle) return false;
    const auto bus = static_cast<OBSEMessagingInterface*>(host->QueryInterface(kInterface_Messaging));
    return bus && bus->interfaceVersion == OBSEMessagingInterface::kInterfaceVersion &&
        bus->RegisterListener && bus->RegisterListener(handle, "OBSE", callback);
}

inline bool dataLoaded(const OBSEMessagingInterface::Message* m) {
    return m && m->sender && m->sender == "OBSE"sv &&
        m->type == OBSEMessagingInterface::kMessage_DataLoaded && !m->dataLen && !m->data;
}
}
