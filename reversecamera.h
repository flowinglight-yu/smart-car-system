#ifndef REVERSECAMERA_H
#define REVERSECAMERA_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QThread>
#include <QMutex>
#include <QPixmap>
#include <QImage>
#include <QImageReader>
#include <QBuffer>
#include <QByteArray>
#include <QResizeEvent>
#include <QDebug>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <linux/videodev2.h>    // Linux V4L2视频设备接口
// 移除了 jpeglib.h 依赖
#include "ap3216c.h"            // AP3216C传感器头文件
#include "arcgraph.h"           // 圆弧图形组件头文件
#include "glowtext.h"           // 发光文本组件头文件

#define FRAMEBUFFER_COUNT 3     // 视频缓冲区数量，使用3个缓冲区实现流畅播放

// 摄像头缓冲信息结构体
struct CamBufInfo {
    unsigned char *start;       // 缓冲区起始地址（通过mmap映射到用户空间）
    unsigned long length;       // 缓冲区长度
};

/**
 * @brief 视频采集线程类
 *
 * 该类继承自QThread，在独立线程中处理摄像头数据采集，避免阻塞UI线程
 * 使用Linux V4L2接口进行视频设备操作，支持MJPEG格式的视频流
 */
class VideoThread : public QThread
{
    Q_OBJECT

public:
    explicit VideoThread(QObject *parent = nullptr);
    ~VideoThread();

    /**
     * @brief 初始化摄像头设备
     * @param device 设备路径，如"/dev/video0"
     * @return 成功返回true，失败返回false
     */
    bool initCamera(const QString &device);

    /**
     * @brief 停止视频采集
     */
    void stopCapture();

    /**
     * @brief 开始视频采集
     */
    void startCapture();

signals:
    /**
     * @brief 新帧准备就绪信号
     * @param image 解码后的图像数据
     */
    void frameReady(const QImage &image);

    /**
     * @brief 错误发生信号
     * @param error 错误描述信息
     */
    void errorOccurred(const QString &error);

protected:
    /**
     * @brief 线程主循环函数
     *
     * 在此函数中进行视频帧的采集、解码和发送
     */
    void run() override;

private:
    int m_fd;                                   // 视频设备文件描述符
    bool m_running;                             // 线程运行状态标志
    bool m_initialized;                         // 摄像头初始化状态标志
    CamBufInfo m_bufInfos[FRAMEBUFFER_COUNT];  // 视频缓冲区信息数组
    int m_frameWidth;                           // 视频帧宽度
    int m_frameHeight;                          // 视频帧高度
    QMutex m_mutex;                            // 线程同步互斥锁

    // V4L2视频设备操作相关函数
    /**
     * @brief 打开视频设备
     * @param device 设备路径
     * @return 成功返回true
     */
    bool openDevice(const QString &device);

    /**
     * @brief 查询设备能力
     * @return 成功返回true
     */
    bool queryCapability();

    /**
     * @brief 设置视频格式（分辨率、像素格式等）
     * @return 成功返回true
     */
    bool setFormat();

    /**
     * @brief 初始化内存映射缓冲区
     * @return 成功返回true
     */
    bool initBuffers();

    /**
     * @brief 开始视频流
     * @return 成功返回true
     */
    bool startStreaming();

    /**
     * @brief 停止视频流
     */
    void stopStreaming();

    /**
     * @brief 清理资源（释放内存映射、关闭设备等）
     */
    void cleanup();

    /**
     * @brief 使用Qt内置功能解码JPEG数据为QImage
     * @param jpegData JPEG数据指针
     * @param jpegSize JPEG数据大小
     * @return 解码后的QImage对象
     */
    QImage decodeJpegToImage(unsigned char *jpegData, unsigned long jpegSize);
};

/**
 * @brief 倒车摄像头主界面类
 *
 * 提供用户界面，包括视频显示区域、控制按钮和设备选择功能
 */
class ReverseCamera : public QWidget
{
    Q_OBJECT

public:
    explicit ReverseCamera(QWidget *parent = nullptr);
    ~ReverseCamera();

signals:
    /**
     * @brief 返回主界面信号
     */
    void backToMain();

protected:
    /**
     * @brief 窗口显示事件处理
     * @param event 显示事件
     */
    void showEvent(QShowEvent *event) override;

    /**
     * @brief 窗口隐藏事件处理
     * @param event 隐藏事件
     */
    void hideEvent(QHideEvent *event) override;

private slots:
    /**
     * @brief 开始/停止摄像头按钮点击槽函数
     */
    void onStartCameraClicked();

    /**
     * @brief 设备选择改变槽函数
     */
    void onDeviceSelectionChanged();

    /**
     * @brief 返回按钮点击槽函数
     */
    void onBackClicked();

    /**
     * @brief 新视频帧处理槽函数
     * @param image 新的视频帧图像
     */
    void onFrameReady(const QImage &image);

    /**
     * @brief 摄像头错误处理槽函数
     * @param error 错误信息
     */
    void onCameraError(const QString &error);

    /**
     * @brief AP3216C传感器数据更新槽函数
     */
    void onAp3216cDataChanged();

private:
    // UI界面组件
    QLabel *m_videoLabel;           // 视频显示标签（显示摄像头画面）
    QPushButton *m_startButton;     // 开启/停止摄像头按钮
    QComboBox *m_deviceCombo;       // 视频设备选择下拉框
    QPushButton *m_backButton;      // 返回主界面按钮

    // 布局管理器
    QHBoxLayout *m_mainLayout;      // 主水平布局
    QVBoxLayout *m_rightLayout;     // 右侧垂直布局（控制面板）

    // 视频采集相关
    VideoThread *m_videoThread;     // 视频采集线程对象
    bool m_cameraStarted;          // 摄像头启动状态标志

    // AP3216C传感器相关组件
    Ap3216c *m_ap3216cSensor;      // AP3216C传感器对象
    ArcGraph *m_proximityArc;      // 接近距离圆弧显示控件
    GlowText *m_proximityText;     // 接近距离数值显示控件
    QLabel *m_sensorTitle;         // 传感器标题

    /**
     * @brief 初始化用户界面
     */
    void setupUI();

    /**
     * @brief 扫描系统中的视频设备
     */
    void scanVideoDevices();

    /**
     * @brief 更新接近传感器显示
     * @param psValue 接近传感器数值
     */
    void updateProximitySensor(int psValue);
};

#endif // REVERSECAMERA_H
