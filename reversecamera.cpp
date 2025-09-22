#include "reversecamera.h"
#include <QApplication>
#include <QMessageBox>
#include <QFileInfo>
#include <QFile>

// ==================== VideoThread 类实现 ====================

/**
 * @brief VideoThread构造函数
 * 初始化各种成员变量为默认值
 */
VideoThread::VideoThread(QObject *parent)
    : QThread(parent)
    , m_fd(-1)                  // 设备文件描述符初始化为-1（无效值）
    , m_running(false)          // 线程运行状态为false
    , m_initialized(false)      // 初始化状态为false
    , m_frameWidth(640)         // 默认帧宽度640像素
    , m_frameHeight(480)        // 默认帧高度480像素
{
    // 清零缓冲区信息数组
    memset(m_bufInfos, 0, sizeof(m_bufInfos));
}

/**
 * @brief VideoThread析构函数
 * 确保资源正确释放
 */
VideoThread::~VideoThread()
{
    stopCapture();  // 停止采集
    cleanup();      // 清理资源
}

/**
 * @brief 初始化摄像头设备
 * 这是摄像头使用的入口函数，完成所有必要的初始化步骤
 */
bool VideoThread::initCamera(const QString &device)
{
    QMutexLocker locker(&m_mutex);  // 线程安全保护

    // 如果已经初始化过，先清理旧的资源
    if (m_initialized) {
        cleanup();
    }

    // 执行初始化步骤，任何一步失败都会返回false
    if (!openDevice(device)) {
        return false;
    }

    if (!queryCapability()) {
        cleanup();
        return false;
    }

    if (!setFormat()) {
        cleanup();
        return false;
    }

    if (!initBuffers()) {
        cleanup();
        return false;
    }

    m_initialized = true;
    return true;
}

/**
 * @brief 打开视频设备文件
 * 使用系统调用open()打开设备文件，获取文件描述符
 */
bool VideoThread::openDevice(const QString &device)
{
    // 以读写模式打开设备文件
    m_fd = open(device.toLocal8Bit().data(), O_RDWR);
    if (m_fd < 0) {
        // 打开失败，发送错误信号
        emit errorOccurred(QString("Failed to open device %1: %2").arg(device).arg(strerror(errno)));
        return false;
    }
    return true;
}

/**
 * @brief 查询设备能力
 * 使用V4L2的VIDIOC_QUERYCAP命令查询设备是否支持视频采集
 */
bool VideoThread::queryCapability()
{
    struct v4l2_capability cap = {0};

    // 查询设备能力
    if (ioctl(m_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        emit errorOccurred("Failed to query device capabilities");
        return false;
    }

    // 检查设备是否支持视频采集功能
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        emit errorOccurred("Device is not a video capture device");
        return false;
    }

    return true;
}

/**
 * @brief 设置视频格式
 * 配置视频的分辨率和像素格式（MJPEG）
 */
bool VideoThread::setFormat()
{
    struct v4l2_format fmt = {0};

    // 设置格式参数
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;     // 视频采集类型
    fmt.fmt.pix.width = m_frameWidth;           // 设置宽度
    fmt.fmt.pix.height = m_frameHeight;         // 设置高度
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;  // 使用MJPEG格式

    // 应用格式设置
    if (ioctl(m_fd, VIDIOC_S_FMT, &fmt) < 0) {
        emit errorOccurred("Failed to set video format");
        return false;
    }

    // 验证设备是否支持MJPEG格式
    if (fmt.fmt.pix.pixelformat != V4L2_PIX_FMT_MJPEG) {
        emit errorOccurred("Device does not support MJPEG format");
        return false;
    }

    // 更新实际的帧尺寸（设备可能调整了请求的尺寸）
    m_frameWidth = fmt.fmt.pix.width;
    m_frameHeight = fmt.fmt.pix.height;

    return true;
}

/**
 * @brief 初始化内存映射缓冲区
 * 创建多个缓冲区用于视频数据的循环使用，提高性能
 */
