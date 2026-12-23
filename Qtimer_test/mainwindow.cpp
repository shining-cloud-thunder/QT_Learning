#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <qtimer.h>
#include <QString>
#include <QDateTime>
#include <QLCDNumber>
#include <QGuiApplication>
#include <QScreen>
#include <QRandomGenerator>
#include <QPushButton>
#include <QImageReader>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    // .ui 里写的是 QMainWindow{...}，但样式设在 verticalFrame(QFrame) 上，选择器匹配不到，图片不显示
    // 改成作用在 QFrame 自身，并加 0 0 0 0 stretch stretch 让图片拉伸铺满
    ui->verticalFrame->setStyleSheet(
        "QFrame#verticalFrame{border-image:url(:/new/prefix1/111.jpeg) 0 0 0 0 stretch stretch;}");
    connect(ui->pushButton_2, &QPushButton::clicked, this, &MainWindow::onPushButton_2Clicked);
    connect(ui->pushButton, &QPushButton::clicked, this, &MainWindow::onPushButtonClicked);
// 2.定时器配合LcdNumber组件做一个简易的电子时钟
// 3.定时器配合随机数，让你的主窗口随机在电脑屏幕移动

    // LCD 默认只有 5 位数码管，显示 "yyyy-MM-dd HH:mm:ss" 需要 19 位，否则会被截断
    ui->lcdNumber->setDigitCount(19);
    // 放大并重新摆放 LCD，高度太小时数码管会被压扁看不清
    ui->lcdNumber->setGeometry(170, 200, 460, 120);
    // Flat 风格不占额外边框空间，数字显示更饱满
    ui->lcdNumber->setSegmentStyle(QLCDNumber::Flat);

    // 定时器提成成员变量，两个按钮槽函数里才能 start()/stop()
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::on_timer_timeout);
    timer->setInterval(1000);  // 只设周期，由按钮控制启停
    // 先刷新一次，避免启动瞬间 LCD 空屏
    on_timer_timeout();

    // 随机移动窗口：定时器 + 随机数
    QTimer *moveTimer = new QTimer(this);
    connect(moveTimer, &QTimer::timeout, this, [this]() {
        // availableGeometry() 会排除任务栏，避免窗口跑到任务栏下面
        QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
        // 可移动范围 = 屏幕尺寸 - 窗口尺寸，保证窗口整体留在屏幕内
        int maxX = screen.width() - width();
        int maxY = screen.height() - height();
        // bounded(n) 要求 n > 0，窗口比屏幕大时直接返回
        if (maxX <= 0 || maxY <= 0)
            return;
        // 加上 screen 的原点偏移，兼容多显示器时主屏不在 (0,0) 的情况
        int x = screen.x() + QRandomGenerator::global()->bounded(maxX);
        int y = screen.y() + QRandomGenerator::global()->bounded(maxY);
        move(x, y);
    });
    moveTimer->start(200000000);
    qDebug() << QImageReader::supportedImageFormats();
}


// 槽函数：时间一到就被定时器的 timeout 信号调用
void MainWindow::on_timer_timeout()
{
    // QTime 只有时分秒，没有年月日，所以用 QDateTime 才能拼出完整日期
    // 格式符大小写敏感：yyyy 四位年 / MM 月 / dd 日 / HH 24小时制 / mm 分 / ss 秒
    ui->lcdNumber->display(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
}



MainWindow::~MainWindow()
{
    delete ui;
}

// 启动时钟：开始之后每秒刷新一次，重复点击不会叠加（isActive 判断）
void MainWindow::onPushButtonClicked()
{
    if (!timer->isActive())
        timer->start();
}


// 暂停时钟：停止定时器，LCD 保留停下的那一秒不再变化
void MainWindow::onPushButton_2Clicked()
{
    timer->stop();
}

