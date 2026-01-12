/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    distribution and/or other materials provided with the distribution.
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

WI.NetworkRedirectSizesContentView = class NetworkRedirectSizesContentView extends WI.ContentView
{
    constructor(redirect, parentResource)
    {
        super(null);

        console.assert(redirect instanceof WI.Redirect);
        console.assert(parentResource instanceof WI.Resource);

        this._redirect = redirect;
        this._parentResource = parentResource;

        this.element.classList.add("resource-details", "resource-sizes");
    }

    // Protected

    initialLayout()
    {
        super.initialLayout();

        let contentElement = this.element.appendChild(document.createElement("div"));
        contentElement.className = "content";

        let networkSection = contentElement.appendChild(document.createElement("section"));
        networkSection.className = "network split";

        // FIXME: Backend doesn't send actual size metrics for redirects (requestHeaderBytesSent,
        // responseHeaderBytesReceived, etc.). We estimate sizes by counting header text length.
        // See Network.Metrics in protocol definition.

        let requestHeaderSize = this._estimateHeaderSize(this._redirect.requestHeaders, this._redirect.requestMethod, this._redirect.url);
        let responseHeaderSize = this._estimateHeaderSize(this._redirect.responseHeaders, this._redirect.responseStatusCode, this._redirect.responseStatusText);

        let sendingSection = networkSection.appendChild(document.createElement("div"));
        sendingSection.className = "subsection";

        this._createSizeDisplay(sendingSection, WI.UIString("Bytes Sent"), "Images/Sending.svg",
            WI.UIString("Headers:"), requestHeaderSize,
            WI.UIString("Body:"), 0);

        let bytesDivider = networkSection.appendChild(document.createElement("div"));
        bytesDivider.className = "divider";

        let receivingSection = networkSection.appendChild(document.createElement("div"));
        receivingSection.className = "subsection";

        this._createSizeDisplay(receivingSection, WI.UIString("Bytes Received"), "Images/Receiving.svg",
            WI.UIString("Headers:"), responseHeaderSize,
            WI.UIString("Body:"), 0);

        let noteSection = contentElement.appendChild(document.createElement("section"));
        noteSection.className = "note-section";
        let noteElement = noteSection.appendChild(document.createElement("p"));
        noteElement.className = "note";
        noteElement.textContent = WI.UIString("Sizes are estimates from HTTP header lengths (redirects have no body).");
    }

    // Private

    _estimateHeaderSize(headers, firstLine, secondLine)
    {
        // Estimates HTTP header size in bytes by summing:
        // - Status/request line (e.g., "GET /path HTTP/1.1" or "HTTP/1.1 200 OK")
        // - Each header as "name: value\r\n"
        // - Final "\r\n" terminator
        let size = 0;

        if (typeof firstLine === "string")
            size += firstLine.length + 20; // Request line + " HTTP/1.1\r\n" overhead
        else if (typeof firstLine === "number")
            size += 15 + (secondLine ? secondLine.length : 0); // "HTTP/1.1 " + status code + " " + status text + "\r\n"

        for (let name in headers) {
            let value = headers[name];
            size += name.length + 2 + (value ? value.length : 0) + 2; // "name: value\r\n"
        }

        size += 2; // Final "\r\n"

        return size;
    }

    _createSizeDisplay(parentElement, subtitle, imageSource, label1, value1, label2, value2)
    {
        let subtitleElement = parentElement.appendChild(document.createElement("div"));
        subtitleElement.className = "subtitle";
        subtitleElement.textContent = subtitle;

        let container = parentElement.appendChild(document.createElement("div"));
        container.className = "container";

        let imageElement = container.appendChild(document.createElement("img"));
        if (imageSource)
            imageElement.src = imageSource;

        let bytesElement = container.appendChild(document.createElement("div"));
        bytesElement.className = "bytes";
        bytesElement.textContent = Number.bytesToString(value1 + value2);

        let table = parentElement.appendChild(document.createElement("table"));

        let headerRow = table.appendChild(document.createElement("tr"));
        let label1Element = headerRow.appendChild(document.createElement("td"));
        label1Element.className = "label";
        label1Element.textContent = label1;
        let value1Element = headerRow.appendChild(document.createElement("td"));
        value1Element.textContent = value1 > 0 ? Number.bytesToString(value1) : emDash;

        let bodyRow = table.appendChild(document.createElement("tr"));
        let label2Element = bodyRow.appendChild(document.createElement("td"));
        label2Element.className = "label";
        label2Element.textContent = label2;
        let value2Element = bodyRow.appendChild(document.createElement("td"));
        value2Element.textContent = value2 > 0 ? Number.bytesToString(value2) : emDash;
    }
};