bool VideoThread::initBuffers()
{
    struct v4l2_requestbuffers reqbuf = {0};
    struct v4l2_buffer buf = {0};

    // 请求分配缓冲区
    reqbuf.count = FRAMEBUFFER_COUNT;           // 缓冲区数量
    reqbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;  // 视频采集类型
    reqbuf.memory = V4L2_MEMORY_MMAP;           // 使用内存映射方式

    if (ioctl(m_fd, VIDIOC_REQBUFS, &reqbuf) < 0) {
        emit errorOccurred("Failed to request buffers");
        return false;
    }

    // 为每个缓冲区设置内存映射
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    for (buf.index = 0; buf.index < FRAMEBUFFER_COUNT; buf.index++) {
        // 查询缓冲区信息
        if (ioctl(m_fd, VIDIOC_QUERYBUF, &buf) < 0) {
            emit errorOccurred("Failed to query buffer");
            return false;
        }

        // 保存缓冲区长度
        m_bufInfos[buf.index].length = buf.length;

        // 将内核缓冲区映射到用户空间
        m_bufInfos[buf.index].start = static_cast<unsigned char*>(
            mmap(nullptr, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, buf.m.offset)
            );

        // 检查映射是否成功
        if (m_bufInfos[buf.index].start == MAP_FAILED) {
            emit errorOccurred("Failed to map buffer");
            return false;
        }
    }

    // 将所有缓冲区加入队列，准备接收数据
    for (buf.index = 0; buf.index < FRAMEBUFFER_COUNT; buf.index++) {
        if (ioctl(m_fd, VIDIOC_QBUF, &buf) < 0) {
            emit errorOccurred("Failed to queue buffer");
            return false;
        }
    }

    return true;
}

/**
 * @brief 开始视频流
 * 启动视频设备开始采集数据
 */
bool VideoThread::startStreaming()
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (ioctl(m_fd, VIDIOC_STREAMON, &type) < 0) {
        emit errorOccurred("Failed to start streaming");
        return false;
    }

    return true;
}

/**
 * @brief 停止视频流
 * 停止视频设备的数据采集
 */
void VideoThread::stopStreaming()
{
    if (m_fd >= 0) {
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ioctl(m_fd, VIDIOC_STREAMOFF, &type);
    }
}

/**
 * @brief 清理所有资源
 * 释放内存映射、关闭设备文件、重置状态
 */
void VideoThread::cleanup()
{
    stopStreaming();  // 首先停止视频流

    // 解除所有缓冲区的内存映射
    for (int i = 0; i < FRAMEBUFFER_COUNT; i++) {
        if (m_bufInfos[i].start && m_bufInfos[i].start != MAP_FAILED) {
            munmap(m_bufInfos[i].start, m_bufInfos[i].length);
            m_bufInfos[i].start = nullptr;
            m_bufInfos[i].length = 0;
        }
    }

    // 关闭设备文件
    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }

    m_initialized = false;
}

/**
 * @brief 开始视频采集
 * 启动视频流并开始线程
 */
void VideoThread::startCapture()
{
    QMutexLocker locker(&m_mutex);

    if (!m_initialized) {
        emit errorOccurred("Camera not initialized");
        return;
    }

    if (!startStreaming()) {
        return;
    }

    m_running = true;
    start();  // 启动线程，会调用run()函数
}

/**
 * @brief 停止视频采集
 * 停止线程并等待线程结束
 */
void VideoThread::stopCapture()
{
    m_running = false;  // 设置停止标志

    if (isRunning()) {
        quit();         // 请求线程退出
        wait(3000);     // 等待最多3秒钟线程结束
    }
}

/**
 * @brief 线程主循环函数
 * 在独立线程中循环采集视频帧、解码并发送信号
 */
