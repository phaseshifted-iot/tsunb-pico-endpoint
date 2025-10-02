/**
 * @file persistent_storage.hpp
 * @brief Persistent storage for frame counter using Pico flash memory
 * 
 * Author: Phaseshifted, IoT Developer. This is an Open Source project and provided without any liability or support.
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "pico/stdlib.h"
#include "hardware/flash.h"
#include <cstdint>

namespace PersistentStorage {

/**
 * @brief Persistent storage manager for frame counter
 * 
 * Uses the last flash sector to store the frame counter value.
 * The storage is wear-leveled by using multiple slots within the sector.
 */
class FrameCounterStorage {
public:
    /**
     * @brief Constructor
     */
    FrameCounterStorage();
    
    /**
     * @brief Initialize the persistent storage
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Read the frame counter from flash
     * @return Current frame counter value, 0 if not found or error
     */
    uint32_t readFrameCounter();
    
    /**
     * @brief Write the frame counter to flash
     * @param counter The frame counter value to store
     * @return true if successful
     */
    bool writeFrameCounter(uint32_t counter);
    
    /**
     * @brief Increment and save the frame counter
     * @return New frame counter value, 0 if error
     */
    uint32_t incrementFrameCounter();

private:
    // Use SDK constants for flash configuration - automatically adapts to different flash sizes
    // PICO_FLASH_SIZE_BYTES can be:
    // - 2MB (2097152 bytes) for standard Pico
    // - 4MB, 8MB, or 16MB for boards with larger flash chips
    // The storage will always use the LAST sector of whatever flash is present
    static constexpr uint32_t FLASH_SIZE = PICO_FLASH_SIZE_BYTES;
    static constexpr uint32_t SECTOR_SIZE = FLASH_SECTOR_SIZE;  // Typically 4KB (4096 bytes)
    static constexpr uint32_t STORAGE_SECTOR_OFFSET = FLASH_SIZE - SECTOR_SIZE;  // Last sector
    static constexpr uintptr_t STORAGE_BASE_ADDR = XIP_BASE + STORAGE_SECTOR_OFFSET;  // Flash base + offset
    
    // Storage slot structure
    struct StorageSlot {
        uint32_t magic;          // Magic number for validation
        uint32_t frame_counter;  // Frame counter value
        uint32_t checksum;       // Simple checksum for integrity
        uint32_t reserved;       // Reserved for future use
    };
    
    static constexpr uint32_t MAGIC_NUMBER = 0xDEADBEEF;
    static constexpr uint32_t MAX_SLOTS = SECTOR_SIZE / sizeof(StorageSlot);
    
    // Compile-time checks to ensure valid configuration (must be after StorageSlot definition)
    static_assert(FLASH_SIZE >= SECTOR_SIZE, "Flash size must be at least one sector");
    static_assert(FLASH_SIZE % SECTOR_SIZE == 0, "Flash size must be a multiple of sector size");
    static_assert(SECTOR_SIZE >= sizeof(StorageSlot), "Sector must be large enough for at least one slot");
    
    /**
     * @brief Calculate checksum for storage slot
     */
    uint32_t calculateChecksum(const StorageSlot& slot) const;
    
    /**
     * @brief Find the latest valid slot
     * @return Slot index, or MAX_SLOTS if none found
     */
    uint32_t findLatestValidSlot() const;
    
    /**
     * @brief Erase the storage sector
     * @return true if successful
     */
    bool eraseSector();
    
    /**
     * @brief Write a storage slot
     * @param slot_index Index of the slot to write
     * @param counter Frame counter value
     * @return true if successful
     */
    bool writeSlot(uint32_t slot_index, uint32_t counter);
    
    bool m_initialized;
    uint32_t m_current_slot;
    uint32_t m_cached_counter;
};

} // namespace PersistentStorage
