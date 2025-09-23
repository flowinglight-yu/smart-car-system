#include "videoplayer.h"
#include <QCoreApplication>
#include <QFileInfoList>
#include <QDir>


VideoPlayer::VideoPlayer(QWidget *parent)
    : QWidget(parent)
{
    /* 视频播放器布局初始化 - 创建整个UI界面 */
    videoLayout();

    /* 媒体初始化 - 设置QMediaPlayer和播放列表 */
    mediaPlayerInit();

    // 设置EnhancedVideoWidget的缩放模式
    videoWidget->setScaleMode(EnhancedVideoWidget::ScaleToFit);

    /* 扫描本地视频 - 查找myVideo目录下的视频文件 */
    scanVideoFiles();

    /* 设置按钮的属性 - 播放按钮和全屏按钮设为可切换状态 */
    pushButton[0]->setCheckable(true);  // 播放/暂停按钮
    pushButton[4]->setCheckable(true);  // 全屏按钮

    /* === 按钮信号槽连接 === */
    // 播放/暂停按钮
    connect(pushButton[0], SIGNAL(clicked()),
            this, SLOT(btn_play_clicked()));
    // 下一首按钮
    connect(pushButton[1], SIGNAL(clicked()),
            this, SLOT(btn_next_clicked()));
    // 音量减按钮
    connect(pushButton[2], SIGNAL(clicked()),
            this, SLOT(btn_volmedown_clicked()));
    // 音量加按钮
    connect(pushButton[3], SIGNAL(clicked()),
            this, SLOT(btn_volmeup_clicked()));
    // 全屏按钮
    connect(pushButton[4], SIGNAL(clicked()),
            this, SLOT(btn_fullscreen_clicked()));

    /* 返回按钮连接信号槽 - 用于返回主界面 */
    connect(btn_back, SIGNAL(clicked()),
            this, SLOT(btn_back_clicked()));

    /* 列表连接信号槽 - 点击列表项播放对应视频 */
    connect(listWidget, SIGNAL(itemClicked(QListWidgetItem*)),
            this, SLOT(listWidgetCliked(QListWidgetItem*)));

    /* === 媒体播放器信号槽连接 === */
    // 播放器状态变化 - 用于更新播放按钮状态
    connect(videoPlayer,
            SIGNAL(stateChanged(QMediaPlayer::State)),
            this,
            SLOT(mediaPlayerStateChanged(QMediaPlayer::State)));
    // 播放列表当前项变化 - 用于高亮当前播放项
    connect(mediaPlaylist,
            SIGNAL(currentIndexChanged(int)),
            this,
            SLOT(mediaPlaylistCurrentIndexChanged(int)));
    // 媒体时长变化 - 更新总时长显示和进度条范围
    connect(videoPlayer, SIGNAL(durationChanged(qint64)),
            this,
            SLOT(musicPlayerDurationChanged(qint64)));
    // 播放位置变化 - 更新当前时间显示和进度条
    connect(videoPlayer,
            SIGNAL(positionChanged(qint64)),
            this,
            SLOT(mediaPlayerPositionChanged(qint64)));

    /* === 滑块信号槽连接 === */
    // 进度条释放 - 设置播放位置
    connect(durationSlider, SIGNAL(sliderReleased()),
            this, SLOT(durationSliderReleased()));
    // 音量条释放 - 设置音量
    connect(volumeSlider, SIGNAL(sliderReleased()),
            this, SLOT(volumeSliderReleased()));
}


VideoPlayer::~VideoPlayer()
{
    if (videoPlayer) {
        videoPlayer->stop();
    }

    if (uiUpdateTimer) {
        uiUpdateTimer->stop();
    }
}

/**
 * @brief 初始化视频播放器的UI布局
 *
 * 创建完整的视频播放器界面：
 * - 顶部：返回按钮
 * - 中部：左侧视频显示区域，右侧播放列表
 * - 底部：进度条和控制按钮
 */
