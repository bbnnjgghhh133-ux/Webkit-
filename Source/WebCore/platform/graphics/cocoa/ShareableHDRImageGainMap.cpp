/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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
#include "ShareableHDRImageGainMap.h"

#if USE(CG)

#include <pal/spi/cg/ImageIOSPI.h>

namespace WebCore {

std::optional<ShareableHDRImageGainMap> ShareableHDRImageGainMap::create(const std::optional<HDRImageGainMap>& hdrImageGainMap)
{
    if (!hdrImageGainMap || !hdrImageGainMap->gainMap)
        return std::nullopt;

    RetainPtr properties = adoptCF(CGImageMetadataCreateMetadataProperties(hdrImageGainMap->metadata.get()));
    RetainPtr data = CGImageMetadataSerialize(properties.get());
    if (!data)
        return std::nullopt;

    RefPtr sharedHDRGainMap = ShareableCVPixelBuffer::create(hdrImageGainMap->gainMap);
    if (!sharedHDRGainMap)
        return std::nullopt;

    return ShareableHDRImageGainMap { WTF::move(data), sharedHDRGainMap.releaseNonNull(), hdrImageGainMap->colorSpace };
}

std::optional<ShareableHDRImageGainMap> ShareableHDRImageGainMap::createReadOnly(const RetainPtr<CFDataRef>& metadata, std::optional<ShareableCVPixelBufferHandle>&& hdrGainMapHandle, const DestinationColorSpace& colorSpace)
{
    if (!metadata || !hdrGainMapHandle)
        return std::nullopt;

    RefPtr sharedHDRGainMap = ShareableCVPixelBuffer::create(WTF::move(*hdrGainMapHandle), SharedMemory::Protection::ReadOnly);
    if (!sharedHDRGainMap)
        return std::nullopt;

    return ShareableHDRImageGainMap { metadata, sharedHDRGainMap.releaseNonNull(), colorSpace };
}

ShareableHDRImageGainMap::ShareableHDRImageGainMap(const RetainPtr<CFDataRef>& metadata, Ref<ShareableCVPixelBuffer>&& sharedHDRGainMap, const DestinationColorSpace& colorSpace)
    : m_metadata(metadata)
    , m_sharedHDRGainMap(WTF::move(sharedHDRGainMap))
    , m_colorSpace(colorSpace)
{
}

std::optional<HDRImageGainMap> ShareableHDRImageGainMap::createHDRGainMap(BackingStoreCopy copyBehavior)
{
    RetainPtr properties = adoptCF(CGImageMetadataCreateFromData(m_metadata.get()));
    RetainPtr metadata = adoptCF(CGImageMetadataCreateFromMetadataProperties(properties.get()));
    if (!metadata)
        return std::nullopt;

    RetainPtr gainMap = m_sharedHDRGainMap->createPlatformPixelBuffer(copyBehavior);
    if (!gainMap)
        return std::nullopt;

    return HDRImageGainMap { WTF::move(metadata), WTF::move(gainMap), m_colorSpace };
}

std::optional<ShareableCVPixelBufferHandle> ShareableHDRImageGainMap::createReadOnlyHDRGainMapHandle() const
{
    return m_sharedHDRGainMap->createReadOnlyHandle();
}

} // namespace WebCore

#endif // USE(CG)