void VideoThread::run()
{
    struct v4l2_buffer buf = {0};
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    while (m_running) {
        // 使用select进行超时控制，避免无限阻塞
        fd_set fds;
        struct timeval tv;

        FD_ZERO(&fds);          // 清零文件描述符集合
        FD_SET(m_fd, &fds);     // 添加视频设备文件描述符
        tv.tv_sec = 1;          // 设置1秒超时
        tv.tv_usec = 0;

        // 等待设备有数据可读
        int ret = select(m_fd + 1, &fds, nullptr, nullptr, &tv);

        if (ret < 0) {
            if (errno != EINTR) {  // 如果不是中断错误
                emit errorOccurred("Select failed");
                break;
            }
            continue;  // 中断错误则继续
        }

        if (ret == 0) {
            // 超时，继续下一次循环
            continue;
        }

        if (!FD_ISSET(m_fd, &fds)) {
            continue;  // 文件描述符没有准备好
        }

        // 从队列中取出包含数据的缓冲区
        if (ioctl(m_fd, VIDIOC_DQBUF, &buf) < 0) {
            if (errno != EAGAIN) {
                emit errorOccurred("Failed to dequeue buffer");
                break;
            }
            continue;
        }

        // 检查缓冲区索引的有效性
        if (buf.index >= FRAMEBUFFER_COUNT) {
            // 重新将缓冲区加入队列
            ioctl(m_fd, VIDIOC_QBUF, &buf);
            continue;
        }

        // 解码JPEG数据为QImage
        QImage image = decodeJpegToImage(m_bufInfos[buf.index].start, buf.bytesused);

        // 将缓冲区重新加入队列，供下次使用
        if (ioctl(m_fd, VIDIOC_QBUF, &buf) < 0) {
            emit errorOccurred("Failed to requeue buffer");
            break;
        }

        // 如果图像解码成功，发送信号到UI线程
        if (!image.isNull()) {
            emit frameReady(image);
        }

        // 控制帧率，避免CPU占用过高（约30fps）
        msleep(33);
    }

    stopStreaming();  // 循环结束后停止视频流
}

/**
 * @brief 使用Qt内置功能解码JPEG数据为QImage
 * 使用Qt的QImageReader从内存中读取JPEG数据并解码
 */
QImage VideoThread::decodeJpegToImage(unsigned char *jpegData, unsigned long jpegSize)
{
    // 方法1：使用QImageReader（推荐，更灵活）
    QByteArray data(reinterpret_cast<const char*>(jpegData), jpegSize);
    QBuffer buffer(&data);
    buffer.open(QIODevice::ReadOnly);

    QImageReader reader(&buffer);
    reader.setFormat("JPEG");  // 明确指定格式，提高性能

    QImage image = reader.read();

    // 检查是否解码成功
    if (image.isNull()) {
        qDebug() << "JPEG decode failed:" << reader.errorString();
        return QImage();
    }

    return image;

    /* 方法2：使用QImage::loadFromData（更简单）
    QByteArray data(reinterpret_cast<const char*>(jpegData), jpegSize);
    QImage image;
    if (!image.loadFromData(data, "JPEG")) {
        qDebug() << "JPEG decode failed with loadFromData";
        return QImage();
    }
    return image;
    */

    /* 方法3：使用QPixmap::loadFromData（如果直接需要QPixmap）
    QByteArray data(reinterpret_cast<const char*>(jpegData), jpegSize);
    QPixmap pixmap;
    if (!pixmap.loadFromData(data, "JPEG")) {
        qDebug() << "JPEG decode failed with QPixmap";
        return QImage();
    }
    return pixmap.toImage();
    */
}

// ==================== ReverseCamera 类实现 ====================
// 其余代码保持不变...

/**
 * @brief ReverseCamera构造函数
 * 初始化UI界面和视频采集线程
 */
