/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "config.h"
#include "NativeImage.h"

#if USE(CG)

#include "CGSubimageCacheWithTimer.h"
#include "GeometryUtilities.h"
#include "GraphicsContextCG.h"
#include "ImageBuffer.h"
#include "Logging.h"
#include <limits>
#include <pal/spi/cg/CoreGraphicsSPI.h>
#include <pal/spi/cg/ImageIOSPI.h>

#include "CoreVideoSoftLink.h"
#include "VideoToolboxSoftLink.h"

namespace WebCore {

RefPtr<NativeImage> NativeImage::create(PlatformImagePtr&& image, std::optional<HDRImageGainMap>&& hdrGainMap)
{
    if (!image)
        return nullptr;
    if (CGImageGetWidth(image.get()) > std::numeric_limits<int>::max() || CGImageGetHeight(image.get()) > std::numeric_limits<int>::max())
        return nullptr;
    return adoptRef(*new NativeImage(WTF::move(image), WTF::move(hdrGainMap)));
}

RefPtr<NativeImage> NativeImage::createTransient(PlatformImagePtr&& image)
{
    if (!image)
        return nullptr;
    // FIXME: GraphicsContextCG caching should be made better and this should be the default mode
    // for NativeImage, as we cannot guarantee all the places that draw images to not cache unwanted
    // images.
    RetainPtr<CGImage> transientImage = adoptCF(CGImageCreateCopy(image.get())); // Make a shallow copy so the metadata change doesn't affect the caller.
    if (!transientImage)
        return nullptr;
    image = nullptr;
    CGImageSetCachingFlags(transientImage.get(), kCGImageCachingTransient);
    return create(WTF::move(transientImage));
}

static void setDictionaryValue(CFMutableDictionaryRef dictionary, CFStringRef key, size_t value)
{
    auto valueNumber = adoptCF(CFNumberCreate(nullptr,  kCFNumberSInt64Type,  &value));
    CFDictionarySetValue(dictionary, key, valueNumber.get());
}

static void setDictionaryValue(CFMutableDictionaryRef dictionary, CFStringRef key, unsigned value)
{
    auto valueNumber = adoptCF(CFNumberCreate(nullptr,  kCFNumberSInt32Type,  &value));
    CFDictionarySetValue(dictionary, key, valueNumber.get());
}

static void setDictionaryValue(CFMutableDictionaryRef dictionary, CFStringRef key, float value)
{
    auto valueNumber = adoptCF(CFNumberCreate(nullptr, kCFNumberFloatType, &value));
    CFDictionarySetValue(dictionary, key, valueNumber.get());
}

#if HAVE(SUPPORT_HDR_DISPLAY_APIS)
static PlatformImagePtr applyHDRGainMap(const PlatformImagePtr& platformImage, const HDRImageGainMap& hdrGainMap)
{
    if (!canLoad_VideoToolbox_VTCreateCGImageFromCVPixelBuffer())
        return nullptr;

    size_t width = CGImageGetWidth(platformImage.get());
    size_t height = CGImageGetHeight(platformImage.get());

    auto platformMetadata = hdrGainMap.metadata.get();
    auto platformHDRGainMap = hdrGainMap.gainMap.get();
    auto platformColorSpace = hdrGainMap.colorSpace.platformColorSpace();

    // Create sourceBuffer.

    auto sourceSurface = IOSurface::createFromImage(nullptr, platformImage.get());
    if (!sourceSurface) {
        RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with inputSurface=%p", sourceSurface.get());
        return nullptr;
    }

    CVPixelBufferRef sourceBuffer;
    CFDictionaryRef sourceBufferAttributes = nullptr;

    auto status = CVPixelBufferCreateWithIOSurface(kCFAllocatorDefault, sourceSurface->surface(), sourceBufferAttributes, &sourceBuffer);

    auto sourceBufferPtr = adoptCF(sourceBuffer);
    if (status != kCVReturnSuccess || !sourceBufferPtr) {
        RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with status=%d and sourceBuffer=%p", static_cast<int>(status), sourceBufferPtr.get());
        return nullptr;
    }

    // CCreate targetBufferAttributes.

    unsigned sourcePixelFormat = kCVPixelFormatType_32BGRA;
    RetainPtr colorSpace = CGImageGetColorSpace(platformImage.get());

    RetainPtr sourceAttributesPtr = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    setDictionaryValue(sourceAttributesPtr.get(), kCVPixelBufferWidthKey, width);
    setDictionaryValue(sourceAttributesPtr.get(), kCVPixelBufferHeightKey, height);
    setDictionaryValue(sourceAttributesPtr.get(), kCVPixelBufferPixelFormatTypeKey, sourcePixelFormat);
    CFDictionarySetValue(sourceAttributesPtr.get(), kCVImageBufferCGColorSpaceKey, colorSpace.get());

    unsigned targetPixelFormat = 'l64r'; // *** kCVPixelFormatType_64RGBAHalf;
    float targetHeadRoom = 4.92; // FIXME: get the headroom from the metadata
    CFStringRef targetColorSpace = kCGColorSpaceDisplayP3_PQ;

    RetainPtr targetOptionsPtr = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    setDictionaryValue(targetOptionsPtr.get(), kCVPixelBufferPixelFormatTypeKey, targetPixelFormat);
    setDictionaryValue(targetOptionsPtr.get(), kCGTargetHeadroom, targetHeadRoom);
    CFDictionarySetValue(targetOptionsPtr.get(), kCGTargetColorSpace, targetColorSpace); // *** output should be PQ

    CFDictionaryRef targetBufferAttributes = nullptr;
    status = CGImageCreatePixelBufferAttributesForHDRTarget(kCGImageHDRTargetHDR, sourceAttributesPtr.get(), targetOptionsPtr.get(), &targetBufferAttributes);

    auto targetBufferAttributesPtr = adoptCF(targetBufferAttributes);
    if (status != kCVReturnSuccess || !targetBufferAttributesPtr) {
        RELEASE_LOG_ERROR(Images, "applyHDRGainMap() failed with status=%d, targetBufferAttributes=%p", static_cast<int>(status), targetBufferAttributesPtr.get());
        return nullptr;
    }

    // CCreate targetBuffer.

    CVPixelBufferRef targetBuffer = nullptr;
    status = CVPixelBufferCreate(
        kCFAllocatorDefault,
        width,
        height,
        targetPixelFormat,
        targetBufferAttributesPtr.get(),
        &targetBuffer);

    auto targetBufferPtr = adoptCF(targetBuffer);
    if (status != kCVReturnSuccess || !targetBuffer) {
        RELEASE_LOG_ERROR(Images, "CVPixelBufferCreate() failed with status=%d and targetBuffer=%p", static_cast<int>(status), targetBufferPtr.get());
        return nullptr;
    }

    // Set sRGB color space on gain map if it doesn't have one
#if HAVE(CVBUFFERCOPYATTACHMENTS)
    RetainPtr ouputColorSpaceRef = adoptCF(CVBufferCopyAttachment(targetBufferPtr.get(), kCVImageBufferCGColorSpaceKey, nullptr));
#else
    RetainPtr ouputColorSpaceRef = adoptCF(CVBufferGetAttachment(targetBufferPtr.get(), kCVImageBufferCGColorSpaceKey, nullptr));
#endif
    RetainPtr outputColorSpace = static_cast<CGColorSpaceRef>(const_cast<void*>(ouputColorSpaceRef.get()));
    if (!outputColorSpace) {
        if (RetainPtr pqColorSpace = adoptCF(CGColorSpaceCreateWithName(kCGColorSpaceDisplayP3_PQ)))
            CVBufferSetAttachment(targetBufferPtr.get(), kCVImageBufferCGColorSpaceKey, pqColorSpace.get(), kCVAttachmentMode_ShouldPropagate);
    }

    // CCreate gainMapOptionsPtr.

    RetainPtr gainMapOptionsPtr = adoptCF(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
    CFDictionarySetValue(gainMapOptionsPtr.get(), kCGImageAuxiliaryDataRepresentation, kCGImageAuxiliaryDataRepresentationPixelBuffer);
    CFDictionarySetValue(gainMapOptionsPtr.get(), kCGImageAuxiliaryDataIncludeMeteorPlusMetadata, kCFBooleanTrue);
    CFDictionarySetValue(gainMapOptionsPtr.get(), kCGGenerateFlexGTC, kCFBooleanTrue);
    CFDictionarySetValue(gainMapOptionsPtr.get(), kCGImageAuxiliaryDataInfoMetadata, platformMetadata);
    CFDictionarySetValue(gainMapOptionsPtr.get(), kCGFlexRangeAlternateColorSpace, platformColorSpace);

    // CCreate targetPlatformImage.

    status = CGImageApplyHDRGainMap(sourceBufferPtr.get(), platformHDRGainMap, targetBufferPtr.get(), gainMapOptionsPtr.get());
    if (status != kCVReturnSuccess) {
        RELEASE_LOG_ERROR(Images, "CGImageApplyHDRGainMap() failed with status=%d", static_cast<int>(status));
        return nullptr;
    }

    CGImageRef targetPlatformImage = nullptr;
    status = VTCreateCGImageFromCVPixelBuffer(targetBufferPtr.get(), nullptr, &targetPlatformImage);
    auto targetPlatformImagePtr = adoptCF(targetPlatformImage);
    if (status != kCVReturnSuccess || !targetPlatformImage) {
        RELEASE_LOG_ERROR(Images, "VTCreateCGImageFromCVPixelBuffer() failed with status=%d and targetPlatformImage=%p", static_cast<int>(status), targetPlatformImagePtr.get());
        return nullptr;
    }

    return WTF::move(targetPlatformImagePtr);
}
#endif

const PlatformImagePtr& NativeImage::platformImageForDrawing() const
{
    if (!m_hdrGainMap)
        return m_platformImage;

#if HAVE(SUPPORT_HDR_DISPLAY_APIS)
    PlatformImagePtr platformImage = applyHDRGainMap(m_platformImage, *m_hdrGainMap);
    m_hdrGainMap = std::nullopt;

    if (platformImage)
        const_cast<NativeImage&>(*this).replacePlatformImage(WTF::move(platformImage));
#endif

    return m_platformImage;
}

IntSize NativeImage::size() const
{
    return IntSize(CGImageGetWidth(m_platformImage.get()), CGImageGetHeight(m_platformImage.get()));
}

bool NativeImage::hasAlpha() const
{
    CGImageAlphaInfo info = CGImageGetAlphaInfo(m_platformImage.get());
    return (info >= kCGImageAlphaPremultipliedLast) && (info <= kCGImageAlphaFirst);
}

DestinationColorSpace NativeImage::colorSpace() const
{
    return DestinationColorSpace(CGImageGetColorSpace(m_platformImage.get()));
}

void NativeImage::computeHeadroom()
{
#if HAVE(SUPPORT_HDR_DISPLAY)
    float headroom = CGImageGetContentHeadroom(m_platformImage.get());
    m_headroom = Headroom(std::max<float>(headroom, Headroom::None));
#endif
}

Headroom NativeImage::headroom() const
{
    return m_headroom;
}

std::optional<Color> NativeImage::singlePixelSolidColor() const
{
    if (size() != IntSize(1, 1))
        return std::nullopt;

    std::array<uint8_t, 4> pixel; // RGBA
    auto bitmapContext = adoptCF(CGBitmapContextCreate(pixel.data(), 1, 1, 8, pixel.size(), sRGBColorSpaceSingleton(), static_cast<uint32_t>(kCGImageAlphaPremultipliedLast) | static_cast<uint32_t>(kCGBitmapByteOrder32Big)));

    if (!bitmapContext)
        return std::nullopt;

    CGContextSetBlendMode(bitmapContext.get(), kCGBlendModeCopy);
    CGContextDrawImage(bitmapContext.get(), CGRectMake(0, 0, 1, 1), platformImage().get());

    if (!pixel[3])
        return Color::transparentBlack;

    return makeFromComponentsClampingExceptAlpha<SRGBA<uint8_t>>(pixel[0] * 255 / pixel[3], pixel[1] * 255 / pixel[3], pixel[2] * 255 / pixel[3], pixel[3]);
}

void NativeImage::clearSubimages()
{
#if CACHE_SUBIMAGES
    CGSubimageCacheWithTimer::clearImage(platformImage().get());
#endif
}

} // namespace WebCore

#endif // USE(CG)