void VideoPlayer::videoLayout()
{
    /* 设置窗口大小和背景图片 */
    this->resize(800, 480);
    // 设置调色板，用于白色文字显示
    QPalette pal;
    pal.setColor(QPalette::WindowText, Qt::white);

    /* === 创建布局容器 === */
    // 创建3个水平布局容器和布局
    for (int i = 0; i < 3; i++) {
        hWidget[i] = new QWidget();                    // 水平容器
        hWidget[i]->setAutoFillBackground(true);
        hBoxLayout[i] = new QHBoxLayout();             // 水平布局
    }

    // 创建2个垂直布局容器和布局
    for (int i = 0; i < 2; i++) {
        vWidget[i] = new QWidget();                    // 垂直容器
        vWidget[i]->setAutoFillBackground(true);
        vBoxLayout[i] = new QVBoxLayout();             // 垂直布局
    }

    /* === 创建标签 === */
    // 创建时间显示标签（当前时间/总时长）
    for (int i = 0; i < 2; i++) {
        label[i] = new QLabel();
    }

    /* === 创建控制按钮 === */
    // 创建5个控制按钮：播放、下一首、音量减、音量加、全屏
    for (int i = 0; i < 5; i++) {
        pushButton[i] = new QPushButton();
        pushButton[i]->setMaximumSize(44, 44);         // 设置按钮大小
        pushButton[i]->setMinimumSize(44, 44);
    }

    /* 创建返回按钮 */
    btn_back = new QPushButton();
    btn_back->setObjectName("btn_back");
    btn_back->setText("Back");
    btn_back->setMaximumSize(60, 30);
    btn_back->setMinimumSize(60, 30);

    /* === 设置对象名称（用于CSS样式） === */
    vWidget[0]->setObjectName("video_vWidget0");        // 右侧面板
    vWidget[1]->setObjectName("video_vWidget1");        // 底部控制面板
    hWidget[1]->setObjectName("video_hWidget1");        // 进度条容器
    hWidget[2]->setObjectName("video_hWidget2");        // 按钮容器
    pushButton[0]->setObjectName("video_btn_play");     // 播放按钮
    pushButton[1]->setObjectName("video_btn_next");     // 下一首按钮
    pushButton[2]->setObjectName("video_btn_volumedown"); // 音量减按钮
    pushButton[3]->setObjectName("video_btn_volumeup"); // 音量加按钮
    pushButton[4]->setObjectName("video_btn_screen");   // 全屏按钮

    /* === 设置字体和样式 === */
    QFont font;
    font.setPixelSize(18);                             // 设置字体大小
    label[0]->setFont(font);                           // 当前时间标签
    label[1]->setFont(font);                           // 总时长标签

    // 设置标签文字颜色为白色
    pal.setColor(QPalette::WindowText, Qt::white);
    label[0]->setPalette(pal);
    label[1]->setPalette(pal);

    // 设置默认时间显示
    label[0]->setText("00:00");                        // 当前播放时间
    label[1]->setText("/00:00");                       // 总时长

    /* === 创建滑块控件 === */
    // 进度条滑块
    durationSlider = new QSlider(Qt::Horizontal);
    durationSlider->setMaximumHeight(15);
    durationSlider->setObjectName("video_durationSlider");

    // 音量控制滑块
    volumeSlider = new QSlider(Qt::Horizontal);
    volumeSlider->setRange(0, 100);                    // 音量范围0-100
    volumeSlider->setMaximumWidth(80);                 // 限制宽度
    volumeSlider->setObjectName("video_volumeSlider");
    volumeSlider->setValue(50);                        // 默认音量50%

    /* === 创建播放列表 === */
    listWidget = new QListWidget();
    listWidget->setObjectName("video_listWidget");
    // 隐藏滚动条，保持界面简洁
    listWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    listWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    /* === 创建视频显示控件 === */
    // 使用优化的EnhancedVideoWidget替代QVideoWidget
    videoWidget = new EnhancedVideoWidget();
    videoWidget->setStyleSheet("border-image: none;"
                               "background: transparent;"
                               "border:none");

    /* === 主布局构建 === */
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout ->setSpacing(0);
    /* 顶部布局：返回按钮 */
    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(btn_back);
    topLayout->addStretch();                           // 弹性空间，使按钮左对齐
    QWidget *topWidget = new QWidget();
    topWidget->setLayout(topLayout);
    topWidget->setMaximumHeight(40);
    mainLayout->addWidget(topWidget);

    /* === H0布局：主要内容区域（视频+列表） === */
    vWidget[0]->setMinimumSize(200, 360);              // 右侧面板最小尺寸
    vWidget[0]->setMaximumWidth(200);                  // 限制右侧面板宽度
    videoWidget->setMinimumSize(600, 360);             // 视频显示区域最小尺寸

    hBoxLayout[0]->addWidget(videoWidget);             // 左侧：视频显示
    hBoxLayout[0]->addWidget(vWidget[0]);              // 右侧：播放列表

    hWidget[0]->setLayout(hBoxLayout[0]);
    hBoxLayout[0]->setContentsMargins(0, 0, 0, 0);    // 无边距

    mainLayout->addWidget(hWidget[0]);

    /* === V0布局：右侧面板（播放列表） === */
    QSpacerItem *vSpacer0 = new QSpacerItem(0, 80,
                                            QSizePolicy::Minimum,
                                            QSizePolicy::Maximum);
    vBoxLayout[0]->addWidget(listWidget);              // 播放列表
    vBoxLayout[0]->addSpacerItem(vSpacer0);            // 底部空白空间
    vBoxLayout[0]->setContentsMargins(0, 0, 0, 0);

    vWidget[0]->setLayout(vBoxLayout[0]);

    /* === V1布局：底部控制面板 === */
    hWidget[1]->setMaximumHeight(15);                  // 进度条区域高度
    hWidget[2]->setMinimumHeight(65);                  // 按钮区域高度
    vBoxLayout[1]->addWidget(hWidget[1]);              // 上层：进度条
    vBoxLayout[1]->addWidget(hWidget[2]);              // 下层：控制按钮
    vBoxLayout[1]->setAlignment(Qt::AlignCenter);

    vWidget[1]->setLayout(vBoxLayout[1]);
    vWidget[1]->setParent(this);
    // 底部控制面板绝对定位，始终在底部80像素高度
    vWidget[1]->setGeometry(0, this->height() - 80, this->width(), 80);
    vBoxLayout[1]->setContentsMargins(0, 0, 0, 0);
    vWidget[1]->raise();                               // 确保控制面板在最上层
    /* === H1布局：进度条区域 === */
    hBoxLayout[1]->addWidget(durationSlider);
    hBoxLayout[1]->setContentsMargins(0, 0, 0, 0);
    hWidget[1]->setLayout(hBoxLayout[1]);
    /* === H2布局：控制按钮区域 === */
    QSpacerItem *hSpacer0 = new QSpacerItem(300, 80,
                                            QSizePolicy::Expanding,
                                            QSizePolicy::Maximum);
    // 从左到右排列控件
    hBoxLayout[2]->addSpacing(20);                     // 左边距
    hBoxLayout[2]->addWidget(pushButton[0]);           // 播放/暂停按钮
    hBoxLayout[2]->addSpacing(10);                     // 间距
    hBoxLayout[2]->addWidget(pushButton[1]);           // 下一首按钮
    hBoxLayout[2]->addSpacing(10);                     // 间距
    hBoxLayout[2]->addWidget(pushButton[2]);           // 音量减按钮
    hBoxLayout[2]->addWidget(volumeSlider);            // 音量滑块
    hBoxLayout[2]->addWidget(pushButton[3]);           // 音量加按钮
    hBoxLayout[2]->addWidget(label[0]);                // 当前时间
    hBoxLayout[2]->addWidget(label[1]);                // 总时长
    hBoxLayout[2]->addSpacerItem(hSpacer0);            // 弹性空间
    hBoxLayout[2]->addWidget(pushButton[4]);           // 全屏按钮
    hBoxLayout[2]->addSpacing(20);                     // 右边距
    hBoxLayout[2]->setContentsMargins(0, 0, 0, 0);
    hBoxLayout[2]->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    hWidget[2]->setLayout(hBoxLayout[2]);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    /*加载样式表*/
    QFile file(":/videoplayer.qss");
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

/**
 * @brief 初始化媒体播放器和播放列表
 *
 * 设置QMediaPlayer、QMediaPlaylist的基本属性：
 * - 关联播放器和播放列表
 * - 设置视频输出窗口
 * - 配置循环播放模式
 * - 设置默认音量
 */
void VideoPlayer::mediaPlayerInit()
{
    videoPlayer = new QMediaPlayer(this);              // 创建媒体播放器
    mediaPlaylist = new QMediaPlaylist(this);          // 创建播放列表

    mediaPlaylist->clear();                            // 确保播放列表为空
    videoPlayer->setPlaylist(mediaPlaylist);           // 关联播放器和播放列表

    // 使用自定义的视频表面替代标准的视频输出
    videoPlayer->setVideoOutput(videoWidget->videoSurface());

    mediaPlaylist->setPlaybackMode(QMediaPlaylist::Loop); // 设置循环播放模式
    videoPlayer->setVolume(50);                        // 设置默认音量50%

    // 创建并设置UI更新定时器，减少UI更新频率，提高性能
    uiUpdateTimer = new QTimer(this);
    uiUpdateTimer->setInterval(100);  // 每100毫秒更新一次UI
    connect(uiUpdateTimer, &QTimer::timeout, this, &VideoPlayer::updatePlayerUI);
}

/**
 * @brief 窗口大小调整事件处理
 * @param event 调整大小事件
 *
 * 当窗口大小改变时，重新定位底部控制面板，
 * 确保控制面板始终位于窗口底部
 */
void VideoPlayer::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    if (vWidget[1]) {
        // 重新设置底部控制面板的位置和大小
        vWidget[1]->setGeometry(0, this->height() - 80, this->width(), 80);
    }
}

