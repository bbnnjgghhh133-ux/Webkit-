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

WI.RedirectTimelineDataGridNode = class RedirectTimelineDataGridNode extends WI.TimelineDataGridNode
{
    constructor(redirect, resource, graphDataSource)
    {
        console.assert(redirect instanceof WI.Redirect);
        console.assert(resource instanceof WI.Resource);

        let redirectRecord = new WI.RedirectTimelineRecord(redirect, resource);
        super([redirectRecord], {graphDataSource});

        this._redirect = redirect;
        this._resource = resource;

        this.element.classList.add("redirect-data-grid-node");
    }

    // Public

    get redirect()
    {
        return this._redirect;
    }

    get data()
    {
        if (this._cachedData)
            return this._cachedData;

        this._cachedData = super.data;
        this._cachedData.domain = WI.displayNameForHost(this._redirect.urlComponents.host);
        this._cachedData.scheme = this._redirect.urlComponents.scheme ? this._redirect.urlComponents.scheme.toUpperCase() : "";
        this._cachedData.method = this._redirect.requestMethod;
        this._cachedData.statusCode = this._redirect.responseStatusCode;
        this._cachedData.name = this._redirect.url;

        // Redirects don't have these properties, but we populate with defaults
        this._cachedData.type = "";
        this._cachedData.cached = false;
        this._cachedData.size = NaN;
        this._cachedData.transferSize = NaN;
        this._cachedData.requestSent = this._redirect.timestamp - (this.graphDataSource ? this.graphDataSource.zeroTime : 0);
        this._cachedData.duration = NaN;
        this._cachedData.latency = NaN;
        this._cachedData.protocol = "";
        this._cachedData.priority = "";
        this._cachedData.remoteAddress = "";
        this._cachedData.connectionIdentifier = "";
        this._cachedData.initiator = null;

        return this._cachedData;
    }

    createCellContent(columnIdentifier, cell)
    {
        let value = this.data[columnIdentifier];

        switch (columnIdentifier) {
        case "name":
            cell.classList.add(WI.ResourceTreeElement.ResourceIconStyleClassName);
            cell.classList.add("redirect");
            cell.title = this._redirect.url;
            return this._createNameCellDocumentFragment();

        case "type":
            return WI.UIString("Redirect");

        case "statusCode":
            cell.title = this._redirect.responseStatusText || "";
            return value || emDash;

        case "cached":
            return emDash;

        case "size":
        case "transferSize":
        case "requestSent":
        case "latency":
        case "duration":
            if (!isNaN(value)) {
                let text = columnIdentifier === "size" || columnIdentifier === "transferSize"
                    ? Number.bytesToString(value, true)
                    : Number.secondsToString(value, true);
                cell.title = text;
                return text;
            }
            return emDash;

        case "domain":
        case "method":
        case "scheme":
        case "protocol":
        case "remoteAddress":
        case "connectionIdentifier":
        case "priority":
            if (value)
                cell.title = value;
            return value || emDash;
        }

        return super.createCellContent(columnIdentifier, cell);
    }

    iconClassNames()
    {
        return [WI.ResourceTreeElement.ResourceIconStyleClassName, "redirect"];
    }

    appendContextMenuItems(contextMenu)
    {
        // Add context menu items for copying redirect request/response
        if (this._redirect.urlComponents.scheme !== "data") {
            contextMenu.appendItem(WI.UIString("Copy HTTP Request Headers"), () => {
                InspectorFrontendHost.copyText(this._stringifyHTTPRequest());
            });

            contextMenu.appendItem(WI.UIString("Copy HTTP Response Headers"), () => {
                InspectorFrontendHost.copyText(this._stringifyHTTPResponse());
            });

            contextMenu.appendSeparator();
        }
    }

    // Private

    _createNameCellDocumentFragment()
    {
        let fragment = document.createDocumentFragment();
        let mainTitle = this._redirect.urlComponents.lastPathComponent || this._redirect.url;
        fragment.append(mainTitle);

        let subtitle = WI.displayNameForHost(this._redirect.urlComponents.host);
        if (mainTitle !== subtitle) {
            let subtitleElement = fragment.appendChild(document.createElement("span"));
            subtitleElement.classList.add("subtitle");
            subtitleElement.textContent = subtitle;
        }

        return fragment;
    }

    _stringifyHTTPRequest()
    {
        let str = `${this._redirect.requestMethod} ${this._redirect.urlComponents.path || "/"} HTTP/1.1\r\n`;
        str += `Host: ${this._redirect.urlComponents.host}\r\n`;

        for (let key in this._redirect.requestHeaders)
            str += `${key}: ${this._redirect.requestHeaders[key]}\r\n`;

        str += "\r\n";
        return str;
    }

    _stringifyHTTPResponse()
    {
        let str = `HTTP/1.1 ${this._redirect.responseStatusCode} ${this._redirect.responseStatusText}\r\n`;

        for (let key in this._redirect.responseHeaders)
            str += `${key}: ${this._redirect.responseHeaders[key]}\r\n`;

        str += "\r\n";
        return str;
    }
};
