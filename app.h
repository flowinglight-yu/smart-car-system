#ifndef APP_H
#define APP_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QDateTime>
#include <QResizeEvent>
#include "musicplayer.h"
#include "videoplayer.h"
#include "reversecamera.h"
#include "guard.h"  // 添加Guard头文件

class App : public QWidget
{
    Q_OBJECT

public:
    App(QWidget *parent = nullptr);
    ~App();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateTime();
    void openMusicPlayer();
    void openVideoPlayer();
    void openReverseCamera();
    void openGuard();  // 添加打开Guard的槽函数
    void showMain();

    // 专门处理倒车影像返回的槽函数
    void onReverseCameraBack();

private:
    // 主界面部件
    QWidget *mainWidget;
    QWidget *topWidget;
    QWidget *middleWidget;
    QWidget *bottomWidget;

    // 布局
    QVBoxLayout *mainVLayout;
    QHBoxLayout *topHLayout;
    QHBoxLayout *middleHLayout;
    QHBoxLayout *bottomHLayout;

    // 时间显示相关
    QLabel *timeLabel;
    QTimer *timer;

    // 按钮
    QPushButton *mid_pushButton[3];
    QPushButton *bottom_pushButton[3];

    // 播放器实例 -指针，支持懒加载
    MusicPlayer *musicPlayer;
    VideoPlayer *videoPlayer;
    ReverseCamera *reverseCamera;
    Guard *guard;  // 添加Guard实例

    // 倒车影像专用销毁函数
    void destroyReverseCamera();
};

#endif // APP_H
