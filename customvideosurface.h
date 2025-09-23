#ifndef CUSTOMVIDEOSURFACE_H
#define CUSTOMVIDEOSURFACE_H

#include <QAbstractVideoSurface>
#include <QImage>

class CustomVideoSurface : public QAbstractVideoSurface
{
    Q_OBJECT
public:
    explicit CustomVideoSurface(QObject *parent = nullptr);

    // 定义支持的像素格式（仅支持高效格式）
    QList<QVideoFrame::PixelFormat> supportedPixelFormats(
            QAbstractVideoBuffer::HandleType handleType = QAbstractVideoBuffer::NoHandle) const override;

    // 处理视频帧的核心函数
    bool present(const QVideoFrame &frame) override;

signals:
    // 当有新图像可用时发出信号
    void frameAvailable(const QImage &image);
};

#endif // CUSTOMVIDEOSURFACE_H