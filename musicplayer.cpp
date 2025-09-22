#include "musicplayer.h"
#include <QCoreApplication>
#include <QFileInfoList>
#include <QDir>

MusicPlayer::MusicPlayer(QWidget *parent)
    : QWidget(parent), volumeVisible(false)
{

    /* 布局初始化 */
    musicLayout();

    /* 媒体播放器初始化 */
    mediaPlayerInit();

    /* 音量控制初始化 */
    initVolumeControl();

    /* 扫描歌曲 */
    scanSongs();

    /* 按钮信号槽连接 */
    connect(pushButton[0], SIGNAL(clicked()),
            this, SLOT(btn_previous_clicked()));
    connect(pushButton[1], SIGNAL(clicked()),
            this, SLOT(btn_play_clicked()));
    connect(pushButton[2], SIGNAL(clicked()),
            this, SLOT(btn_next_clicked()));
    /*返回主界面的信号与槽*/
    connect(pushButton[6], SIGNAL(clicked()),
            this, SLOT(btn_back_clicked()));
    /*音量按钮的信号与槽*/
    connect(pushButton[5], SIGNAL(clicked()),
            this, SLOT(btn_volume_clicked()));

    /*播放模式复选框的信号与槽*/
    connect(modeCheckBox, SIGNAL(toggled(bool)),
            this, SLOT(modeCheckBox_toggled(bool)));

    /* 媒体信号槽连接 */
    connect(musicPlayer,
            SIGNAL(stateChanged(QMediaPlayer::State)),
            this,
            SLOT(mediaPlayerStateChanged(QMediaPlayer::State)));
    connect(mediaPlaylist,
            SIGNAL(currentIndexChanged(int)),
            this,
            SLOT(mediaPlaylistCurrentIndexChanged(int)));
    connect(musicPlayer, SIGNAL(durationChanged(qint64)),
            this,
            SLOT(musicPlayerDurationChanged(qint64)));
    connect(musicPlayer,
            SIGNAL(positionChanged(qint64)),
            this,
            SLOT(mediaPlayerPositionChanged(qint64)));

    /* 列表信号槽连接 */
    connect(listWidget, SIGNAL(itemClicked(QListWidgetItem*)),
            this, SLOT(listWidgetCliked(QListWidgetItem*)));

    /* slider信号槽连接 */
    connect(durationSlider, SIGNAL(sliderReleased()),
            this, SLOT(durationSliderReleased()));

    /* 音量slider信号槽连接 */
    connect(volumeSlider, SIGNAL(valueChanged(int)),
            this, SLOT(volumeSliderChanged(int)));
    connect(volumeSlider, SIGNAL(sliderReleased()),
            this, SLOT(volumeSliderReleased()));

    /* 失去焦点 */
    this->setFocus();
}

