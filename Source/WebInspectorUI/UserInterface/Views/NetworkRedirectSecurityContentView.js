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

WI.NetworkRedirectSecurityContentView = class NetworkRedirectSecurityContentView extends WI.ContentView
{
    constructor(redirect, parentResource)
    {
        super(null);

        console.assert(redirect instanceof WI.Redirect);
        console.assert(parentResource instanceof WI.Resource);

        this._redirect = redirect;
        this._parentResource = parentResource;

        this.element.classList.add("resource-details", "resource-security");
    }

    // Protected

    initialLayout()
    {
        super.initialLayout();

        let scheme = this._redirect.urlComponents.scheme;
        let isSecure = scheme === "https" || scheme === "wss";

        if (!isSecure) {
            let messageContainer = WI.createMessageTextView(WI.UIString("The redirect was requested insecurely."), true);
            this.element.appendChild(messageContainer);
            return;
        }

        // FIXME: <https://webkit.org/b/190214> Backend doesn't send security information (Security.Security)
        // for redirectResponse. Protocol supports these fields but they're not populated.
        let connectionSection = new WI.ResourceDetailsSection(WI.UIString("Connection"), "connection");
        this.element.appendChild(connectionSection.element);

        connectionSection.markIncompleteSectionWithMessage(WI.UIString("Detailed security information is not available for redirects."));

        let certificateSection = new WI.ResourceDetailsSection(WI.UIString("Certificate"), "certificate");
        this.element.appendChild(certificateSection.element);

        certificateSection.markIncompleteSectionWithMessage(WI.UIString("Certificate information is not available for redirects."));
    }
};

WI.NetworkRedirectSecurityContentView.ReferencePage = WI.ReferencePage.NetworkTab.SecurityPane;
