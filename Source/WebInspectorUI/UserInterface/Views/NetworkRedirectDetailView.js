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

WI.NetworkRedirectDetailView = class NetworkRedirectDetailView extends WI.NetworkDetailView
{
    constructor(redirect, parentResource, delegate)
    {
        console.assert(redirect instanceof WI.Redirect);
        console.assert(parentResource instanceof WI.Resource);

        super(redirect, delegate);

        this._redirect = redirect;
        this._parentResource = parentResource;

        this.element.classList.add("redirect");

        this._previewContentView = null;
        this._headersContentView = null;
        this._cookiesContentView = null;
        this._sizesContentView = null;
        this._timingContentView = null;
        this._securityContentView = null;
    }

    // Public

    get referencePage()
    {
        return WI.ReferencePage.NetworkTab;
    }

    showParentResource()
    {
        // Delegate to the NetworkTableContentView to select the parent resource row
        if (this._delegate && typeof this._delegate.showRepresentedObject === "function")
            this._delegate.showRepresentedObject(this._parentResource);
    }

    // Protected

    initialLayout()
    {
        this.createDetailNavigationItem("preview", WI.UIString("Preview"));
        this.createDetailNavigationItem("headers", WI.UIString("Headers"));
        this.createDetailNavigationItem("cookies", WI.UIString("Cookies"));
        this.createDetailNavigationItem("sizes", WI.UIString("Sizes"));
        this.createDetailNavigationItem("timing", WI.UIString("Timing"));
        this.createDetailNavigationItem("security", WI.UIString("Security"));

        super.initialLayout();
    }

    // Private

    showContentViewForIdentifier(identifier)
    {
        super.showContentViewForIdentifier(identifier);

        switch (identifier) {
        case "preview":
            this._previewContentView ||= new WI.NetworkRedirectPreviewContentView(this._redirect, this._parentResource, this);
            this._contentBrowser.showContentView(this._previewContentView);
            break;
        case "headers":
            this._headersContentView ||= new WI.NetworkRedirectHeadersContentView(this._redirect, this._parentResource);
            this._contentBrowser.showContentView(this._headersContentView);
            break;
        case "cookies":
            this._cookiesContentView ||= new WI.ResourceCookiesContentView(this._redirect);
            this._contentBrowser.showContentView(this._cookiesContentView);
            break;
        case "sizes":
            this._sizesContentView ||= new WI.NetworkRedirectSizesContentView(this._redirect, this._parentResource);
            this._contentBrowser.showContentView(this._sizesContentView);
            break;
        case "timing":
            this._timingContentView ||= new WI.NetworkRedirectTimingContentView(this._redirect, this._parentResource);
            this._contentBrowser.showContentView(this._timingContentView);
            break;
        case "security":
            this._securityContentView ||= new WI.NetworkRedirectSecurityContentView(this._redirect, this._parentResource);
            this._contentBrowser.showContentView(this._securityContentView);
            break;
        }
    }
};