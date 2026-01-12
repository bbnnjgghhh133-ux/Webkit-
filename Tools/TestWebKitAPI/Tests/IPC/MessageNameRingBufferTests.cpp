/*
 * Copyright (C) 2026 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"

#include "MessageNameRingBuffer.h"
#include "Test.h"
#include <thread>
#include <wtf/Vector.h>

namespace TestWebKitAPI {

TEST(MessageNameRingBufferTests, InitialState)
{
    WebKit::MessageNameRingBuffer<8> buffer;

    // Verify buffer is initialized with Invalid message names
    EXPECT_EQ(buffer.m_index.load(), 0u);
    for (size_t i = 0; i < 8; ++i)
        EXPECT_EQ(buffer.m_buffer[i], IPC::MessageName::Invalid);
}

TEST(MessageNameRingBufferTests, AddSingleMessage)
{
    WebKit::MessageNameRingBuffer<8> buffer;

    buffer.add(IPC::MessageName::IPCTester_EmptyMessage);

    EXPECT_EQ(buffer.m_index.load(), 1u);
    EXPECT_EQ(buffer.m_buffer[0], IPC::MessageName::IPCTester_EmptyMessage);

    // Rest should still be Invalid
    for (size_t i = 1; i < 8; ++i)
        EXPECT_EQ(buffer.m_buffer[i], IPC::MessageName::Invalid);
}

TEST(MessageNameRingBufferTests, AddMultipleMessages)
{
    WebKit::MessageNameRingBuffer<8> buffer;

    buffer.add(IPC::MessageName::IPCTester_EmptyMessage);
    buffer.add(IPC::MessageName::IPCStreamTester_AsyncPing);
    buffer.add(IPC::MessageName::IPCTester_AsyncPing);

    EXPECT_EQ(buffer.m_index.load(), 3u);
    EXPECT_EQ(buffer.m_buffer[0], IPC::MessageName::IPCTester_EmptyMessage);
    EXPECT_EQ(buffer.m_buffer[1], IPC::MessageName::IPCStreamTester_AsyncPing);
    EXPECT_EQ(buffer.m_buffer[2], IPC::MessageName::IPCTester_AsyncPing);
}

TEST(MessageNameRingBufferTests, WrapAroundAtCapacity)
{
    WebKit::MessageNameRingBuffer<4> buffer;

    // Fill the buffer
    buffer.add(IPC::MessageName::IPCTester_EmptyMessage);
    buffer.add(IPC::MessageName::IPCStreamTester_AsyncPing);
    buffer.add(IPC::MessageName::IPCTester_AsyncPing);
    buffer.add(IPC::MessageName::IPCStreamTester_EmptyMessage);

    EXPECT_EQ(buffer.m_index.load(), 0u); // Wrapped to 0
    EXPECT_EQ(buffer.m_buffer[0], IPC::MessageName::IPCTester_EmptyMessage);
    EXPECT_EQ(buffer.m_buffer[1], IPC::MessageName::IPCStreamTester_AsyncPing);
    EXPECT_EQ(buffer.m_buffer[2], IPC::MessageName::IPCTester_AsyncPing);
    EXPECT_EQ(buffer.m_buffer[3], IPC::MessageName::IPCStreamTester_EmptyMessage);

    // Add one more, should overwrite index 0
    buffer.add(IPC::MessageName::IPCTester_CreateStreamTester);

    EXPECT_EQ(buffer.m_index.load(), 1u);
    EXPECT_EQ(buffer.m_buffer[0], IPC::MessageName::IPCTester_CreateStreamTester);
    EXPECT_EQ(buffer.m_buffer[1], IPC::MessageName::IPCStreamTester_AsyncPing);
}

TEST(MessageNameRingBufferTests, MultipleWraps)
{
    WebKit::MessageNameRingBuffer<4> buffer;

    // Add 10 messages to a buffer of size 4
    for (size_t i = 0; i < 10; ++i)
        buffer.add(IPC::MessageName::IPCTester_EmptyMessage);

    // 10 % 4 = 2, so index should be at 2
    EXPECT_EQ(buffer.m_index.load(), 2u);

    // All entries should have the test message
    for (size_t i = 0; i < 4; ++i)
        EXPECT_EQ(buffer.m_buffer[i], IPC::MessageName::IPCTester_EmptyMessage);
}

TEST(MessageNameRingBufferTests, ConcurrentAddFromTwoThreads)
{
    constexpr size_t messagesPerThread = 100;
    constexpr size_t bufferSize = messagesPerThread * 2; // Exactly fits all messages without wrapping

    WebKit::MessageNameRingBuffer<bufferSize> buffer;

    auto thread1Message = IPC::MessageName::IPCTester_EmptyMessage;
    auto thread2Message = IPC::MessageName::IPCStreamTester_AsyncPing;

    std::thread thread1([&buffer, thread1Message]() {
        for (size_t i = 0; i < messagesPerThread; ++i)
            buffer.add(thread1Message);
    });

    std::thread thread2([&buffer, thread2Message]() {
        for (size_t i = 0; i < messagesPerThread; ++i)
            buffer.add(thread2Message);
    });

    thread1.join();
    thread2.join();

    // Total messages added: 200
    // Buffer size: 200, so no wrapping
    // Expected final index: 200 % 200 = 0
    EXPECT_EQ(buffer.m_index.load(), 0u);

    // Count occurrences of each message type in the buffer
    size_t thread1Count = 0;
    size_t thread2Count = 0;

    for (size_t i = 0; i < bufferSize; ++i) {
        if (buffer.m_buffer[i] == thread1Message)
            thread1Count++;
        else if (buffer.m_buffer[i] == thread2Message)
            thread2Count++;
        else
            FAIL() << "Unexpected message name at index " << i << ": expected either thread1 or thread2 message";
    }

    // Each thread should have written exactly messagesPerThread entries
    EXPECT_EQ(thread1Count, messagesPerThread);
    EXPECT_EQ(thread2Count, messagesPerThread);

    // Total should equal buffer size
    EXPECT_EQ(thread1Count + thread2Count, bufferSize);
}

TEST(MessageNameRingBufferTests, ConcurrentAddFromMultipleThreads)
{
    constexpr size_t numThreads = 8;
    constexpr size_t messagesPerThread = 50;
    constexpr size_t bufferSize = numThreads * messagesPerThread; // No wrapping

    WebKit::MessageNameRingBuffer<bufferSize> buffer;

    Vector<std::thread> threads;
    Vector<IPC::MessageName> messageNames = {
        IPC::MessageName::IPCTester_EmptyMessage,
        IPC::MessageName::IPCStreamTester_AsyncPing,
        IPC::MessageName::IPCTester_AsyncPing,
        IPC::MessageName::IPCStreamTester_EmptyMessage,
        IPC::MessageName::IPCTester_CreateStreamTester,
        IPC::MessageName::IPCTester_CreateConnectionTester,
        IPC::MessageName::IPCTester_StartMessageTesting,
        IPC::MessageName::IPCTester_CheckTestParameter
    };

    for (size_t t = 0; t < numThreads; ++t) {
        threads.append(std::thread([&buffer, messageName = messageNames[t]]() {
            for (size_t i = 0; i < messagesPerThread; ++i)
                buffer.add(messageName);
        }));
    }

    for (auto& thread : threads)
        thread.join();

    // Total messages: 8 * 50 = 400
    // Buffer size: 400, no wrapping
    // Expected index: 400 % 400 = 0
    EXPECT_EQ(buffer.m_index.load(), 0u);

    // Count messages from each thread
    Vector<size_t> messageCounts(numThreads, 0);

    for (size_t i = 0; i < bufferSize; ++i) {
        bool found = false;
        for (size_t t = 0; t < numThreads; ++t) {
            if (buffer.m_buffer[i] == messageNames[t]) {
                messageCounts[t]++;
                found = true;
                break;
            }
        }
        EXPECT_TRUE(found) << "Unexpected message at index " << i;
    }

    // Each thread should have written exactly messagesPerThread entries
    for (size_t t = 0; t < numThreads; ++t) {
        EXPECT_EQ(messageCounts[t], messagesPerThread)
            << "Thread " << t << " wrote " << messageCounts[t]
            << " messages, expected " << messagesPerThread;
    }
}

TEST(MessageNameRingBufferTests, NoIndexCollisions)
{
    constexpr size_t bufferSize = 64;
    constexpr size_t numThreads = 4;
    constexpr size_t messagesPerThread = 16; // Total = 64, exactly fills buffer once

    WebKit::MessageNameRingBuffer<bufferSize> buffer;

    // Track which indices each thread received
    std::atomic<size_t> receivedIndices[bufferSize];
    for (size_t i = 0; i < bufferSize; ++i)
        receivedIndices[i].store(0);

    Vector<std::thread> threads;

    // Custom add that tracks which index was assigned
    auto addAndTrack = [&buffer, &receivedIndices](IPC::MessageName messageName) {
        size_t oldIndex, newIndex;
        do {
            oldIndex = buffer.m_index.load(std::memory_order_relaxed);
            newIndex = (oldIndex + 1) % bufferSize;
        } while (!buffer.m_index.compare_exchange_weak(oldIndex, newIndex, std::memory_order_acq_rel, std::memory_order_relaxed));

        // Track that this index was used
        receivedIndices[oldIndex].fetch_add(1);
        buffer.m_buffer[oldIndex] = messageName;
    };

    for (size_t t = 0; t < numThreads; ++t) {
        threads.append(std::thread([&addAndTrack, t]() {
            auto messageName = static_cast<IPC::MessageName>(static_cast<uint16_t>(IPC::MessageName::IPCTester_EmptyMessage) + t);
            for (size_t i = 0; i < messagesPerThread; ++i)
                addAndTrack(messageName);
        }));
    }

    for (auto& thread : threads)
        thread.join();

    // Verify each index was used exactly once (no collisions)
    for (size_t i = 0; i < bufferSize; ++i) {
        EXPECT_EQ(receivedIndices[i].load(), 1u)
            << "Index " << i << " was used " << receivedIndices[i].load() << " times (expected 1)";
    }
}

} // namespace TestWebKitAPI
