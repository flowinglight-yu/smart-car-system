#include "app.h"

App::App(QWidget *parent)
    : QWidget(parent)
    , musicPlayer(nullptr)      // 初始化为空指针，支持懒加载
    , videoPlayer(nullptr)      // 初始化为空指针，支持懒加载
    , reverseCamera(nullptr)    // 初始化为空指针，支持懒加载
    , guard(nullptr)            // 初始化Guard为空指针，支持懒加载
{
    // 设置主窗口尺寸和最小尺寸
    this->resize(800, 480);
    this->setMinimumSize(800, 480);

    // 创建主界面部件
    mainWidget = new QWidget(this);          // 主容器
    topWidget = new QWidget();               // 顶部区域
    middleWidget = new QWidget();            // 中间区域
    bottomWidget = new QWidget();            // 底部区域

    // 创建主界面布局
    mainVLayout = new QVBoxLayout();    // 总布局
    topHLayout = new QHBoxLayout();     // 顶部布局
    bottomHLayout = new QHBoxLayout();  // 底部布局
    middleHLayout = new QHBoxLayout();  // 中间布局

    // 创建时间显示部件
    timeLabel = new QLabel();
    timeLabel->setObjectName("timeLabel"); // 设置对象名用于样式表
    timeLabel->setAlignment(Qt::AlignCenter); // 居中对齐
    timeLabel->setText("Loading time..."); // 初始显示文本
    timer = new QTimer(this);               // 创建并启动定时器
    connect(timer, &QTimer::timeout, this, &App::updateTime);
    timer->start(1000);                     // 每1000毫秒（1秒）更新一次
    updateTime();                           // 立即更新一次时间显示

    /* 用循环实例化中间的3个按钮和底部3个按钮 */
    for(int i = 0; i < 3; i++){
        mid_pushButton[i] = new QPushButton();
        mid_pushButton[i]->setObjectName(tr("mid_pushButton%1").arg(QString::number(i))); // 设置对象名用于样式表
        mid_pushButton[i]->setFocusPolicy(Qt::NoFocus); // 禁用焦点（避免虚线框）
        bottom_pushButton[i] = new QPushButton();
        bottom_pushButton[i]->setObjectName(tr("bottom_pushButton%1").arg(QString::number(i))); // 设置对象名用于样式表
        bottom_pushButton[i]->setFocusPolicy(Qt::NoFocus); // 禁用焦点（避免虚线框）
    }

    /********** 主布局设置 **********/
    mainVLayout->addWidget(topWidget);       // 添加顶部区域
    mainVLayout->addWidget(middleWidget);    // 添加中间区域
    mainVLayout->addWidget(bottomWidget);    // 添加底部区域
    mainWidget->setLayout(mainVLayout);      // 应用主布局
    mainVLayout->setAlignment(Qt::AlignCenter);  // 居中对齐
    mainVLayout->setContentsMargins(0, 0, 0, 0); // 移除布局边距

    /********** 顶部布局设置 **********/
    topHLayout->setAlignment(Qt::AlignCenter); // 居中对齐
    topHLayout->setContentsMargins(10, 10, 10, 10); // 设置边距
    topHLayout->addWidget(timeLabel); // 添加时间标签到顶部布局
    topWidget->setLayout(topHLayout); // 应用顶部布局
    topWidget->setFixedHeight(100); // 设置顶部区域高度

    /********** 中间布局设置 **********/
    middleHLayout->setAlignment(Qt::AlignCenter); // 居中对齐
    middleHLayout->setContentsMargins(5, 0, 0, 0); // 设置左边距
    middleHLayout->setSpacing(50); // 设置所有控件之间的间距为50像素

    middleHLayout->addWidget(mid_pushButton[0]);   // 添加音乐按钮
    mid_pushButton[0]->setFixedSize(150,150);
    mid_pushButton[0]->setText("Music");  // 设置按钮文本
    middleHLayout->addWidget(mid_pushButton[1]);  // 添加视频按钮
    mid_pushButton[1]->setFixedSize(150,150);       // 设置按钮尺寸
    mid_pushButton[1]->setText("Video");
    middleHLayout->addWidget(mid_pushButton[2]);  // 添加相册按钮
    mid_pushButton[2]->setFixedSize(150,150);       // 设置按钮尺寸
    mid_pushButton[2]->setText("Photo Album");

    middleWidget->setLayout(middleHLayout);      // 应用中间布局
    middleWidget->setFixedHeight(170);        // 固定中间区域

    /********** 底部布局设置 **********/
    bottomHLayout->setAlignment(Qt::AlignCenter); // 居中对齐
    bottomHLayout->setContentsMargins(5, 0, 0, 0); // 设置左边距
    bottomHLayout->setSpacing(50); // 设置所有控件之间的间距为50像素

    bottomHLayout->addWidget(bottom_pushButton[0]);   // 添加天气按钮
    bottom_pushButton[0]->setFixedSize(150,150);
    bottom_pushButton[0]->setText("Weather");  // 设置按钮文本
    bottomHLayout->addWidget(bottom_pushButton[1]);  // 添加哨兵按钮
    bottom_pushButton[1]->setFixedSize(150,150);       // 设置按钮尺寸
    bottom_pushButton[1]->setText("Guard");
    bottomHLayout->addWidget(bottom_pushButton[2]);  // 添加倒车按钮
    bottom_pushButton[2]->setFixedSize(150,150);       // 设置按钮尺寸
    bottom_pushButton[2]->setText("Reverse");

    bottomWidget->setLayout(bottomHLayout);      // 应用底部布局
    bottomWidget->setFixedHeight(170);        // 固定区域高度

    // 连接按钮点击事件
    connect(mid_pushButton[0], SIGNAL(clicked()), this, SLOT(openMusicPlayer()));
    connect(mid_pushButton[1], SIGNAL(clicked()), this, SLOT(openVideoPlayer()));
    connect(bottom_pushButton[1], SIGNAL(clicked()), this, SLOT(openGuard()));  // 连接Guard按钮
    connect(bottom_pushButton[2], SIGNAL(clicked()), this, SLOT(openReverseCamera()));

    /* 指定文件 */
    QFile file(":/style.qss");

    /* 判断文件是否存在 */
    if (file.exists() ) {
        /* 以只读的方式打开 */
        file.open(QFile::ReadOnly);
        /* 以字符串的方式保存读出的结果 */
        QString styleSheet = QLatin1String(file.readAll());
        /* 设置全局样式 */
        this->setStyleSheet(styleSheet);
        /* 关闭文件 */
        file.close();
    }
}