ReverseCamera::ReverseCamera(QWidget *parent)
    : QWidget(parent)
    , m_videoLabel(nullptr)
    , m_startButton(nullptr)
    , m_deviceCombo(nullptr)
    , m_backButton(nullptr)
    , m_mainLayout(nullptr)
    , m_rightLayout(nullptr)
    , m_videoThread(nullptr)
    , m_cameraStarted(false)
    , m_ap3216cSensor(nullptr)
    , m_proximityArc(nullptr)
    , m_proximityText(nullptr)
    , m_sensorTitle(nullptr)
{
    setupUI();           // 初始化用户界面
    scanVideoDevices();  // 扫描可用的视频设备

    // 创建视频采集线程并连接信号槽
    m_videoThread = new VideoThread(this);
    connect(m_videoThread, &VideoThread::frameReady, this, &ReverseCamera::onFrameReady);
    connect(m_videoThread, &VideoThread::errorOccurred, this, &ReverseCamera::onCameraError);

    // 创建AP3216C传感器对象并连接信号槽
    m_ap3216cSensor = new Ap3216c(this);
    connect(m_ap3216cSensor, &Ap3216c::ap3216cDataChanged, this, &ReverseCamera::onAp3216cDataChanged);
}

/**
 * @brief ReverseCamera析构函数
 * 清理视频线程资源
 */
ReverseCamera::~ReverseCamera()
{
    if (m_videoThread) {
        m_videoThread->stopCapture();  // 停止采集
        delete m_videoThread;          // 删除线程对象
    }

    if (m_ap3216cSensor) {
        m_ap3216cSensor->setCapture(false);  // 停止传感器采集
    }
}

/**
 * @brief 初始化用户界面
 * 创建和布局所有UI组件，设置样式
 */
void ReverseCamera::setupUI()
{
    // 设置窗口尺寸
    this->resize(800, 480);
    this->setMinimumSize(800, 480);

    // 创建主水平布局
    m_mainLayout = new QHBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);
    m_mainLayout->setSpacing(20);

    // 创建视频显示区域
    m_videoLabel = new QLabel();
    m_videoLabel->setFixedSize(640, 480);  // 固定视频显示尺寸
    m_videoLabel->setObjectName("videoLabel");
    m_videoLabel->setScaledContents(true); // 自动缩放内容
    m_videoLabel->setAlignment(Qt::AlignCenter);
    m_videoLabel->setText("Camera Preview\n(Click start)");
    m_videoLabel->setStyleSheet("border: 2px solid #333; background-color: #000; color: #fff; font-size: 16px;");

    // 创建右侧控制面板
    QWidget *rightPanel = new QWidget();
    rightPanel->setFixedWidth(130);
    m_rightLayout = new QVBoxLayout(rightPanel);
    m_rightLayout->setSpacing(10);  // 设置合理的间距
    m_rightLayout->setContentsMargins(0, 0, 0, 0);

    // 创建控制按钮和组件
    m_startButton = new QPushButton("start");
    m_startButton->setObjectName("startButton");
    m_startButton->setFixedHeight(40);

    m_deviceCombo = new QComboBox();
    m_deviceCombo->setObjectName("deviceCombo");
    m_deviceCombo->setFixedHeight(35);

    // 创建传感器标题
    m_sensorTitle = new QLabel("接近距离");
    m_sensorTitle->setAlignment(Qt::AlignCenter);
    m_sensorTitle->setStyleSheet("QLabel { color: #4bf3f9; font-size: 12px; font-weight: bold; margin: 5px 0; }");
    m_sensorTitle->setFixedHeight(20);

    // 创建圆弧显示控件
    m_proximityArc = new ArcGraph();
    m_proximityArc->setFixedSize(110, 110);  // 设置圆弧大小
    m_proximityArc->setstartAngle(90);     // 设置起始角度
    m_proximityArc->setangleLength(0);     // 初始角度为0

    // 创建数值显示控件
    m_proximityText = new GlowText();
    m_proximityText->setTextData("0");
    m_proximityText->setFontSize(12);
    m_proximityText->setTextColor(QColor("#4bf3f9"));
    m_proximityText->setFixedHeight(25);

    m_backButton = new QPushButton("Back");
    m_backButton->setObjectName("backButton");
    m_backButton->setFixedHeight(40);

    // 将控件添加到右侧垂直布局
    m_rightLayout->addWidget(m_startButton);
    m_rightLayout->addWidget(m_deviceCombo);

    // 添加传感器相关控件
    m_rightLayout->addSpacing(10);  // 添加一些间距
    m_rightLayout->addWidget(m_sensorTitle);
    m_rightLayout->addWidget(m_proximityArc, 0, Qt::AlignCenter);
    m_rightLayout->addWidget(m_proximityText, 0, Qt::AlignCenter);

    m_rightLayout->addStretch();  // 添加弹性空间，将返回按钮推到底部
    m_rightLayout->addWidget(m_backButton);

    // 将视频区域和控制面板添加到主布局
    m_mainLayout->addWidget(m_videoLabel);
    m_mainLayout->addWidget(rightPanel);

    // 连接信号槽
    connect(m_startButton, &QPushButton::clicked, this, &ReverseCamera::onStartCameraClicked);
    connect(m_deviceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ReverseCamera::onDeviceSelectionChanged);
    connect(m_backButton, &QPushButton::clicked, this, &ReverseCamera::onBackClicked);

    // 加载外部样式表文件
    QFile file(":/reversecamera.qss");
    if (file.exists()) {
        file.open(QFile::ReadOnly);
        QString styleSheet = QLatin1String(file.readAll());
        this->setStyleSheet(styleSheet);
        file.close();
    }
}

