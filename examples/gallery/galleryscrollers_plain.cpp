// SPDX-License-Identifier: BSD-3-Clause
// The default build's GalleryScrollers (galleryscrollers.h): the pages keep their
// Flickables' own scrolling, and a selection the style's toolbar and magnifier.
#include "galleryscrollers.h"

namespace Gallery {

GalleryScrollers::GalleryScrollers(QObject *parent) : QObject(parent) { }

void GalleryScrollers::prepareApplication() { }

void GalleryScrollers::attach(QQuickItem *root)
{
    Q_UNUSED(root);
}

void GalleryScrollers::attachSelectionTools(QQuickWindow *window)
{
    Q_UNUSED(window);
}

} // namespace Gallery