App::~App()
{
    // 析构时清理所有可能存在的实例
    if (musicPlayer) {
        delete musicPlayer;
        musicPlayer = nullptr;
    }

    if (videoPlayer) {
        delete videoPlayer;
        videoPlayer = nullptr;
    }

    if (reverseCamera) {
        delete reverseCamera;
        reverseCamera = nullptr;
    }

    if (guard) {
        delete guard;
        guard = nullptr;
    }
}

// 窗口大小调整事件处理
void App::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)  // 避免未使用参数警告
    mainWidget->resize(this->size()); // 使主容器始终填满窗口
}

// 更新时间显示的槽函数
void App::updateTime()
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QString timeString = currentTime.toString("yyyy-MM-dd hh:mm:ss dddd");
    timeLabel->setText(timeString);
}

/*添加音乐播放槽函数的实现*/
void App::openMusicPlayer()
{
    if (!musicPlayer) {
        qDebug() << "创建音乐播放器实例";
        musicPlayer = new MusicPlayer();
        // 连接返回信号
        connect(musicPlayer, SIGNAL(backToMain()), this, SLOT(showMain()));
    }                              //懒加载
    this->hide();                 // 隐藏主界面
    musicPlayer->show();          // 显示音乐播放器
}

/*添加视频播放槽函数的实现*/
void App::openVideoPlayer()
{
    if (!videoPlayer) {
        qDebug() << "创建视频播放器实例";
        videoPlayer = new VideoPlayer();
        // 连接返回信号
        connect(videoPlayer, SIGNAL(backToMain()), this, SLOT(showMain()));
    }
    this->hide();                 // 隐藏主界面
    videoPlayer->show();          // 显示视频播放器
}

/*添加Guard槽函数的实现*/
void App::openGuard()
{
    if (!guard) {
        qDebug() << "创建Guard实例";
        guard = new Guard();
        // 连接返回信号
        connect(guard, SIGNAL(backToMain()), this, SLOT(showMain()));
    }
    this->hide();                 // 隐藏主界面
    guard->show();                // 显示Guard界面
}

/*添加倒车影像槽函数的实现*/
void App::openReverseCamera()
{
    if (!reverseCamera) {
        qDebug() << "创建倒车影像实例";
        reverseCamera = new ReverseCamera();
        // 连接倒车影像专用的返回信号（用于完全销毁资源）
        connect(reverseCamera, SIGNAL(backToMain()), this, SLOT(onReverseCameraBack()));
    }
    this->hide();                  // 隐藏主界面
    reverseCamera->show();         // 显示倒车影像
}

/**
 * @brief 通用的显示主界面函数
 * 用于音乐播放器、视频播放器和Guard的返回（不销毁实例）
 */
void App::showMain()
{
    // 隐藏所有子界面
    if (musicPlayer) {
        musicPlayer->hide();
    }
    if (videoPlayer) {
        videoPlayer->hide();
    }
    if (guard) {
        guard->hide();
    }
    // 注意：这里不处理reverseCamera，因为它有专门的处理函数

    // 显示主界面
    this->show();
}

/**
 * @brief 销毁倒车影像实例
 */
void App::destroyReverseCamera()
{
    if (reverseCamera) {
        qDebug() << "销毁倒车影像实例，释放所有资源";
        // 断开信号连接（可选，delete会自动处理）
        disconnect(reverseCamera, nullptr, this, nullptr);
        // 删除实例，这会触发完整的析构链：
        delete reverseCamera;
        reverseCamera = nullptr;
        qDebug() << "倒车影像资源完全释放完成";
    }
}

/**
 * @brief 专门处理倒车影像返回的槽函数
 * 实现完全的资源回收
 */
void App::onReverseCameraBack()
{
    // 先隐藏倒车影像界面
    if (reverseCamera) {
        reverseCamera->hide();
    }

    // 显示主界面
    this->show();

    // 销毁倒车影像实例，完全释放资源
    destroyReverseCamera();
}
