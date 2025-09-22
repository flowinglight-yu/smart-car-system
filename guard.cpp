#include "guard.h"
#include <QApplication>
#include <QResizeEvent>
// 添加这个包含文件来明确POSIX函数
#include <unistd.h>

Guard::Guard(QWidget *parent)
    : QWidget(parent)
    , mainWidget(nullptr)
    , mainVLayout(nullptr)
    , buttonLayout(nullptr)
    , startButton(nullptr)
    , stopButton(nullptr)
    , backButton(nullptr)
    , statusLabel(nullptr)
    , titleLabel(nullptr)
    , sensorTimer(nullptr)
    , sensorFd(-1)
    , isGuarding(false)
    , motionProperty("false")
{
    setupUI();
    setupSensor();
    loadStyleSheet();
}

Guard::~Guard()
{
    closeSensor();
}

void Guard::setupUI()
{
    // 设置窗口尺寸
    this->resize(800, 480);
    this->setMinimumSize(800, 480);

    // 创建主要组件
    mainWidget = new QWidget(this);
    mainWidget->setObjectName("guardMainWidget");
    mainVLayout = new QVBoxLayout();
    buttonLayout = new QHBoxLayout();

    // 创建标题
    titleLabel = new QLabel("Guard System");
    titleLabel->setObjectName("guardTitleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setFixedHeight(80);

    // 创建状态显示标签
    statusLabel = new QLabel("Guard System Ready\nClick 'Start Guard' to begin monitoring");
    statusLabel->setObjectName("guardStatusLabel");
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setWordWrap(true);
    statusLabel->setMinimumHeight(200);

    // 创建按钮
    startButton = new QPushButton("Start Guard");
    startButton->setObjectName("guardStartButton");
    startButton->setFixedSize(150, 60);
    startButton->setFocusPolicy(Qt::NoFocus);

    stopButton = new QPushButton("Stop Guard");
    stopButton->setObjectName("guardStopButton");
    stopButton->setFixedSize(150, 60);
    stopButton->setFocusPolicy(Qt::NoFocus);
    stopButton->setEnabled(false);

    backButton = new QPushButton("Back");
    backButton->setObjectName("guardBackButton");
    backButton->setFixedSize(100, 50);
    backButton->setFocusPolicy(Qt::NoFocus);

    // 创建按钮容器
    QWidget *buttonContainer = new QWidget();
    buttonContainer->setObjectName("guardButtonContainer");

    // 设置按钮布局
    buttonLayout->addStretch();
    buttonLayout->addWidget(startButton);
    buttonLayout->addSpacing(30);
    buttonLayout->addWidget(stopButton);
    buttonLayout->addStretch();
    buttonContainer->setLayout(buttonLayout);

    // 设置主布局
    mainVLayout->addWidget(titleLabel);
    mainVLayout->addStretch();
    mainVLayout->addWidget(statusLabel);
    mainVLayout->addStretch();
    mainVLayout->addWidget(buttonContainer);
    mainVLayout->addSpacing(20);

    // 创建底部布局放置返回按钮
    QHBoxLayout *bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();
    bottomLayout->addWidget(backButton);
    bottomLayout->addSpacing(20);

    mainVLayout->addLayout(bottomLayout);
    mainVLayout->setContentsMargins(20, 20, 20, 20);

    mainWidget->setLayout(mainVLayout);

    // 连接信号
    connect(startButton, &QPushButton::clicked, this, &Guard::onStartGuardClicked);
    connect(stopButton, &QPushButton::clicked, this, &Guard::onStopGuardClicked);
    connect(backButton, &QPushButton::clicked, this, &Guard::onBackClicked);

    // 创建传感器读取定时器
    sensorTimer = new QTimer(this);
    connect(sensorTimer, &QTimer::timeout, this, &Guard::readSensorData);
}

void Guard::loadStyleSheet()
{
    /* 指定Guard样式文件 */
    QFile file(":/guard.qss");

    /* 判断文件是否存在 */
    if (file.exists()) {
        /* 以只读的方式打开 */
        file.open(QFile::ReadOnly);
        /* 以字符串的方式保存读出的结果 */
        QString styleSheet = QLatin1String(file.readAll());
        /* 设置Guard窗口样式 */
        this->setStyleSheet(styleSheet);
        /* 关闭文件 */
        file.close();
        qDebug() << "Guard样式表加载成功";
    } else {
        qDebug() << "Guard样式表文件不存在: guard_style.qss";
    }
}

void Guard::setupSensor()
{
    // 尝试打开SR501传感器设备文件
    sensorFd = ::open("/dev/sr501_device", O_RDONLY);  // 使用全局命名空间的open函数
    if (sensorFd < 0) {
        qDebug() << "Failed to open SR501 sensor device";
        statusLabel->setText("Error: Cannot connect to sensor device\nPlease check if the driver is loaded");
        startButton->setEnabled(false);
    } else {
        qDebug() << "SR501 sensor device opened successfully";
    }
}

void Guard::closeSensor()
{
    if (sensorTimer && sensorTimer->isActive()) {
        sensorTimer->stop();
    }

    if (sensorFd >= 0) {
        ::close(sensorFd);  // 使用全局命名空间的close函数，明确指定POSIX close
        sensorFd = -1;
    }
}

void Guard::onStartGuardClicked()
{
    if (sensorFd < 0) {
        statusLabel->setText("Error: Sensor not available");
        return;
    }

    isGuarding = true;
    startButton->setEnabled(false);
    stopButton->setEnabled(true);

    statusLabel->setText("Guard System ACTIVE\nMonitoring for motion...");

    // 开始定时读取传感器数据 (每500毫秒检查一次)
    sensorTimer->start(500);

    qDebug() << "Guard system started";
}

void Guard::onStopGuardClicked()
{
    isGuarding = false;
    startButton->setEnabled(true);
    stopButton->setEnabled(false);

    sensorTimer->stop();

    statusLabel->setText("Guard System STOPPED\nClick 'Start Guard' to resume monitoring");

    // 恢复正常背景色
    updateUI(false);

    qDebug() << "Guard system stopped";
}

void Guard::onBackClicked()
{
    // 如果正在监控，先停止
    if (isGuarding) {
        onStopGuardClicked();
    }

    emit backToMain();
}

void Guard::readSensorData()
{
    if (sensorFd < 0 || !isGuarding) {
        return;
    }

    char sensorValue;
    ssize_t bytesRead = ::read(sensorFd, &sensorValue, 1);  // 使用全局命名空间的read函数

    if (bytesRead > 0) {
        bool motionDetected = (sensorValue == 1);

        if (motionDetected) {
            statusLabel->setText("⚠️ MOTION DETECTED! ⚠️\nIntruder Alert!");
            qDebug() << "Motion detected by SR501 sensor";
        } else {
            statusLabel->setText("Guard System ACTIVE\nMonitoring for motion...\nArea Clear");
        }

        updateUI(motionDetected);
    } else {
        qDebug() << "Failed to read from SR501 sensor";
        statusLabel->setText("Error: Failed to read sensor data");
    }
}

void Guard::updateUI(bool motionDetected)
{
    // 更新motion属性以触发QSS样式变化
    if (motionDetected) {
        setMotion("true");
        // 设置所有相关控件的motion属性
        titleLabel->setProperty("motion", "true");
        statusLabel->setProperty("motion", "true");
        startButton->setProperty("motion", "true");
        stopButton->setProperty("motion", "true");
        backButton->setProperty("motion", "true");
    } else {
        setMotion("false");
        // 清除所有相关控件的motion属性
        titleLabel->setProperty("motion", "false");
        statusLabel->setProperty("motion", "false");
        startButton->setProperty("motion", "false");
        stopButton->setProperty("motion", "false");
        backButton->setProperty("motion", "false");
    }

    // 强制刷新样式
    this->style()->unpolish(this);
    this->style()->polish(this);
    this->update();

    // 刷新子控件样式
    titleLabel->style()->unpolish(titleLabel);
    titleLabel->style()->polish(titleLabel);
    statusLabel->style()->unpolish(statusLabel);
    statusLabel->style()->polish(statusLabel);
    startButton->style()->unpolish(startButton);
    startButton->style()->polish(startButton);
    stopButton->style()->unpolish(stopButton);
    stopButton->style()->polish(stopButton);
    backButton->style()->unpolish(backButton);
    backButton->style()->polish(backButton);
}

void Guard::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)
    mainWidget->resize(this->size());
}