// 添加updatePlayerUI槽函数实现，减少UI更新频率
void VideoPlayer::updatePlayerUI()
{
    if (!videoPlayer)
        return;

    // 更新进度条，但仅在用户未拖动时
    if (!durationSlider->isSliderDown()) {
        qint64 position = videoPlayer->position();
        durationSlider->setValue(position / 1000);

        // 更新时间标签
        int second = position / 1000;
        int minute = second / 60;
        second %= 60;

        QString mediaPosition;
        mediaPosition.clear();

        // 格式化分钟（补零）
        if (minute >= 10)
            mediaPosition = QString::number(minute, 10);
        else
            mediaPosition = "0" + QString::number(minute, 10);

        // 格式化秒钟（补零）
        if (second >= 10)
            mediaPosition = mediaPosition + ":" + QString::number(second, 10);
        else
            mediaPosition = mediaPosition + ":0" + QString::number(second, 10);

        label[0]->setText(mediaPosition);
    }
}

/**
 * @brief 播放/暂停按钮点击处理槽函数
 *
 * 根据当前播放器状态执行相应操作：
 * - 停止状态 → 开始播放
 * - 播放状态 → 暂停播放
 * - 暂停状态 → 继续播放
 */
void VideoPlayer::btn_play_clicked()
{
    int state = videoPlayer->state();
    switch (state) {
    case QMediaPlayer::StoppedState:
        videoPlayer->play();                           // 开始播放
        break;

    case QMediaPlayer::PlayingState:
        videoPlayer->pause();                          // 暂停播放
        break;

    case QMediaPlayer::PausedState:
        videoPlayer->play();                           // 继续播放
        break;
    }
}

