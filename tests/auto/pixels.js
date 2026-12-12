// SPDX-License-Identifier: BSD-3-Clause
.pragma library

// Reading the pixels of an image that grabImage() took of an item. The image has the
// device pixels of the window: as many as the item's logical size where the window's device
// pixel ratio is 1 (the platform offscreen), twice as many on a screen with the ratio 2.
// The tests name places in the item's logical coordinates; these functions find the pixel
// that covers such a place at every ratio. A test reads every pixel through them:
//
//     import "../pixels.js" as Pixels
//
//     const image = grabImage(stage);
//     verify(Qt.colorEqual(Pixels.at(image, stage, 116, 20), "#f3edf7"));

// The device pixels per logical pixel of an image of the item
function ratio(image, item) {
    return item.width > 0 ? image.width / item.width : 1;
}

// The pixel at (x, y) in the item's logical coordinates
function at(image, item, x, y) {
    const r = ratio(image, item);
    return image.pixel(Math.floor(x * r), Math.floor(y * r));
}

// The pixel in the middle of the image
function center(image) {
    return image.pixel(Math.floor(image.width / 2), Math.floor(image.height / 2));
}
