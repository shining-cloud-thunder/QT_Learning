#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QLayout>
#include <QComboBox>
#include <QSerialPortInfo>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    // .ui 里布局挂在固定几何的 verticalLayoutWidget_3 外壳上，不随窗口伸缩
    // 把布局改挂到 centralwidget，子控件会自动跟随改父，布局即铺满并随窗口弹性变化
    ui->centralwidget->setLayout(ui->verticalLayout_3);
    // 嵌套布局在生成代码里没有 setContentsMargins，运行时按默认 9px 逐层叠加，
    // 而 Designer 编辑视图按 0 绘制，所以编辑时看不出、运行才暴露
    const auto layouts = ui->centralwidget->findChildren<QLayout *>();
    for (QLayout *l : layouts)
        l->setContentsMargins(0, 0, 0, 0);
    // 最外层保留一圈 9px，避免贴窗口边缘
    ui->verticalLayout_3->setContentsMargins(9, 9, 9, 9);

    // 串口端口：枚举系统当前可用串口，下拉项显示"端口名 - 设备描述"，userData 存纯端口名
    auto refreshSerialPorts = [this]() {
        const QString current = ui->comboBox->currentData().toString();
        ui->comboBox->clear();
        for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
            const QString text = info.description().isEmpty()
                                     ? info.portName()
                                     : info.portName() + " - " + info.description();
            ui->comboBox->addItem(text, info.portName());
        }
        if (ui->comboBox->count() == 0) {
            ui->comboBox->addItem("未检测到串口");
        } else {
            // 尽量保留刷新前的选择；设备已拔出时 findData 返回 -1，就留在第一项
            const int idx = ui->comboBox->findData(current);
            if (idx >= 0)
                ui->comboBox->setCurrentIndex(idx);
        }
    };
    refreshSerialPorts();
    // 每次选择后延迟重新扫描，插拔设备后不用重启程序
    // 用 singleShot 延后，避免在 activated 信号里直接清空正在使用的模型
    connect(ui->comboBox, &QComboBox::activated, this, [this, refreshSerialPorts]() {
        QTimer::singleShot(0, this, refreshSerialPorts);
    });

    // 波特率
    ui->comboBox_2->addItems({"9600", "19200", "38400", "57600",
                              "115200", "230400", "460800", "921600"});
    // 数据位
    ui->comboBox_3->addItems({"5", "6", "7", "8"});
    // 停止位
    ui->comboBox_4->addItems({"1", "1.5", "2"});
    // 校验方式
    ui->comboBox_5->addItems({"无", "奇校验", "偶校验", "标记校验", "空格校验"});

    // 常用默认值
    ui->comboBox_2->setCurrentText("115200");
    ui->comboBox_3->setCurrentText("8");
    ui->comboBox_4->setCurrentText("1");
    ui->comboBox_5->setCurrentText("无");

}

MainWindow::~MainWindow()
{
    delete ui;
}
