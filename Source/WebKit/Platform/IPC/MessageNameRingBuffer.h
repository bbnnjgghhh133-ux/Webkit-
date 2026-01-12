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

#pragma once

#include "MessageNames.h"
#include <array>
#include <atomic>
#include <wtf/Lock.h>

namespace WebKit {

inline constexpr size_t messageNameRingBufferCapacity = 256;

template<size_t Capacity>
class MessageNameRingBuffer {
    WTF_MAKE_NONCOPYABLE(MessageNameRingBuffer);
public:
    constexpr MessageNameRingBuffer()
    {
        m_buffer.fill(IPC::MessageName::Invalid);
    }

    void add(IPC::MessageName messageName)
    {
        size_t oldIndex, newIndex;
        do {
            oldIndex = m_index.load(std::memory_order_relaxed);
            newIndex = (oldIndex + 1) % Capacity;
        } while (!m_index.compare_exchange_weak(oldIndex, newIndex, std::memory_order_acq_rel, std::memory_order_relaxed));

        m_buffer[oldIndex] = messageName;
    }

    std::array<IPC::MessageName, Capacity> m_buffer;
    std::atomic<size_t> m_index { 0 };
};

extern MessageNameRingBuffer<messageNameRingBufferCapacity> gMessageNameRingBuffer;

MessageNameRingBuffer<messageNameRingBufferCapacity>& messageNameRingBuffer();

} // namespace WebKit
