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

WI.NetworkRedirectPreviewContentView = class NetworkRedirectPreviewContentView extends WI.ContentView
{
    constructor(redirect, parentResource, detailView)
    {
        super(null);

        console.assert(redirect instanceof WI.Redirect);
        console.assert(parentResource instanceof WI.Resource);
        console.assert(detailView instanceof WI.NetworkRedirectDetailView);

        this._redirect = redirect;
        this._parentResource = parentResource;
        this._detailView = detailView;

        this.element.classList.add("resource-details", "resource-preview");
    }

    // Protected

    initialLayout()
    {
        super.initialLayout();

        let messageContainer = document.createElement("div");
        messageContainer.className = "message-text-view";

        let messageText = messageContainer.appendChild(document.createElement("div"));
        messageText.textContent = WI.UIString("No content available because this request was redirected.");

        let linkContainer = document.createElement("div");
        let link = linkContainer.appendChild(document.createElement("a"));
        link.textContent = WI.UIString("View Final Request");
        link.style.color = "var(--syntax-highlight-link-color)";
        link.style.textDecoration = "underline";
        link.style.cursor = "pointer";
        link.addEventListener("click", (event) => {
            event.preventDefault();
            event.stopPropagation();

            if (this._detailView && typeof this._detailView.showParentResource === "function")
                this._detailView.showParentResource();
        });
        messageContainer.appendChild(linkContainer);

        this.element.appendChild(messageContainer);
    }
};

WI.NetworkRedirectPreviewContentView.ReferencePage = WI.ReferencePage.NetworkTab.PreviewPane;
