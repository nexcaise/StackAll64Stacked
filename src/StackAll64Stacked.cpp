// Stack All 64 Stacked
// Forces every item to stack up to 64, built on preloader only.
// Target: Minecraft 1.26.71 (ARM64).
//
//  - ItemStackBase::getMaxStackSize
//  - Item::getMaxStackSize
//  - BucketItem::getMaxStackSize
//
// All three are found with pl::memory::resolveSignature. 1.26.71 ships without
// RTTI, so the old vtable lookup by class name ("4Item") no longer works.
// Each function is overwritten with:  mov w0, #64 ; ret

#include <array>
#include <cstdint>
#include <span>

#include "pl/Mod.hpp"
#include "pl/memory/Patch.hpp"
#include "pl/memory/Signature.hpp"

namespace {

constexpr const char* kLibraryName = "libminecraftpe.so";

constexpr const char* kItemStackBaseSig =
    "FF 03 01 D1 ?? ?? ?? A9 ?? ?? ?? A9 FD 83 00 91 54 D0 3B D5 ?? ?? ?? F9 "
    "A8 83 1F F8 ?? ?? ?? F9 ?? ?? ?? B4 13";

// Item::getMaxStackSize is only "ldrb w0, [x0, #0x88] ; ret", so the signature
// also covers the small functions that follow it.
constexpr const char* kItemSig =
    "00 20 42 39 C0 03 5F D6 E0 03 1F 2A C0 03 5F D6 C0 03 5F D6 08 C8 40 F9";

constexpr const char* kBucketItemSig =
    "09 B4 43 79 08 02 80 52 3F 01 00 71 00 05 9F 1A C0 03 5F D6";

// mov w0, #64 ; ret
constexpr std::array<std::uint8_t, 8> kReturn64Patch = {
    0x00, 0x08, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6,
};

class StackAll64StackedMod {
public:
    bool load(pl::mod::ModContext&) { return true; }

    bool enable(pl::mod::ModContext& context) {
        auto& logger = context.logger();
        if (mEnabled) return true;

        // Resolve everything first so nothing is patched if one is missing.
        const auto itemStackBase = pl::memory::resolveSignature(kItemStackBaseSig, kLibraryName);
        const auto item = pl::memory::resolveSignature(kItemSig, kLibraryName);
        const auto bucketItem = pl::memory::resolveSignature(kBucketItemSig, kLibraryName);
        if (itemStackBase == 0 || item == 0 || bucketItem == 0) {
            logger.error("getMaxStackSize signature not found (ItemStackBase={}, Item={}, BucketItem={}).",
                         itemStackBase != 0, item != 0, bucketItem != 0);
            return false;
        }

        const std::span<const std::uint8_t> bytes{kReturn64Patch};
        mItemStackBasePatch = {itemStackBase, bytes, "StackAll64Stacked.ItemStackBase"};
        mItemPatch = {item, bytes, "StackAll64Stacked.Item"};
        mBucketItemPatch = {bucketItem, bytes, "StackAll64Stacked.BucketItem"};
        if (!mItemStackBasePatch.applied() || !mItemPatch.applied() || !mBucketItemPatch.applied()) {
            logger.error("Failed to patch getMaxStackSize.");
            resetPatches();
            return false;
        }

        mEnabled = true;
        logger.info("Stack All 64 Stacked enabled. All three functions now return 64.");
        return true;
    }

    bool disable(pl::mod::ModContext& context) {
        resetPatches();
        context.logger().info("Stack All 64 Stacked patches restored.");
        return true;
    }

    bool unload(pl::mod::ModContext&) {
        resetPatches();
        return true;
    }

private:
    pl::memory::PatchHandle mItemStackBasePatch;
    pl::memory::PatchHandle mItemPatch;
    pl::memory::PatchHandle mBucketItemPatch;
    bool mEnabled = false;

    void resetPatches() {
        mBucketItemPatch.reset();
        mItemPatch.reset();
        mItemStackBasePatch.reset();
        mEnabled = false;
    }
};

} // namespace

PL_REGISTER_MOD(StackAll64StackedMod, StackAll64StackedMod{});