/**
 * @brief 下一首按钮点击处理槽函数
 *
 * 停止当前播放，切换到播放列表的下一个视频并开始播放
 */
void VideoPlayer::btn_next_clicked()
{
    videoPlayer->stop();                               // 停止当前播放
    int count = mediaPlaylist->mediaCount();
    if (0 == count)                                    // 检查播放列表是否为空
        return;

    mediaPlaylist->next();                             // 切换到下一个
    videoPlayer->play();                               // 开始播放
}

/**
 * @brief 音量增加按钮点击处理槽函数
 *
 * 每次点击音量增加5，同时更新滑块显示和播放器音量
 */
void VideoPlayer::btn_volmeup_clicked()
{
    volumeSlider->setValue(volumeSlider->value() + 5); // 音量+5
    videoPlayer->setVolume(volumeSlider->value());     // 应用到播放器
}

/**
 * @brief 全屏按钮点击处理槽函数
 *
 * 切换全屏/窗口模式，通过隐藏/显示右侧播放列表实现
 */
void VideoPlayer::btn_fullscreen_clicked()
{
    // 根据按钮状态隐藏或显示右侧面板
    vWidget[0]->setVisible(!pushButton[4]->isChecked());
}

/**
 * @brief 音量减少按钮点击处理槽函数
 *
 * 每次点击音量减少5，同时更新滑块显示和播放器音量
 */
