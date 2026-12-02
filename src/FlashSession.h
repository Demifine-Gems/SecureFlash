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
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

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

    using WriteCallback = std::function<void(FlashStatus)>;

    /**
     * @brief Queue an owned buffer without waiting for the write.
     * @note Accepted writes are FIFO; their optional callback runs once on the
     *       writer after I/O, outside both resource mutexes. Rejected requests
     *       notify the submitting thread synchronously, also outside the locks.
     * @warning Callbacks must not wait for queued writes or call flush()/close().
     *          Keep callbacks short and captured objects alive until completion.
     */
    void write_async(std::size_t address, ByteBuffer data, WriteCallback callback = {});

    /**
     * @brief Explicitly wait until the queue is empty and the writer is idle.
     * @return True if no write or notification has failed during this session.
     * @warning Do not call from a writer callback. Reads and erases do not
     *          implicitly flush the write queue.
     */
    bool flush();

    /**
     * @brief Read synchronously into a caller-owned buffer.
     * @param[in,out] buffer Pre-sized destination; its size is the number of bytes to read.
     * @warning The caller must not access the buffer concurrently during the read.
     * @note Reads compete for the device mutex and may precede queued writes.
     *       Call flush() first only when read-after-write ordering is required.
     */
    FlashStatus read(std::size_t address, ByteBuffer &buffer);

    /** @brief Erase synchronously; queued writes may execute afterwards. */
    FlashStatus erase_sector(std::size_t sector);

    /** @brief Reject new operations, drain accepted writes, join and close the device. */
    FlashStatus close();

  private:
    struct WriteRequest
    {
        std::size_t address;
        ByteBuffer data;
        WriteCallback callback;

        bool notify(FlashStatus result) const noexcept;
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
    std::condition_variable m_idle_cv;
    std::queue<WriteRequest> m_queue;
    // Protected by m_queue_mutex, including during callback execution.
    bool m_write_in_progress = false;
    bool m_write_failed = false;
    FlashStatus m_status;
    std::jthread m_worker;
};

#endif
