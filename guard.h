#ifndef GUARD_H
#define GUARD_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QFile>
#include <QDebug>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <QStyle>
#include <QApplication>
#include <QResizeEvent>

class Guard : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString motion READ getMotion WRITE setMotion)

public:
    explicit Guard(QWidget *parent = nullptr);
    ~Guard();

    // 属性访问器，用于QSS样式切换
    QString getMotion() const { return motionProperty; }
    void setMotion(const QString &motion) { motionProperty = motion; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onStartGuardClicked();
    void onStopGuardClicked();
    void onBackClicked();
    void readSensorData();

signals:
    void backToMain();

private:
    // UI组件
    QWidget *mainWidget;
    QVBoxLayout *mainVLayout;
    QHBoxLayout *buttonLayout;
    QPushButton *startButton;
    QPushButton *stopButton;
    QPushButton *backButton;
    QLabel *statusLabel;
    QLabel *titleLabel;

    // 传感器相关
    QTimer *sensorTimer;
    int sensorFd;
    bool isGuarding;

    // 样式相关
    QString motionProperty;

    // 私有方法
    void setupUI();
    void setupSensor();
    void closeSensor();
    void updateUI(bool motionDetected);
    void loadStyleSheet();
};

#endif // GUARD_H