void MusicPlayer::musicLayout()
{
    /* 设置位置与大小,这里固定为800, 480 */
    this->resize(800, 480);

    QPalette pal;

    /* 按钮 */
    for (int i = 0; i < 7; i++)
        pushButton[i] = new QPushButton();

    /* 播放模式复选框 */
    modeCheckBox = new QCheckBox();

    /* 标签 */
    for (int i = 0; i < 4; i++)
        label[i] = new QLabel();

    for (int i = 0; i < 3; i++) {
        /* 垂直容器 */
        vWidget[i] = new QWidget();
        vWidget[i]->setAutoFillBackground(true);
        /* 垂直布局 */
        vBoxLayout[i] = new QVBoxLayout();
    }

    for (int i = 0; i < 5; i++) {
        /* 水平容器 */
        hWidget[i] = new QWidget();
        hWidget[i]->setAutoFillBackground(true);
        /* 水平布局 */
        hBoxLayout[i] = new QHBoxLayout();
    }

    /* 播放进度条 */
    durationSlider = new QSlider(Qt::Horizontal);
    durationSlider->setMinimumSize(300, 15);
    durationSlider->setMaximumHeight(15);
    durationSlider->setObjectName("durationSlider");

    /* 音乐列表 */
    listWidget = new QListWidget();
    listWidget->setObjectName("listWidget");
    listWidget->resize(310, 265);
    listWidget->setVerticalScrollBarPolicy(
        Qt::ScrollBarAlwaysOff);
    listWidget->setHorizontalScrollBarPolicy(
        Qt::ScrollBarAlwaysOff);

    /* 列表遮罩 */
    listMask = new QWidget(listWidget);
    listMask->setMinimumSize(310, 50);
    listMask->setMinimumHeight(50);
    listMask->setObjectName("listMask");
    listMask->setGeometry(0,
                          listWidget->height() - 50,
                          310,
                          50);

    /* 设置对象名称 */
    pushButton[0]->setObjectName("btn_previous");
    pushButton[1]->setObjectName("btn_play");
    pushButton[2]->setObjectName("btn_next");
    pushButton[3]->setObjectName("btn_favorite");
    pushButton[4]->setObjectName("btn_menu");
    pushButton[5]->setObjectName("btn_volume");
    pushButton[6]->setObjectName("btn_back");

    /* 播放模式复选框对象名称 */
    modeCheckBox->setObjectName("mode_checkbox");

    /* 设置按钮属性 */
    pushButton[1]->setCheckable(true);
    pushButton[3]->setCheckable(true);

    /* 设置复选框初始状态 - false表示列表循环，true表示单曲循环 */
    modeCheckBox->setChecked(false);

    /* 主布局 - 增加返回按钮区域 */
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    /* 返回按钮布局 */
    pushButton[6]->setText("Back");
    pushButton[6]->setMinimumSize(60, 30);
    pushButton[6]->setMaximumSize(60, 30);
    hBoxLayout[4]->addWidget(pushButton[6]);
    hBoxLayout[4]->addStretch();
    hBoxLayout[4]->setContentsMargins(10, 10, 0, 0);
    hWidget[4]->setLayout(hBoxLayout[4]);
    hWidget[4]->setMaximumHeight(50);

    mainLayout->addWidget(hWidget[4]);
    mainLayout->addWidget(hWidget[0]);

    /* H0布局 */
    vWidget[0]->setMinimumSize(310, 430);
    vWidget[0]->setMaximumWidth(310);
    vWidget[1]->setMinimumSize(320, 430);
    QSpacerItem *hSpacer0 = new
        QSpacerItem(70, 430,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);

    QSpacerItem *hSpacer1 = new
        QSpacerItem(65, 430,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);

    QSpacerItem *hSpacer2 = new
        QSpacerItem(60, 430,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);

    hBoxLayout[0]->addSpacerItem(hSpacer0);
    hBoxLayout[0]->addWidget(vWidget[0]);
    hBoxLayout[0]->addSpacerItem(hSpacer1);
    hBoxLayout[0]->addWidget(vWidget[1]);
    hBoxLayout[0]->addSpacerItem(hSpacer2);
    hBoxLayout[0]->setContentsMargins(0, 0, 0, 0);

    hWidget[0]->setLayout(hBoxLayout[0]);

    /* V0布局 */
    listWidget->setMinimumSize(310, 265);
    hWidget[1]->setMinimumSize(310, 80);
    hWidget[1]->setMaximumHeight(80);
    label[0]->setMinimumSize(310, 95);
    label[0]->setMaximumHeight(95);
    QSpacerItem *vSpacer0 = new
        QSpacerItem(310, 10,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);
    QSpacerItem *vSpacer1 = new
        QSpacerItem(310, 30,
                    QSizePolicy::Minimum,
                    QSizePolicy::Minimum);
    vBoxLayout[0]->addWidget(label[0]);
    vBoxLayout[0]->addWidget(listWidget);
    vBoxLayout[0]->addSpacerItem(vSpacer0);
    vBoxLayout[0]->addWidget(hWidget[1]);
    vBoxLayout[0]->addSpacerItem(vSpacer1);
    vBoxLayout[0]->setContentsMargins(0, 0, 0, 0);

    vWidget[0]->setLayout(vBoxLayout[0]);

    /* H1布局 */
    for (int i = 0; i < 3; i++) {
        pushButton[i]->setMinimumSize(80, 80);
    }
    QSpacerItem *hSpacer3 = new
        QSpacerItem(40, 80,
                    QSizePolicy::Expanding,
                    QSizePolicy::Expanding);
    QSpacerItem *hSpacer4 = new
        QSpacerItem(40, 80,
                    QSizePolicy::Expanding,
                    QSizePolicy::Expanding);
    hBoxLayout[1]->addWidget(pushButton[0]);
    hBoxLayout[1]->addSpacerItem(hSpacer3);
    hBoxLayout[1]->addWidget(pushButton[1]);
    hBoxLayout[1]->addSpacerItem(hSpacer4);
    hBoxLayout[1]->addWidget(pushButton[2]);
    hBoxLayout[1]->setContentsMargins(0, 0, 0, 0);

    hWidget[1]->setLayout(hBoxLayout[1]);

    /* V1布局 */
    QSpacerItem *vSpacer2 = new
        QSpacerItem(320, 40,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);
    QSpacerItem *vSpacer3 = new
        QSpacerItem(320, 20,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);
    QSpacerItem *vSpacer4 = new
        QSpacerItem(320, 30,
                    QSizePolicy::Minimum,
                    QSizePolicy::Minimum);
    label[1]->setMinimumSize(320, 320);
    QImage Image;
    Image.load(":/images/musicplayer/cd.png");
    QPixmap pixmap = QPixmap::fromImage(Image);
    int with = 250;
    int height = 250;
    QPixmap fitpixmap =
        pixmap.scaled(with, height,
                      Qt::IgnoreAspectRatio,
                      Qt::SmoothTransformation);
    label[1]->setPixmap(fitpixmap);
    label[1]->setAlignment(Qt::AlignCenter);
    vWidget[2]->setMinimumSize(300, 80);
    vWidget[2]->setMaximumHeight(80);
    vBoxLayout[1]->addSpacerItem(vSpacer2);
    vBoxLayout[1]->addWidget(label[1]);
    vBoxLayout[1]->addSpacerItem(vSpacer3);
    vBoxLayout[1]->addWidget(durationSlider);
    vBoxLayout[1]->addWidget(vWidget[2]);
    vBoxLayout[1]->addSpacerItem(vSpacer4);
    vBoxLayout[1]->setContentsMargins(0, 0, 0, 0);

    vWidget[1]->setLayout(vBoxLayout[1]);

    /* V2布局 */
    QSpacerItem *vSpacer5 = new
        QSpacerItem(300, 10,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);
    hWidget[2]->setMinimumSize(320, 20);
    hWidget[3]->setMinimumSize(320, 60);
    vBoxLayout[2]->addWidget(hWidget[2]);
    vBoxLayout[2]->addSpacerItem(vSpacer5);
    vBoxLayout[2]->addWidget(hWidget[3]);
    vBoxLayout[2]->setContentsMargins(0, 0, 0, 0);

    vWidget[2]->setLayout(vBoxLayout[2]);

    /* H2布局 */
    QFont font;
    font.setPixelSize(10);

    /* 设置标签文本 */
    label[0]->setText("   Enjoy your music ！");
    label[2]->setText("00:00");
    label[3]->setText("00:00");
    label[2]->setSizePolicy(QSizePolicy::Expanding,
                            QSizePolicy::Expanding);
    label[3]->setSizePolicy(QSizePolicy::Expanding,
                            QSizePolicy::Expanding);
    label[3]->setAlignment(Qt::AlignRight);
    label[2]->setAlignment(Qt::AlignLeft);
    label[2]->setFont(font);
    label[3]->setFont(font);

    pal.setColor(QPalette::WindowText, Qt::white);
    label[0]->setPalette(pal);
    label[2]->setPalette(pal);
    label[3]->setPalette(pal);

    hBoxLayout[2]->addWidget(label[2]);
    hBoxLayout[2]->addWidget(label[3]);
    hBoxLayout[2]->setContentsMargins(0, 0, 0, 0);
    hWidget[2]->setLayout(hBoxLayout[2]);

    /* H3布局 */
    QSpacerItem *hSpacer5 = new
        QSpacerItem(0, 60,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);
    QSpacerItem *hSpacer6 = new
        QSpacerItem(80, 60,
                    QSizePolicy::Maximum,
                    QSizePolicy::Maximum);
    QSpacerItem *hSpacer7 = new
        QSpacerItem(80, 60,
                    QSizePolicy::Maximum,
                    QSizePolicy::Maximum);
    QSpacerItem *hSpacer8 = new
        QSpacerItem(80, 60,
                    QSizePolicy::Maximum,
                    QSizePolicy::Maximum);
    QSpacerItem *hSpacer9 = new
        QSpacerItem(0, 60,
                    QSizePolicy::Minimum,
                    QSizePolicy::Maximum);

    for (int i = 3; i < 6; i++) {
        pushButton[i]->setMinimumSize(25, 25);
        pushButton[i]->setMaximumSize(25, 25);
    }

    /* 设置复选框大小 */
    modeCheckBox->setMinimumSize(25, 25);
    modeCheckBox->setMaximumSize(25, 25);

    hBoxLayout[3]->addSpacerItem(hSpacer5);
    hBoxLayout[3]->addWidget(pushButton[3]);
    hBoxLayout[3]->addSpacerItem(hSpacer6);
    hBoxLayout[3]->addWidget(modeCheckBox);
    hBoxLayout[3]->addSpacerItem(hSpacer7);
    hBoxLayout[3]->addWidget(pushButton[4]);
    hBoxLayout[3]->addSpacerItem(hSpacer8);
    hBoxLayout[3]->addWidget(pushButton[5]);
    hBoxLayout[3]->addSpacerItem(hSpacer9);
    hBoxLayout[3]->setContentsMargins(0, 0, 0, 0);
    hBoxLayout[3]->setAlignment(Qt::AlignHCenter);

    hWidget[3]->setLayout(hBoxLayout[3]);
    /* 指定文件 */
    QFile file(":/musicplayer.qss");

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

void MusicPlayer::initVolumeControl()
{
    /* 创建音量控制组件 */
    volumeWidget = new QWidget(this);
    volumeLayout = new QVBoxLayout(volumeWidget);  // 改为垂直布局
    volumeSlider = new QSlider(Qt::Vertical);      // 改为垂直滑块
    volumeLabel = new QLabel();

    /* 设置音量滑块属性 */
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(50);  // 默认音量50%
    volumeSlider->setMinimumSize(20, 150);  // 调整为垂直滑块尺寸
    volumeSlider->setMaximumSize(20, 150);
    volumeSlider->setObjectName("volumeSlider");

    /* 设置音量标签 */
    volumeLabel->setText("50");
    volumeLabel->setMinimumHeight(20);
    volumeLabel->setAlignment(Qt::AlignCenter);
    volumeLabel->setObjectName("volumeLabel");

    /* 设置音量控制容器属性 */
    volumeWidget->setObjectName("volumeWidget");
    volumeWidget->setFixedSize(40, 190);  // 调整容器尺寸
    volumeWidget->setStyleSheet("background-color: rgba(37, 36, 42, 200); border-radius: 5px;");

    /* 布局设置 - 垂直排列：标签在上，滑块在下 */
    volumeLayout->addWidget(volumeLabel);
    volumeLayout->addWidget(volumeSlider);
    volumeLayout->setContentsMargins(10, 10, 10, 10);
    volumeLayout->setSpacing(5);
    volumeWidget->setLayout(volumeLayout);

    /* 初始位置设置（在最右边，垂直居中，初始隐藏） */
    int rightMargin = 20;  // 距离右边界的距离
    int centerY = (this->height() - volumeWidget->height()) / 2;
    volumeWidget->move(this->width() - volumeWidget->width() - rightMargin, centerY);
    volumeWidget->hide();

    /* 创建动画 */
    volumeAnimation = new QPropertyAnimation(volumeWidget, "geometry");
    volumeAnimation->setDuration(300);  // 动画时长300ms

    /* 设置初始音量 */
    musicPlayer->setVolume(50);
}

MusicPlayer::~MusicPlayer()
{
}

void MusicPlayer::btn_play_clicked()
{
    int state = musicPlayer->state();

    switch (state) {
    case QMediaPlayer::StoppedState:
        /* 媒体播放 */
        musicPlayer->play();
        break;

    case QMediaPlayer::PlayingState:
        /* 媒体暂停 */
        musicPlayer->pause();
        break;

    case QMediaPlayer::PausedState:
        musicPlayer->play();
        break;
    }
}

void MusicPlayer::btn_next_clicked()
{
    musicPlayer->stop();
    int count = mediaPlaylist->mediaCount();
    if (0 == count)
        return;

    /* 列表下一个 */
    mediaPlaylist->next();
    musicPlayer->play();
}

void MusicPlayer::btn_previous_clicked()
{
    musicPlayer->stop();
    int count = mediaPlaylist->mediaCount();
    if (0 == count)
        return;

    /* 列表上一个 */
    mediaPlaylist->previous();
    musicPlayer->play();
}

void MusicPlayer::btn_back_clicked()
{
    /* 发射返回主界面的信号 */
    emit backToMain();
}

void MusicPlayer::btn_volume_clicked()
{
    int rightMargin = 20;
    int centerY = (this->height() - volumeWidget->height()) / 2;
    int hiddenX = this->width();  // 完全隐藏在右边界外
    int visibleX = this->width() - volumeWidget->width() - rightMargin;  // 显示位置

    if (volumeVisible) {
        /* 隐藏音量控制 - 滑出到右边界外 */
        volumeAnimation->setStartValue(QRect(visibleX, centerY, 40, 190));
        volumeAnimation->setEndValue(QRect(hiddenX, centerY, 40, 190));
        connect(volumeAnimation, &QPropertyAnimation::finished, [this]() {
            volumeWidget->hide();
            disconnect(volumeAnimation, &QPropertyAnimation::finished, nullptr, nullptr);
        });
        volumeAnimation->start();
        volumeVisible = false;
        qDebug() << "隐藏音量控制";
    } else {
        /* 显示音量控制 - 从右边界外滑入 */
        volumeWidget->show();
        volumeAnimation->setStartValue(QRect(hiddenX, centerY, 40, 190));
        volumeAnimation->setEndValue(QRect(visibleX, centerY, 40, 190));
        volumeAnimation->start();
        volumeVisible = true;
        qDebug() << "显示音量控制";
    }
}

void MusicPlayer::volumeSliderChanged(int value)
{
    /* 更新音量标签 */
    volumeLabel->setText(QString("%1").arg(value));

    /* 设置播放器音量 */
    musicPlayer->setVolume(value);

    qDebug() << "音量设置为：" << value << "%";
}

void MusicPlayer::volumeSliderReleased()
{
    /* 音量滑块释放时的处理（如果需要） */
    qDebug() << "音量调节完成，当前音量：" << volumeSlider->value() << "%";
}

void MusicPlayer::modeCheckBox_toggled(bool checked)
{
    if (checked) {
        /* 设置为单曲循环模式 */
        mediaPlaylist->setPlaybackMode(QMediaPlaylist::CurrentItemInLoop);
        qDebug() << "播放模式切换为：单曲循环";
    } else {
        /* 设置为列表循环模式 */
        mediaPlaylist->setPlaybackMode(QMediaPlaylist::Loop);
        qDebug() << "播放模式切换为：列表循环";
    }
}

void MusicPlayer::mediaPlayerStateChanged(
    QMediaPlayer::State
        state)
{
    switch (state) {
    case QMediaPlayer::StoppedState:
        pushButton[1]->setChecked(false);
        break;

    case QMediaPlayer::PlayingState:
        pushButton[1]->setChecked(true);
        break;

    case QMediaPlayer::PausedState:
        pushButton[1]->setChecked(false);
        break;
    }
}

void MusicPlayer::listWidgetCliked(QListWidgetItem *item)
{
    musicPlayer->stop();
    mediaPlaylist->setCurrentIndex(listWidget->row(item));
    musicPlayer->play();
}

void MusicPlayer::mediaPlaylistCurrentIndexChanged(
    int index)
{
    if (-1 == index)
        return;

    /* 设置列表正在播放的项 */
    listWidget->setCurrentRow(index);
}

void MusicPlayer::musicPlayerDurationChanged(
    qint64 duration)
{
    durationSlider->setRange(0, duration / 1000);
    int second  = duration / 1000;
    int minute = second / 60;
    second %= 60;

    QString mediaDuration;
    mediaDuration.clear();

    if (minute >= 10)
        mediaDuration = QString::number(minute, 10);
    else
        mediaDuration = "0" + QString::number(minute, 10);

    if (second >= 10)
        mediaDuration = mediaDuration
                        + ":" + QString::number(second, 10);
    else
        mediaDuration = mediaDuration
                        + ":0" + QString::number(second, 10);

    /* 显示媒体总长度时间 */
    label[3]->setText(mediaDuration);
}

void MusicPlayer::mediaPlayerPositionChanged(
    qint64 position)
{
    if (!durationSlider->isSliderDown())
        durationSlider->setValue(position/1000);

    int second  = position / 1000;
    int minute = second / 60;
    second %= 60;

    QString mediaPosition;
    mediaPosition.clear();

    if (minute >= 10)
        mediaPosition = QString::number(minute, 10);
    else
        mediaPosition = "0" + QString::number(minute, 10);

    if (second >= 10)
        mediaPosition = mediaPosition
                        + ":" + QString::number(second, 10);
    else
        mediaPosition = mediaPosition
                        + ":0" + QString::number(second, 10);

    /* 显示现在播放的时间 */
    label[2]->setText(mediaPosition);
}

void MusicPlayer::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    listMask->setGeometry(0,
                          listWidget->height() - 50,
                          310,
                          50);

    /* 窗口大小改变时，重新调整音量控制位置 */
    if (volumeWidget) {
        int rightMargin = 20;
        int centerY = (this->height() - volumeWidget->height()) / 2;

        if (volumeVisible) {
            // 如果当前显示，重新定位到新的位置
            int visibleX = this->width() - volumeWidget->width() - rightMargin;
            volumeWidget->move(visibleX, centerY);
        }
    }
}