/**
 * @brief 扫描系统中可用的视频设备
 * 检查/dev/video*设备文件，将可用设备添加到下拉框
 */
void ReverseCamera::scanVideoDevices()
{
    m_deviceCombo->clear();

    // 扫描/dev/video0到/dev/video9
    for (int i = 0; i < 10; i++) {
        QString device = QString("/dev/video%1").arg(i);
        if (QFileInfo::exists(device)) {
            // 设备存在，添加到下拉框
            m_deviceCombo->addItem(QString("video%1").arg(i), device);
        }
    }
    // 检查是否找到设备
    if (m_deviceCombo->count() == 0) {
        m_deviceCombo->addItem("No devices found", "");
        m_startButton->setEnabled(false);  // 没有设备时禁用开始按钮
    } else {
        m_startButton->setEnabled(true);   // 有设备时启用开始按钮
    }
}

/**
 * @brief 开始/停止摄像头按钮点击处理
 * 根据当前状态切换摄像头的启动和停止
 */
void ReverseCamera::onStartCameraClicked()
{
    if (!m_cameraStarted) {
        // 当前未启动，准备启动摄像头
        QString device = m_deviceCombo->currentData().toString();
        if (device.isEmpty()) {
            QMessageBox::warning(this, "Warning", "No device selected");
            return;
        }

        // 初始化并启动摄像头
        if (m_videoThread->initCamera(device)) {
            m_videoThread->startCapture();
            m_cameraStarted = true;
            m_startButton->setText("Stop Camera");   // 更改按钮文本
            m_deviceCombo->setEnabled(false);        // 禁用设备选择

            // 启动传感器数据采集
            m_ap3216cSensor->setCapture(true);
        } else {
            QMessageBox::critical(this, "Error", "Failed to initialize camera");
        }
    } else {
        // 当前已启动，停止摄像头
        m_videoThread->stopCapture();
        m_cameraStarted = false;
        m_startButton->setText("start");     // 恢复按钮文本
        m_deviceCombo->setEnabled(true);            // 启用设备选择
        m_videoLabel->setText("Camera Preview\n(Click start)");  // 恢复默认显示

        // 停止传感器数据采集
        m_ap3216cSensor->setCapture(false);

        // 重置传感器显示
        m_proximityArc->setangleLength(0);
        m_proximityText->setTextData("0");
        m_proximityText->setTextColor(QColor("#4bf3f9"));
    }
}