void VideoPlayer::btn_volmedown_clicked()
{
    volumeSlider->setValue(volumeSlider->value() - 5); // 音量-5
    videoPlayer->setVolume(volumeSlider->value());     // 应用到播放器
}

/**
 * @brief 返回按钮点击处理槽函数
 *
 * 停止播放并发射返回信号，通知主窗口切换界面
 */
void VideoPlayer::btn_back_clicked()
{
    videoPlayer->stop();                               // 停止播放
    emit backToMain();                                 // 发射返回信号
}

/**
 * @brief 媒体播放器状态变化处理槽函数
 * @param state 播放器新状态
 *
 * 根据播放器状态更新播放/暂停按钮的显示状态
 */
void VideoPlayer::mediaPlayerStateChanged(QMediaPlayer::State state)
{
    switch (state) {
    case QMediaPlayer::StoppedState:
        pushButton[0]->setChecked(false);              // 按钮不选中
        break;

    case QMediaPlayer::PlayingState:
        pushButton[0]->setChecked(true);               // 按钮选中（播放状态）
        break;

    case QMediaPlayer::PausedState:
        pushButton[0]->setChecked(false);              // 按钮不选中
        break;
    }
}

/**
 * @brief 播放列表项点击处理槽函数
 * @param item 被点击的列表项
 *
 * 播放用户点击的视频文件
 */
void VideoPlayer::listWidgetCliked(QListWidgetItem *item)
{
    videoPlayer->stop();                               // 停止当前播放
    mediaPlaylist->setCurrentIndex(listWidget->row(item)); // 设置播放索引
    videoPlayer->play();                               // 开始播放选中的视频
}

/**
 * @brief 播放列表当前索引变化处理槽函数
 * @param index 新的当前索引
 *
 * 当播放列表的当前项改变时，高亮显示对应的列表项
 */
void VideoPlayer::mediaPlaylistCurrentIndexChanged(int index)
{
    if (-1 == index)                                   // 无效索引检查
        return;

    listWidget->setCurrentRow(index);                  // 高亮当前播放项
}

/**
 * @brief 媒体时长变化处理槽函数
 * @param duration 媒体总时长（毫秒）
 *
 * 当新媒体加载时更新：
 * - 进度条的范围
 * - 总时长标签的显示
 */
