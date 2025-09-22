#ifndef ARCGRAPH_H
#define ARCGRAPH_H

#include <QWidget>
#include <QPainter>
#include <QPaintEvent>

/* 蓝色科技感弧形视图 */
class ArcGraph : public QWidget
{
    Q_OBJECT

public:
    ArcGraph(QWidget *parent = nullptr);
    ~ArcGraph();

    void setstartAngle(int);
    void setangleLength(int);
    void setWarning(bool warning);  // 新增警告状态设置方法

private:
    void paintEvent(QPaintEvent *event);
    int startAngle;
    int angleLength;
    bool isWarning;  // 新增警告状态标志
};
#endif // ARCGRAPH_H
