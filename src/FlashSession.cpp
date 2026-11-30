/**
 * @file FlashSession.cpp
 * @brief Singleton lifecycle and asynchronous flash writer implementation.
 */
#include "FlashSession.h"

#include <optional>
#include <utility>

FlashSession &FlashSession::instance()
{
    static FlashSession session;
    return session;
}

FlashSession::FlashSession() : m_status(flash_open())
{
    if (m_status == FLASH_OK)
    {
        try
        {
            m_worker = std::jthread(&FlashSession::writer_loop, this);
        }
        catch (...)
        {
            flash_close();
            throw;
        }
    }
}

FlashSession::~FlashSession()
{
    close();
}

FlashStatus FlashSession::status() const
{
    std::lock_guard lock(m_queue_mutex);
    return m_status;
}

std::future<FlashStatus> FlashSession::write_async(std::size_t address,
                                                  std::vector<std::uint8_t> data)
{
    WriteRequest request{address, std::move(data), {}};
    auto result = request.completion.get_future();
    {
        std::lock_guard lock(m_queue_mutex);
        if (m_status != FLASH_OK)
        {
            request.completion.set_value(FLASH_NOT_OPEN);
            return result;
        }
        if (address > FLASH_CAPACITY || request.data.size() > FLASH_CAPACITY - address)
        {
            request.completion.set_value(FLASH_OUT_OF_BOUNDS);
            return result;
        }
        m_queue.push(std::move(request));
    }
    m_cv.notify_one();
    return result;
}

FlashStatus FlashSession::read(std::size_t address, std::span<std::uint8_t> buffer)
{
    std::lock_guard lock(m_flash_mutex);
    // status() briefly takes the queue mutex, then releases it before I/O.
    if (status() != FLASH_OK)
    {
        return FLASH_NOT_OPEN;
    }
    return flash_read(address, buffer.data(), buffer.size());
}

FlashStatus FlashSession::erase_sector(std::size_t sector)
{
    std::lock_guard lock(m_flash_mutex);
    if (status() != FLASH_OK)
    {
        return FLASH_NOT_OPEN;
    }
    return flash_erase_sector(sector);
}

void FlashSession::writer_loop()
{
    for (;;)
    {
        std::optional<WriteRequest> request;
        {
            // condition_variable::wait needs a lock it can release while sleeping.
            std::unique_lock lock(m_queue_mutex);
            m_cv.wait(lock, [this] { return m_status != FLASH_OK || !m_queue.empty(); });
            if (m_queue.empty())
            {
                return;
            }
            request.emplace(std::move(m_queue.front()));
            m_queue.pop();
        }

        FlashStatus result;
        {
            // The queue remains available to producers throughout the flash write.
            std::lock_guard lock(m_flash_mutex);
            // Accepted requests must finish even after close() stops new submissions.
            result = flash_write(request->address, request->data.data(), request->data.size());
        }
        request->completion.set_value(result);
    }
}

FlashStatus FlashSession::close()
{
    // Prevent simultaneous close() calls from joining the same worker.
    std::lock_guard close_lock(m_close_mutex);
    {
        std::lock_guard lock(m_queue_mutex);
        if (m_status != FLASH_OK)
        {
            return FLASH_NOT_OPEN;
        }
        m_status = FLASH_NOT_OPEN;
    }
    m_cv.notify_one();

    // Neither resource mutex may be held while the writer drains its queue.
    m_worker.join();
    std::lock_guard lock(m_flash_mutex);
    return flash_close();
}
