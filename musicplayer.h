#ifndef MUSICPLAYER_H
#define MUSICPLAYER_H

#include <QWidget>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPushButton>
#include <QCheckBox>
#include <QSlider>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QListWidget>
#include <QLabel>
#include <QSpacerItem>
#include <QDebug>
#include <QResizeEvent>
#include <QPropertyAnimation>

/* 媒体信息结构体 */
struct MediaObjectInfo {
    /* 用于保存歌曲文件名 */
    QString fileName;
    /* 用于保存歌曲文件路径 */
    QString filePath;
};

class MusicPlayer : public QWidget
{
    Q_OBJECT

public:
    explicit MusicPlayer(QWidget *parent = nullptr);
    ~MusicPlayer();

signals:
    void backToMain();  // 返回主界面的信号

private:
    /* 媒体播放器，用于播放音乐 */
    QMediaPlayer *musicPlayer;

    /* 媒体列表 */
    QMediaPlaylist *mediaPlaylist;

    /* 音乐列表 */
    QListWidget *listWidget;

    /* 播放进度条 */
    QSlider *durationSlider;

    /* 音量控制条 */
    QSlider *volumeSlider;

    /* 音量控制容器 */
    QWidget *volumeWidget;

    /* 音量控制布局 */
    QVBoxLayout *volumeLayout;  // 改为垂直布局

    /* 音量标签 */
    QLabel *volumeLabel;

    /* 音量控制动画 */
    QPropertyAnimation *volumeAnimation;

    /* 音量控制是否显示 */
    bool volumeVisible;

    /* 音乐播放器按钮 */
    QPushButton *pushButton[7];

    /* 播放模式复选框 */
    QCheckBox *modeCheckBox;

    /* 垂直布局 */
    QVBoxLayout *vBoxLayout[3];

    /* 水平布局 */
    QHBoxLayout *hBoxLayout[5];

    /* 垂直容器 */
    QWidget *vWidget[3];

    /* 水平容器 */
    QWidget *hWidget[5];

    /* 标签文本 */
    QLabel *label[4];

    /* 用于遮罩 */
    QWidget *listMask;

    /* 音乐布局函数 */
    void musicLayout();

    /* 主窗体大小重设大小函数重写 */
    void resizeEvent(QResizeEvent *event) override;

    /* 媒体信息存储 */
    QVector<MediaObjectInfo> mediaObjectInfo;

    /* 扫描歌曲 */
    void scanSongs();

    /* 媒体播放器类初始化 */
    void mediaPlayerInit();

    /* 初始化音量控制 */
    void initVolumeControl();

private slots:
    /* 播放按钮点击 */
    void btn_play_clicked();

    /* 下一曲按钮点击*/
    void btn_next_clicked();

    /* 上一曲按钮点击 */
    void btn_previous_clicked();

    /* 返回按钮点击 */
    void btn_back_clicked();

    /* 音量按钮点击 */
    void btn_volume_clicked();

    /* 播放模式复选框状态改变 */
    void modeCheckBox_toggled(bool checked);

    /* 媒体状态改变 */
    void mediaPlayerStateChanged(QMediaPlayer::State);

    /* 列表单击 */
    void listWidgetCliked(QListWidgetItem*);

    /* 媒体列表项改变 */
    void mediaPlaylistCurrentIndexChanged(int);

    /* 媒体总长度改变 */
    void musicPlayerDurationChanged(qint64);

    /* 媒体播放位置改变 */
    void mediaPlayerPositionChanged(qint64);

    /* 播放进度条松开 */
    void durationSliderReleased();

    /* 音量滑块值改变 */
    void volumeSliderChanged(int value);

    /* 音量滑块松开 */
    void volumeSliderReleased();
};

#endif // MUSICPLAYER_H
