/**
 * @file persistent_storage.cpp
 * @brief Persistent storage implementation for frame counter
 * 
 * Author: Phaseshifted, IoT Developer. This is an Open Source project and provided without any liability or support.
 * SPDX-License-Identifier: MIT
 */

#include "persistent_storage.hpp"
#include "logger.hpp"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include <cstring>

namespace PersistentStorage {

FrameCounterStorage::FrameCounterStorage()
    : m_initialized(false)
    , m_current_slot(0)
    , m_cached_counter(0)
{
}

bool FrameCounterStorage::initialize() {
    if (m_initialized) {
        return true;
    }
    
    Logger::info("Initializing persistent frame counter storage...");
    Logger::info("Flash configuration: Size=%u KB (0x%08X bytes), Sector size=%u bytes", 
                  FLASH_SIZE / 1024, FLASH_SIZE, SECTOR_SIZE);
    Logger::info("Storage location: Offset=0x%08X, Base addr=0x%08X", 
                  STORAGE_SECTOR_OFFSET, STORAGE_BASE_ADDR);
    Logger::info("Wear leveling: %u slots available (total %u bytes)", 
                  MAX_SLOTS, MAX_SLOTS * sizeof(StorageSlot));
    
    // Runtime validation
    if (FLASH_SIZE < SECTOR_SIZE) {
        Logger::error("Invalid flash configuration: Flash size (%u) < Sector size (%u)", 
                      FLASH_SIZE, SECTOR_SIZE);
        return false;
    }
    
    if (STORAGE_SECTOR_OFFSET >= FLASH_SIZE) {
        Logger::error("Invalid storage offset: 0x%08X >= 0x%08X", 
                      STORAGE_SECTOR_OFFSET, FLASH_SIZE);
        return false;
    }
    
    if (MAX_SLOTS < 1) {
        Logger::error("Invalid configuration: No storage slots available");
        return false;
    }
    
    Logger::info("✓ Flash configuration validated for hardware");
    
    // Warn if using a small flash where storage might conflict with large programs
    if (FLASH_SIZE <= 256 * 1024) {
        Logger::warning("Small flash detected (%u KB). Ensure program size < %u KB to avoid conflicts",
                       FLASH_SIZE / 1024, (FLASH_SIZE - SECTOR_SIZE) / 1024);
    }
    
    // Find the latest valid slot and read the frame counter
    m_current_slot = findLatestValidSlot();
    
    if (m_current_slot < MAX_SLOTS) {
        // Read the current frame counter
        const StorageSlot* slots = reinterpret_cast<const StorageSlot*>(STORAGE_BASE_ADDR);
        m_cached_counter = slots[m_current_slot].frame_counter;
        Logger::info("Found existing frame counter: %u (slot %u)", m_cached_counter, m_current_slot);
    } else {
        // No valid slots found, start fresh
        m_cached_counter = 0;
        m_current_slot = 0;
        Logger::info("No existing frame counter found, starting from 0");
        
        // Erase the sector first (required before any writes)
        Logger::debug("Erasing flash sector before first write");
        if (!eraseSector()) {
            Logger::error("Failed to erase storage sector");
            return false;
        }
        
        // Write initial value
        if (!writeSlot(m_current_slot, m_cached_counter)) {
            Logger::error("Failed to write initial frame counter");
            return false;
        }
    }
    
    m_initialized = true;
    Logger::info("Persistent storage initialized successfully");
    return true;
}

uint32_t FrameCounterStorage::readFrameCounter() {
    if (!m_initialized) {
        Logger::warning("Persistent storage not initialized, returning 0");
        return 0;
    }
    
    return m_cached_counter;
}

bool FrameCounterStorage::writeFrameCounter(uint32_t counter) {
    if (!m_initialized) {
        Logger::error("Persistent storage not initialized");
        return false;
    }
    
    // Move to next slot (with wrap-around)
    m_current_slot = (m_current_slot + 1) % MAX_SLOTS;
    
    // If we've wrapped around to slot 0, erase the sector first
    if (m_current_slot == 0) {
        Logger::debug("Wrapping to slot 0, erasing sector for wear leveling");
        if (!eraseSector()) {
            Logger::error("Failed to erase storage sector");
            return false;
        }
    }
    
    if (writeSlot(m_current_slot, counter)) {
        m_cached_counter = counter;
        Logger::debug("Frame counter %u written to slot %u", counter, m_current_slot);
        return true;
    } else {
        Logger::error("Failed to write frame counter");
        return false;
    }
}

uint32_t FrameCounterStorage::incrementFrameCounter() {
    uint32_t new_counter = m_cached_counter + 1;
    
    if (writeFrameCounter(new_counter)) {
        return new_counter;
    } else {
        Logger::error("Failed to increment frame counter");
        return 0;
    }
}

uint32_t FrameCounterStorage::calculateChecksum(const StorageSlot& slot) const {
    // Simple checksum: XOR of magic and frame_counter
    return slot.magic ^ slot.frame_counter;
}

uint32_t FrameCounterStorage::findLatestValidSlot() const {
    const StorageSlot* slots = reinterpret_cast<const StorageSlot*>(STORAGE_BASE_ADDR);
    uint32_t latest_slot = MAX_SLOTS;  // Invalid slot index
    uint32_t highest_counter = 0;
    
    for (uint32_t i = 0; i < MAX_SLOTS; i++) {
        // Check if slot has valid magic number
        if (slots[i].magic == MAGIC_NUMBER) {
            // Verify checksum
            uint32_t expected_checksum = calculateChecksum(slots[i]);
            if (slots[i].checksum == expected_checksum) {
                // Valid slot found, check if it has the highest counter
                if (slots[i].frame_counter >= highest_counter) {
                    highest_counter = slots[i].frame_counter;
                    latest_slot = i;
                }
            } else {
                Logger::warning("Slot %u has invalid checksum", i);
            }
        }
    }
    
    return latest_slot;
}

bool FrameCounterStorage::eraseSector() {
    Logger::debug("Erasing storage sector at offset 0x%08X...", STORAGE_SECTOR_OFFSET);
    
    // Disable interrupts during flash operation
    uint32_t ints = save_and_disable_interrupts();
    
    // Erase the sector
    flash_range_erase(STORAGE_SECTOR_OFFSET, SECTOR_SIZE);
    
    // Re-enable interrupts
    restore_interrupts(ints);
    
    // Small delay to ensure flash is ready
    sleep_ms(10);
    
    // Verify erasure by checking first few words are 0xFF
    const uint32_t* flash_ptr = reinterpret_cast<const uint32_t*>(STORAGE_BASE_ADDR);
    bool erased = true;
    for (int i = 0; i < 4; i++) {
        if (flash_ptr[i] != 0xFFFFFFFF) {
            Logger::error("Sector erase verification failed at word %d: 0x%08X", i, flash_ptr[i]);
            erased = false;
            break;
        }
    }
    
    if (erased) {
        Logger::debug("Storage sector erased and verified successfully");
    }
    return erased;
}

bool FrameCounterStorage::writeSlot(uint32_t slot_index, uint32_t counter) {
    if (slot_index >= MAX_SLOTS) {
        Logger::error("Invalid slot index: %u (max: %u)", slot_index, MAX_SLOTS - 1);
        return false;
    }
    
    // Prepare the slot data
    StorageSlot slot;
    slot.magic = MAGIC_NUMBER;
    slot.frame_counter = counter;
    slot.checksum = calculateChecksum(slot);
    slot.reserved = 0;
    
    // Calculate the offset for this slot
    uint32_t slot_offset = STORAGE_SECTOR_OFFSET + (slot_index * sizeof(StorageSlot));
    
    // Safety check: ensure we're not writing beyond flash size
    if (slot_offset + sizeof(StorageSlot) > FLASH_SIZE) {
        Logger::error("Slot write would exceed flash size: offset=0x%08X, flash_size=0x%08X",
                     slot_offset + sizeof(StorageSlot), FLASH_SIZE);
        return false;
    }
    
    Logger::debug("Writing slot %u at flash offset 0x%08X (XIP addr 0x%08X)", 
                  slot_index, slot_offset, XIP_BASE + slot_offset);
    
    // Disable interrupts during flash operation
    uint32_t ints = save_and_disable_interrupts();
    
    // Write the slot data
    flash_range_program(slot_offset, reinterpret_cast<const uint8_t*>(&slot), sizeof(StorageSlot));
    
    // Re-enable interrupts
    restore_interrupts(ints);
    
    // Small delay to ensure write completes
    sleep_ms(1);
    
    // Verify the write by reading back
    const StorageSlot* written_slot = reinterpret_cast<const StorageSlot*>(STORAGE_BASE_ADDR + (slot_index * sizeof(StorageSlot)));
    
    if (written_slot->magic == MAGIC_NUMBER && 
        written_slot->frame_counter == counter &&
        written_slot->checksum == slot.checksum) {
        Logger::debug("Slot %u written and verified successfully", slot_index);
        return true;
    } else {
        Logger::error("Slot %u write verification failed", slot_index);
        return false;
    }
}

} // namespace PersistentStorage