/**
 * @brief 设备选择改变处理
 * 如果摄像头正在运行，重启以应用新设备
 */
void ReverseCamera::onDeviceSelectionChanged()
{
    if (m_cameraStarted) {
        // 摄像头正在运行，需要重启以切换设备
        onStartCameraClicked(); // 停止当前摄像头
        onStartCameraClicked(); // 使用新设备重新启动
    }
}

/**
 * @brief 返回按钮点击处理
 * 停止摄像头并发送返回主界面信号
 */
void ReverseCamera::onBackClicked()
{
    if (m_cameraStarted) {
        // 如果摄像头正在运行，先停止
        m_videoThread->stopCapture();
        m_cameraStarted = false;

        // 停止传感器数据采集
        m_ap3216cSensor->setCapture(false);
    }
    emit backToMain();  // 发送返回主界面信号
}

/**
 * @brief 新视频帧处理
 * 接收从视频线程发送的新帧，显示在界面上
 */
void ReverseCamera::onFrameReady(const QImage &image)
{
    if (!image.isNull()) {
        // 将图像缩放并显示在标签上
        QPixmap pixmap = QPixmap::fromImage(image.scaled(640, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_videoLabel->setPixmap(pixmap);
    }
}

/**
 * @brief 摄像头错误处理
 * 处理来自视频线程的错误信号
 */
void ReverseCamera::onCameraError(const QString &error)
{
    qDebug() << "Camera error:" << error;

    if (m_cameraStarted) {
        // 如果摄像头正在运行，重置状态
        m_cameraStarted = false;
        m_startButton->setText("start");
        m_deviceCombo->setEnabled(true);
        // 停止传感器数据采集
        m_ap3216cSensor->setCapture(false);
    }

    // 在视频显示区域显示错误信息
    m_videoLabel->setText("Camera Error\n" + error);
}

/**
 * @brief AP3216C传感器数据更新处理
 */
void ReverseCamera::onAp3216cDataChanged()
{
    // 获取接近传感器数据
    QString psDataStr = m_ap3216cSensor->psData();
    bool ok;
    int psValue = psDataStr.toInt(&ok);

    if (ok) {
        updateProximitySensor(psValue);
    }
}

/**
 * @brief 更新接近传感器显示
 * @param psValue 接近传感器数值
 */
void ReverseCamera::updateProximitySensor(int psValue)
{
    // 限制数值范围（0-1023）并转换为角度（0-360度）
    int clampedValue = qBound(0, psValue, 1023);
    int angleLength = (clampedValue * 360) / 1023;

    // 更新圆弧显示
    m_proximityArc->setangleLength(angleLength);

    // 更新数值显示
    m_proximityText->setTextData(QString::number(psValue));

    // 根据数值大小改变颜色
    if (psValue > 500) {
        // 数值超过500时显示红色警告
        m_proximityText->setTextColor(QColor("#ff4444"));
        m_proximityArc->setWarning(true);  // 设置圆弧为红色警告状态
    } else {
        // 正常情况下显示蓝色
        m_proximityText->setTextColor(QColor("#4bf3f9"));
        m_proximityArc->setWarning(false);  // 设置圆弧为正常蓝色状态
    }
}

/**
 * @brief 窗口显示事件处理
 * 窗口显示时重新扫描设备
 */
void ReverseCamera::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    scanVideoDevices();  // 重新扫描设备，确保设备列表是最新的
}

/**
 * @brief 窗口隐藏事件处理
 * 窗口隐藏时自动停止摄像头
 */
void ReverseCamera::hideEvent(QHideEvent *event)
{
    // 窗口隐藏时停止摄像头，节省资源
    if (m_cameraStarted) {
        m_videoThread->stopCapture();
        m_cameraStarted = false;
        m_startButton->setText("start");
        m_deviceCombo->setEnabled(true);
        // 停止传感器数据采集
        m_ap3216cSensor->setCapture(false);
    }
    QWidget::hideEvent(event);
}