void VideoPlayer::musicPlayerDurationChanged(qint64 duration)
{
    durationSlider->setRange(0, duration / 1000);     // 设置进度条范围（秒）

    // 转换毫秒为分:秒格式
    int second  = duration / 1000;
    int minute = second / 60;
    second %= 60;

    QString mediaDuration;
    mediaDuration.clear();

    // 格式化分钟（补零）
    if (minute >= 10)
        mediaDuration = QString::number(minute, 10);
    else
        mediaDuration = "0" + QString::number(minute, 10);

    // 格式化秒钟（补零）
    if (second >= 10)
        mediaDuration = mediaDuration + ":" + QString::number(second, 10);
    else
        mediaDuration = mediaDuration + ":0" + QString::number(second, 10);

    label[1]->setText("/" + mediaDuration);            // 显示总时长
}

/**
 * @brief 媒体播放位置变化处理槽函数
 * @param position 当前播放位置（毫秒）
 *
 * 实时更新：
 * - 进度条位置（仅在用户未拖拽时）
 * - 当前播放时间标签
 */
void VideoPlayer::mediaPlayerPositionChanged(qint64 position)
{
    // 不再每次位置变化都更新UI，而是依赖定时器更新
    // 如果定时器还没启动，则启动它
    if (!uiUpdateTimer->isActive())
        uiUpdateTimer->start();
}

/**
 * @brief 进度条释放处理槽函数
 *
 * 当用户拖拽进度条并释放时，将播放位置跳转到进度条指定位置
 */
void VideoPlayer::durationSliderReleased()
{
    // 设置播放位置（转换秒为毫秒）
    videoPlayer->setPosition(durationSlider->value() * 1000);
}

/**
 * @brief 音量条释放处理槽函数
 *
 * 当用户拖拽音量条并释放时，应用新的音量设置
 */
void VideoPlayer::volumeSliderReleased()
{
    videoPlayer->setVolume(volumeSlider->value());     // 设置音量
}

/**
 * @brief 扫描本地视频文件
 *
 * 扫描应用程序目录下的myVideo文件夹，查找支持的视频格式：
 * - 支持格式：mp4, mkv, wmv, avi
 * - 将找到的视频添加到播放列表和UI列表中
 * - 使用UTF-8编码处理文件名，支持中文等多字节字符
 */
void VideoPlayer::scanVideoFiles()
{
    // 构建视频目录路径
    QDir dir(QCoreApplication::applicationDirPath() + "/myVideo");
    QDir dirbsolutePath(dir.absolutePath());

    if (dirbsolutePath.exists()) {                     // 检查目录是否存在
        QStringList filter;                            // 文件过滤器
        // 定义支持的视频格式
        filter << "*.mp4" << "*.mkv" << "*.wmv" << "*.avi";

        // 获取目录下所有匹配的视频文件
        QFileInfoList files = dirbsolutePath.entryInfoList(filter, QDir::Files);

        // 遍历所有找到的视频文件
        for (int i = 0; i < files.count(); i++) {
            VideoMediaObjectInfo info;

            // 使用UTF-8编码获取文件名，确保中文等字符正确显示
            info.fileName = QString::fromUtf8(files.at(i)
                                                  .fileName()
                                                  .toUtf8()
                                                  .data());
            // 获取完整文件路径
            info.filePath = QString::fromUtf8(files.at(i)
                                                  .filePath()
                                                  .toUtf8()
                                                  .data());

            // 尝试将视频添加到播放列表
            if (mediaPlaylist->addMedia(QUrl::fromLocalFile(info.filePath))) {
                mediaObjectInfo.append(info);           // 保存到信息数组
                listWidget->addItem(info.fileName);     // 添加到UI列表
            } else {
                // 添加失败时输出错误信息
                qDebug() << mediaPlaylist->errorString().toUtf8().data() << endl;
                qDebug() << "  Error number:" << mediaPlaylist->error() << endl;
            }
        }
    }
}
