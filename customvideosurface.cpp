#include "customvideosurface.h"
#include <QDebug>

CustomVideoSurface::CustomVideoSurface(QObject *parent) : QAbstractVideoSurface(parent)
{
}

QList<QVideoFrame::PixelFormat> CustomVideoSurface::supportedPixelFormats(QAbstractVideoBuffer::HandleType handleType) const
{
    Q_UNUSED(handleType);
    // 仅支持高效的像素格式，减少格式转换开销
    return QList<QVideoFrame::PixelFormat>() 
           << QVideoFrame::Format_RGB32
           << QVideoFrame::Format_ARGB32
           << QVideoFrame::Format_BGR32;
}

bool CustomVideoSurface::present(const QVideoFrame &frame)
{
    if (frame.isValid()) {
        QVideoFrame cloneFrame(frame);
        // 映射视频帧内存用于读取
        if (cloneFrame.map(QAbstractVideoBuffer::ReadOnly)) {
            // 从视频帧直接创建QImage，避免额外的内存复制
            QImage image(cloneFrame.bits(),
                         cloneFrame.width(),
                         cloneFrame.height(),
                         cloneFrame.bytesPerLine(),
                         QVideoFrame::imageFormatFromPixelFormat(cloneFrame.pixelFormat()));
            
            // 创建副本以确保安全释放原始帧后图像仍然可用
            QImage copy = image.copy();
            cloneFrame.unmap();
            
            // 发送图像信号
            emit frameAvailable(copy);
            return true;
        }
        cloneFrame.unmap();
    }
    return false;
}