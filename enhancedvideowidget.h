#ifndef ENHANCEDVIDEOWIDGET_H
#define ENHANCEDVIDEOWIDGET_H

#include <QWidget>
#include <QImage>
#include <QPaintEvent>
#include <QResizeEvent>
#include "customvideosurface.h"

class EnhancedVideoWidget : public QWidget
{
    Q_OBJECT
public:
    explicit EnhancedVideoWidget(QWidget *parent = nullptr);
    ~EnhancedVideoWidget();
    
    // 获取视频表面用于连接到媒体播放器
    QAbstractVideoSurface* videoSurface() const;
    
    // 设置缩放模式
    enum ScaleMode {
        ScaleToFit,    // 保持比例适合窗口
        ScaleToFill    // 填充窗口（可能裁剪）
    };
    void setScaleMode(ScaleMode mode);
    
    // 控制背景
    void setDisplayBackground(bool display);

protected:
    // 重写绘图事件以高效渲染视频
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    // 处理新的视频帧
    void updateFrame(const QImage &frame);

private:
    CustomVideoSurface *m_surface;
    QImage m_currentFrame;
    ScaleMode m_scaleMode;
    bool m_displayBackground;
    
    // 存储缩放后的图像，避免每次绘制时都进行缩放计算
    QImage m_scaledFrame;
    QSize m_lastSize;
    bool m_frameChanged;
    
    // 计算保持宽高比的目标矩形
    QRect calculateTargetRect(const QSize &frameSize, const QSize &widgetSize) const;
    
    // 更新缩放图像
    void updateScaledFrame();
};

#endif // ENHANCEDVIDEOWIDGET_H