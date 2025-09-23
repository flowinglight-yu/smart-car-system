#include "enhancedvideowidget.h"
#include <QPainter>

EnhancedVideoWidget::EnhancedVideoWidget(QWidget *parent) 
    : QWidget(parent)
    , m_surface(new CustomVideoSurface(this))
    , m_scaleMode(ScaleToFit)
    , m_displayBackground(true)
    , m_frameChanged(false)
{
    // 设置属性使得widget能够接收焦点
    setFocusPolicy(Qt::StrongFocus);
    
    // 使用Qt::WA_OpaquePaintEvent优化绘制性能
    setAttribute(Qt::WA_OpaquePaintEvent);
    
    // 使用Qt::WA_NoSystemBackground避免系统背景绘制，提高性能
    setAttribute(Qt::WA_NoSystemBackground);
    
    // 必要时启用Qt::WA_PaintOnScreen以进一步优化
    // setAttribute(Qt::WA_PaintOnScreen);
    
    // 连接自定义视频表面的信号
    connect(m_surface, &CustomVideoSurface::frameAvailable, 
            this, &EnhancedVideoWidget::updateFrame);
}

EnhancedVideoWidget::~EnhancedVideoWidget()
{
    // 停止视频表面
    if (m_surface->isActive())
        m_surface->stop();
}

QAbstractVideoSurface* EnhancedVideoWidget::videoSurface() const
{
    return m_surface;
}

void EnhancedVideoWidget::setScaleMode(EnhancedVideoWidget::ScaleMode mode)
{
    if (m_scaleMode != mode) {
        m_scaleMode = mode;
        m_frameChanged = true;  // 触发重新计算缩放帧
        update();
    }
}

void EnhancedVideoWidget::setDisplayBackground(bool display)
{
    if (m_displayBackground != display) {
        m_displayBackground = display;
        update();
    }
}

void EnhancedVideoWidget::updateFrame(const QImage &frame)
{
    m_currentFrame = frame;
    m_frameChanged = true;
    
    // 仅在必要时更新缩放图像
    if (size() != m_lastSize || m_frameChanged) {
        updateScaledFrame();
    }
    
    // 请求重绘
    update();
}

void EnhancedVideoWidget::updateScaledFrame()
{
    if (m_currentFrame.isNull())
        return;
        
    m_lastSize = size();
    
    // 根据缩放模式计算目标区域
    QRect targetRect;
    
    if (m_scaleMode == ScaleToFit) {
        targetRect = calculateTargetRect(m_currentFrame.size(), m_lastSize);
    } else {
        targetRect = QRect(QPoint(0, 0), m_lastSize);
    }
    
    // 使用FastTransformation进行快速缩放
    if (targetRect.size() != m_currentFrame.size()) {
        m_scaledFrame = m_currentFrame.scaled(targetRect.size(), 
                                            Qt::IgnoreAspectRatio, 
                                            Qt::FastTransformation);
    } else {
        m_scaledFrame = m_currentFrame;
    }
    
    m_frameChanged = false;
}

QRect EnhancedVideoWidget::calculateTargetRect(const QSize &frameSize, const QSize &widgetSize) const
{
    float widgetRatio = (float)widgetSize.width() / widgetSize.height();
    float frameRatio = (float)frameSize.width() / frameSize.height();
    
    QRect targetRect;
    
    if (frameRatio > widgetRatio) {
        // 视频比屏幕更宽，上下留黑边
        int newHeight = widgetSize.width() / frameRatio;
        int yOffset = (widgetSize.height() - newHeight) / 2;
        targetRect = QRect(0, yOffset, widgetSize.width(), newHeight);
    } else {
        // 视频比屏幕更高，左右留黑边
        int newWidth = widgetSize.height() * frameRatio;
        int xOffset = (widgetSize.width() - newWidth) / 2;
        targetRect = QRect(xOffset, 0, newWidth, widgetSize.height());
    }
    
    return targetRect;
}

void EnhancedVideoWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    
    QPainter painter(this);
    
    // 绘制黑色背景（如果启用）
    if (m_displayBackground) {
        painter.fillRect(rect(), Qt::black);
    }
    
    if (!m_scaledFrame.isNull()) {
        QRect targetRect;
        
        if (m_scaleMode == ScaleToFit) {
            targetRect = calculateTargetRect(m_currentFrame.size(), size());
        } else {
            targetRect = rect();
        }
        
        // 绘制缩放后的帧
        painter.drawImage(targetRect, m_scaledFrame);
    }
}

void EnhancedVideoWidget::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    m_frameChanged = true;  // 标记需要重新计算缩放帧
    
    // 如果有当前帧，则更新缩放图像
    if (!m_currentFrame.isNull()) {
        updateScaledFrame();
    }
    
    QWidget::resizeEvent(event);
}