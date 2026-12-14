// SPDX-License-Identifier: BSD-3-Clause

#include "stage.h"

#include <QtCore/QCoreApplication>
#include <QtGui/QEventPoint>
#include <QtGui/QPointingDevice>
#include <QtQuick/QQuickGraphicsDevice>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickRenderTarget>
#include <QtTest/QTest>

#import <Metal/Metal.h>

struct Stage::Target
{
    id<MTLTexture> texture = nil;
};

namespace {

// What a window's layer on the screen has (Qt 6.11.3, qrhimetal.mm, QMetalSwapChain)
constexpr MTLPixelFormat windowFormat = MTLPixelFormatBGRA8Unorm;

id<MTLDevice> metalDevice()
{
    static id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    return device;
}

id<MTLCommandQueue> metalQueue()
{
    static id<MTLCommandQueue> queue = [metalDevice() newCommandQueue];
    return queue;
}

} // namespace

void *Stage::device()
{
    return (__bridge void *)metalDevice();
}

Stage::Stage(QSize size, int samples, StepDriver *driver, QPointingDevice *touchScreen)
    : m_window(&m_control),
      m_target(std::make_unique<Target>()),
      m_driver(driver),
      m_touchScreen(touchScreen)
{
    m_window.setGeometry(QRect(QPoint(), size));
    m_window.contentItem()->setSize(size);
    m_window.setGraphicsDevice(QQuickGraphicsDevice::fromDeviceAndCommandQueue(
            (MTLDevice *)id(metalDevice()), (MTLCommandQueue *)id(metalQueue())));
    m_control.setSamples(samples);
    if (!m_control.initialize())
        return;

    // one pixel for each unit: the size of a picture makes no pipeline another one
    MTLTextureDescriptor *description =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:windowFormat
                                                               width:NSUInteger(size.width())
                                                              height:NSUInteger(size.height())
                                                           mipmapped:NO];
    description.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    description.storageMode = MTLStorageModeShared;
    m_target->texture = [metalDevice() newTextureWithDescriptor:description];
    if (!m_target->texture)
        return;
    m_window.setRenderTarget(QQuickRenderTarget::fromMetalTexture(
            (MTLTexture *)id(m_target->texture), windowFormat, windowFormat, size, samples, 1,
            QQuickRenderTarget::Flag::MultisampleResolve));
    QObject::connect(&m_control, &QQuickRenderControl::renderRequested, &m_window,
                     [this] { m_changed = true; });
    QObject::connect(&m_control, &QQuickRenderControl::sceneChanged, &m_window,
                     [this] { m_changed = true; });

    // Items take the active focus only in a window that has it
    QFocusEvent focus(QEvent::FocusIn, Qt::ActiveWindowFocusReason);
    QCoreApplication::sendEvent(&m_window, &focus);
    m_valid = true;
}

Stage::~Stage()
{
    release();
}

void Stage::draw()
{
    // before the picture, and after it what the picture has started
    QCoreApplication::processEvents();
    if (!std::exchange(m_changed, false))
        return;
    @autoreleasepool {
        m_control.polishItems();
        m_control.beginFrame();
        m_control.sync();
        m_control.render();
        m_control.endFrame();
    }
    QCoreApplication::processEvents();
}

QImage Stage::picture() const
{
    // the pictures before this one are done when an empty order behind them is
    id<MTLCommandBuffer> last = [metalQueue() commandBuffer];
    [last commit];
    [last waitUntilCompleted];
    QImage image(m_window.size(), QImage::Format_ARGB32_Premultiplied);
    [m_target->texture getBytes:image.bits()
                    bytesPerRow:NSUInteger(image.bytesPerLine())
                     fromRegion:MTLRegionMake2D(0, 0, NSUInteger(image.width()),
                                                NSUInteger(image.height()))
                    mipmapLevel:0];
    return image;
}

void Stage::advance(int milliseconds)
{
    constexpr int step = 16;
    for (int elapsed = 0; elapsed < milliseconds; elapsed += step) {
        m_driver->advanceBy(qMin(step, milliseconds - elapsed));
        draw();
    }
}

void Stage::touch(QEventPoint::State state)
{
    // The sequence hands the event to the window when it goes out of scope
    QTest::QTouchEventSequence sequence = QTest::touchEvent(&m_window, m_touchScreen);
    const QPoint position = m_position.toPoint();
    if (state == QEventPoint::State::Pressed)
        sequence.press(0, position, &m_window);
    else if (state == QEventPoint::State::Released)
        sequence.release(0, position, &m_window);
    else
        sequence.move(0, position, &m_window);
}

void Stage::press(QPointF position)
{
    m_position = position;
    m_down = true;
    touch(QEventPoint::State::Pressed);
}

void Stage::move(QPointF position)
{
    m_position = position;
    touch(QEventPoint::State::Updated);
}

void Stage::release()
{
    if (!std::exchange(m_down, false))
        return;
    touch(QEventPoint::State::Released);
    // the finger leaves no mouse behind where it was
    leave();
}

void Stage::hover(QPointF position)
{
    for (const QPointF place : { QPointF(-1, -1), position }) {
        QMouseEvent event(QEvent::MouseMove, place, place, Qt::NoButton, Qt::NoButton,
                          Qt::NoModifier);
        event.setTimestamp(quint64(m_driver->elapsed()));
        QCoreApplication::sendEvent(&m_window, &event);
    }
}

void Stage::leave()
{
    QEvent event(QEvent::Leave);
    QCoreApplication::sendEvent(&m_window, &event);
}

void Stage::key(int key, const QString &text)
{
    for (const QEvent::Type type : { QEvent::KeyPress, QEvent::KeyRelease }) {
        QKeyEvent event(type, key, Qt::NoModifier, text);
        QCoreApplication::sendEvent(&m_window, &event);
    }
}
