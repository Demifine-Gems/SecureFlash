/**
 * @file FlashSession.cpp
 * @brief Singleton lifecycle and asynchronous flash writer implementation.
 */
#include "FlashSession.h"

#include <exception>
#include <optional>
#include <utility>

FlashSession &FlashSession::instance()
{
    static FlashSession session;
    return session;
}

FlashSession::FlashSession() : m_library(), m_status(m_library.open())
{
    if (m_status == FLASH_OK)
    {
        try
        {
            m_worker = std::jthread(&FlashSession::writer_loop, this);
        }
        catch (...)
        {
            m_library.close();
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

std::string FlashSession::library_version() const
{
    std::lock_guard lock(m_flash_mutex);
    return m_library.get_version();
}

std::uint32_t FlashSession::abi_version() const
{
    std::lock_guard lock(m_flash_mutex);
    return m_library.get_abi_version();
}

std::string FlashSession::status_string(FlashStatus status) const
{
    std::lock_guard lock(m_flash_mutex);
    return m_library.status_string(status);
}

void FlashSession::WriteRequest::finish(FlashStatus result)
{
    // Do not let exceptions from application callbacks terminate the writer.
    // The future is ready only after the notification has completed.
    try
    {
        if (callback)
        {
            callback(result);
        }
    }
    catch (...)
    {
        completion.set_exception(std::current_exception());
        return;
    }
    completion.set_value(result);
}

std::future<FlashStatus> FlashSession::write_async(std::size_t address, ByteBuffer data,
                                                 WriteCallback callback)
{
    WriteRequest request{address, std::move(data), {}, std::move(callback)};
    auto result = request.completion.get_future();
    FlashStatus rejection = FLASH_OK;
    {
        std::lock_guard lock(m_queue_mutex);
        if (m_status != FLASH_OK)
        {
            rejection = FLASH_NOT_OPEN;
        }
        else if (address > FLASH_CAPACITY || request.data.size() > FLASH_CAPACITY - address)
        {
            rejection = FLASH_OUT_OF_BOUNDS;
        }
        else
        {
            m_queue.push(std::move(request));
        }
    }
    if (rejection != FLASH_OK)
    {
        // There is no worker operation for a rejected request. Notify the caller
        // synchronously, but never while holding the queue mutex.
        request.finish(rejection);
    }
    else
    {
        m_cv.notify_one();
    }
    return result;
}

FlashStatus FlashSession::read(std::size_t address, ByteBuffer &buffer)
{
    std::lock_guard lock(m_flash_mutex);
    // status() briefly takes the queue mutex, then releases it before I/O.
    if (status() != FLASH_OK)
    {
        return FLASH_NOT_OPEN;
    }
    return m_library.read(address, buffer.data(), buffer.size());
}

FlashStatus FlashSession::erase_sector(std::size_t sector)
{
    std::lock_guard lock(m_flash_mutex);
    if (status() != FLASH_OK)
    {
        return FLASH_NOT_OPEN;
    }
    return m_library.erase_sector(sector);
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
            result = m_library.write(request->address, request->data.data(), request->data.size());
        }
        // External notification must run without either resource mutex held.
        request->finish(result);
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
    return m_library.close();
}