void MusicPlayer::durationSliderReleased()
{
    /* 设置媒体播放的位置 */
    musicPlayer->setPosition(durationSlider->value() * 1000);
}

void MusicPlayer::scanSongs()
{
    QDir dir(QCoreApplication::applicationDirPath()
             + "/Music");
    QDir dirbsolutePath(dir.absolutePath());
    /* 如果目录存在 */
    if (dirbsolutePath.exists()) {
        /* 定义过滤器 */
        QStringList filter;
        /* 包含所有.mp3后缀的文件 */
        filter << "*.mp3";
        /* 获取该目录下的所有文件 */
        QFileInfoList files =
            dirbsolutePath.entryInfoList(filter, QDir::Files);
        /* 遍历 */
        for (int i = 0; i < files.count(); i++) {
            MediaObjectInfo info;
            /* 使用utf-8编码 */
            QString fileName = QString::fromUtf8(files.at(i)
                                                     .fileName()
                                                     .replace(".mp3", "")
                                                     .toUtf8()
                                                     .data());
            info.fileName = fileName + "\n"
                            + fileName.split("-").at(1);
            info.filePath = QString::fromUtf8(files.at(i)
                                                  .filePath()
                                                  .toUtf8()
                                                  .data());
            /* 媒体列表添加歌曲 */
            if (mediaPlaylist->addMedia(
                    QUrl::fromLocalFile(info.filePath))) {
                /* 添加到容器数组里储存 */
                mediaObjectInfo.append(info);
                /* 添加歌曲名字至列表 */
                listWidget->addItem(info.fileName);
            } else {
                qDebug()<<
                    mediaPlaylist->errorString()
                        .toUtf8().data()
                         << endl;
                qDebug()<< "  Error number:"
                         << mediaPlaylist->error()
                         << endl;
            }
        }
    }
}

void MusicPlayer::mediaPlayerInit()
{
    musicPlayer = new QMediaPlayer(this);
    mediaPlaylist = new QMediaPlaylist(this);
    /* 确保列表是空的 */
    mediaPlaylist->clear();
    /* 设置音乐播放器的列表为mediaPlaylist */
    musicPlayer->setPlaylist(mediaPlaylist);
    /* 设置播放模式，Loop是列循环 */
    mediaPlaylist->setPlaybackMode(QMediaPlaylist::Loop);
}
