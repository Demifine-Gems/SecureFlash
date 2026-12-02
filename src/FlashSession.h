/**
 * @file FlashSession.h
 * @brief Thread-safe singleton interface to the C flash device.
 */
#ifndef SECUREFLASH_FLASH_SESSION_H
#define SECUREFLASH_FLASH_SESSION_H

#include "ByteBuffer.h"
#include "FlashLibrary.h"

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <future>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

/**
 * @brief Owns one flash device and a dedicated FIFO writer thread.
 * @warning All access to the device must go through this instance.
 */
class FlashSession
{
  public:
    /** @brief Get the unique instance; C++ guarantees thread-safe initialization. */
    static FlashSession &instance();

    FlashSession(const FlashSession &) = delete;
    FlashSession &operator=(const FlashSession &) = delete;
    FlashSession(FlashSession &&) = delete;
    FlashSession &operator=(FlashSession &&) = delete;

    /** @brief Return the opening status, or FLASH_NOT_OPEN once shutdown begins. */
    FlashStatus status() const;

    /** @brief Query the loaded library release and ABI, even after close(). */
    std::string library_version() const;
    std::uint32_t abi_version() const;

    /** @brief Copy the library's diagnostic string into application-owned memory. */
    std::string status_string(FlashStatus status) const;

    /**
     * @brief Submit an owned buffer for writing on the worker thread.
     * @return Future containing the actual flash operation result.
     * @note Passing an lvalue copies the buffer; passing an rvalue transfers ownership.
     *       Accepted requests are processed in FIFO order.
     */
    std::future<FlashStatus> write_async(std::size_t address, ByteBuffer data);

    /**
     * @brief Read synchronously into a caller-owned buffer.
     * @param[in,out] buffer Pre-sized destination; its size is the number of bytes to read.
     * @warning The caller must not access the buffer concurrently during the read.
     * @note Wait for the relevant write future before reading newly submitted data.
     */
    FlashStatus read(std::size_t address, ByteBuffer &buffer);

    /** @brief Erase a sector synchronously; wait for relevant writes first. */
    FlashStatus erase_sector(std::size_t sector);

    /** @brief Reject new operations, drain accepted writes, join and close the device. */
    FlashStatus close();

  private:
    struct WriteRequest
    {
        std::size_t address;
        ByteBuffer data;
        std::promise<FlashStatus> completion;
    };

    FlashSession();
    ~FlashSession();

    void writer_loop();

    // Declared first, so the module outlives the worker and device shutdown.
    FlashLibrary m_library;

    // Protect the queue and logical session status, never held during flash I/O.
    mutable std::mutex m_queue_mutex;
    // Serialize all stateful C calls after singleton initialization.
    mutable std::mutex m_flash_mutex;
    // Serialize the entire shutdown sequence, including joining the worker.
    std::mutex m_close_mutex;
    std::condition_variable m_cv;
    std::queue<WriteRequest> m_queue;
    FlashStatus m_status;
    std::jthread m_worker;
};

#endif
