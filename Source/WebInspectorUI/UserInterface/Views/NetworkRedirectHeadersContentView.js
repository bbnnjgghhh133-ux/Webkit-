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

WI.NetworkRedirectHeadersContentView = class NetworkRedirectHeadersContentView extends WI.ContentView
{
    constructor(redirect, parentResource)
    {
        const representedObject = null;
        super(representedObject);

        console.assert(redirect instanceof WI.Redirect, redirect);
        console.assert(parentResource instanceof WI.Resource, parentResource);

        this._redirect = redirect;
        this._parentResource = parentResource;

        this.element.classList.add("resource-details", "resource-headers");
        this.element.tabIndex = 0;
    }

    // Protected

    initialLayout()
    {
        super.initialLayout();

        let summarySection = new WI.ResourceDetailsSection(WI.UIString("Summary"), "summary");
        this.element.appendChild(summarySection.element);

        summarySection.appendKeyValuePair(WI.UIString("URL"), this._redirect.url.insertWordBreakCharacters(), "url");

        let status = emDash;
        if (this._redirect.responseStatusCode)
            status = `${this._redirect.responseStatusCode}${this._redirect.responseStatusText ? " " + this._redirect.responseStatusText : ""}`;
        summarySection.appendKeyValuePair(WI.UIString("Status"), status);

        summarySection.appendKeyValuePair(WI.UIString("Source"), WI.UIString("Network"));

        let requestSection = new WI.ResourceDetailsSection(WI.UIString("Request"), "redirect");
        this.element.appendChild(requestSection.element);

        // FIXME: <https://webkit.org/b/190214> Web Inspector: expose full load metrics for redirect requests
        requestSection.appendKeyValuePair(`${this._redirect.requestMethod} ${this._redirect.urlComponents.path}`, null, "h1-status");

        if (this._redirect.requestHeaders && Object.keys(this._redirect.requestHeaders).length) {
            for (let [key, value] of this._createSortedArrayForHeaders(this._redirect.requestHeaders))
                requestSection.appendKeyValuePair(key, value, "header");
        }

        let responseSection = new WI.ResourceDetailsSection(WI.UIString("Redirect Response"), "redirect");
        this.element.appendChild(responseSection.element);

        // FIXME: <https://webkit.org/b/190214> Web Inspector: expose full load metrics for redirect requests
        responseSection.appendKeyValuePair(`${this._redirect.responseStatusCode} ${this._redirect.responseStatusText}`, null, "h1-status");

        if (this._redirect.responseHeaders && Object.keys(this._redirect.responseHeaders).length) {
            for (let [key, value] of this._createSortedArrayForHeaders(this._redirect.responseHeaders))
                responseSection.appendKeyValuePair(key, value, "header");
        }
    }

    // Private

    _createSortedArrayForHeaders(headers)
    {
        return Object.entries(headers).sort((a, b) => a[0].toLowerCase().extendedLocaleCompare(b[0].toLowerCase()));
    }
};
