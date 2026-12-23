#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QHostAddress>
#include <QAbstractSocket>
#include <QVBoxLayout>

// 把“客户端地址:端口”格式化成好读的文本
// 双栈监听（QHostAddress::Any）时，连进来的 IPv4 客户端会被表示成 IPv4-mapped IPv6 地址
// ::ffff:127.0.0.1，这里用 toIPv4Address 把它还原成 127.0.0.1
static QString peerText(QTcpSocket *client)
{
    QHostAddress addr = client->peerAddress();
    bool isV4 = false;
    const quint32 v4 = addr.toIPv4Address(&isV4);
    if (isV4)
        addr = QHostAddress(v4);   // ::ffff:127.0.0.1 -> 127.0.0.1
    return QString("%1:%2").arg(addr.toString()).arg(client->peerPort());
}

// ========== 整体流程 ==========
// QTcpServer 负责监听端口并接受连接，每来一个客户端就产出一个 QTcpSocket。
// 每个 QTcpSocket 都是独立的“数据通道”：
//   readyRead  -> 该客户端发来了数据
//   disconnected -> 该客户端断开了
// 界面上：左侧 textBrowser = 已连接客户端列表；右上 plainTextEdit + pushButton = 发送区；
// 右下 textBrowser_2 = 收发记录（接收区）。

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // ========== 跟随窗口缩放的动态布局 ==========
    // .ui 里 centralwidget 没有布局，里面的 widget 又是固定 geometry(80,50,421,271)，
    // 所以拉伸窗口时界面纹丝不动。这里用代码把 widget 装进 centralwidget 的布局，
    // 再用 setStretch 分配各区域所占比例，窗口一变 Qt 就按比例重新分配尺寸。
    if (!ui->centralwidget->layout()) {
        auto *rootLayout = new QVBoxLayout(ui->centralwidget);
        rootLayout->setContentsMargins(12, 12, 12, 12);   // 四周留白
        rootLayout->addWidget(ui->widget);
    }
    // 让 widget 在布局里随窗口一起变大变小
    ui->widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 纵向：标题行(0) 保持自身高度，内容区(1) 吃掉全部剩余高度
    ui->verticalLayout_3->setStretch(0, 0);
    ui->verticalLayout_3->setStretch(1, 1);

    // 横向：左栏(0) 与 右栏(1) 按 1:1 平分宽度（想改成 3:2 就写 setStretch(0,3)/setStretch(1,2)）
    ui->horizontalLayout_5->setStretch(0, 1);
    ui->horizontalLayout_5->setStretch(1, 1);

    // 左栏内部：标题行(0) 固定，客户端列表(1) 拉伸
    ui->verticalLayout->setStretch(0, 0);
    ui->verticalLayout->setStretch(1, 1);

    // 右栏内部：标签/按钮行保持高度，发送框(1) 与接收区(4) 按 1:1 分高度
    ui->verticalLayout_2->setStretch(0, 0);   // “发送区：”
    ui->verticalLayout_2->setStretch(1, 1);   // plainTextEdit
    ui->verticalLayout_2->setStretch(2, 0);   // 发送按钮行
    ui->verticalLayout_2->setStretch(3, 0);   // “接收区：”
    ui->verticalLayout_2->setStretch(4, 1);   // textBrowser_2

    // 这行标题文字较长，会撑住窗口的最小宽度，允许换行后窗口才能继续缩窄
    ui->label_2->setWordWrap(true);

    // 客户端列表里的条目做成链接，点击即可选中对应客户端。
    // setOpenLinks(false) 表示“别自己去打开链接”，把点击交给 anchorClicked 信号处理，
    // 这样我们只是借用链接的文字外观和点击事件，并不会真的跳转网页。
    ui->textBrowser->setOpenLinks(false);
    connect(ui->textBrowser, &QTextBrowser::anchorClicked,
            this, &MainWindow::onClientSelected);

    // “发送数据”按钮 -> onSendClicked
    connect(ui->pushButton, &QPushButton::clicked,
            this, &MainWindow::onSendClicked);

    // 启动服务端：newConnection 信号表示有客户端发起 TCP 连接请求
    // 传 this 作为父对象，Qt 会在 MainWindow 析构时顺带释放 m_server
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);

    // 这里没有单独的 bind，因为 Qt 把 socket()+bind()+listen() 合并进了 listen()：
    //   第一个参数是绑定的地址（bind 的 ip），第二个参数是端口（bind 的 port）。
    // QHostAddress::Any 表示绑定本机所有网卡（回环 + 局域网 IP 都能连）；端口 9000。
    // 想只绑某个网卡就写 QHostAddress("192.168.64.16")，端口传 0 则由系统随机分配。
    // listen 失败一般是端口被占用、地址不属于本机或权限不足，把原因显示在状态栏
    if (m_server->listen(QHostAddress::Any, 9000)) {
        statusBar()->showMessage(QString("服务器已启动，监听端口 %1").arg(m_server->serverPort()));
    } else {
        statusBar()->showMessage(QString("监听失败：%1").arg(m_server->errorString()));
    }

    // 一进来列表是空的，先画出“暂无客户端连接”
    refreshClientList();
}

MainWindow::~MainWindow()
{
    // ui 是 new 出来的，需要手动 delete；m_server 和各 socket 有父对象，Qt 自动回收
    delete ui;
}

// 有新客户端接入
void MainWindow::onNewConnection()
{
    // 一次信号可能对应多个排队中的连接，所以用 while 全部取出
    while (m_server->hasPendingConnections()) {
        // 取出一个已完成三次握手的连接，得到一个可读写的 QTcpSocket
        QTcpSocket *client = m_server->nextPendingConnection();

        // 这个 socket 之后会自己发信号，用 sender() 就能区分是哪个客户端
        connect(client, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
        connect(client, &QTcpSocket::disconnected, this, &MainWindow::onClientDisconnected);

        // 记录到列表中，供左侧界面显示
        m_clients.append(client);
        appendLog(QString("客户端 %1 已连接").arg(peerText(client)));

        // 第一个连上的客户端自动选中，省去用户再点一下
        if (!m_current)
            m_current = client;

        refreshClientList();
    }
}

// 收到客户端数据（哪个客户端发的，由 sender() 判断）
void MainWindow::onReadyRead()
{
    // readyRead 是多个 socket 共用的槽，sender() 返回发出信号的那个对象
    QTcpSocket *client = qobject_cast<QTcpSocket *>(sender());
    if (!client)
        return;

    // TCP 是字节流，没有“消息边界”，一次 readyRead 可能只收到半个包，
    // 这里用最简单的做法：收到多少就显示多少
    const QString data = QString::fromUtf8(client->readAll());
    appendLog(QString("[收] %1：%2").arg(peerText(client), data));
}

// 客户端断开
void MainWindow::onClientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket *>(sender());
    if (!client)
        return;

    appendLog(QString("客户端 %1 已断开").arg(peerText(client)));

    // 从列表里摘掉；若断开的正是当前选中的，则自动切到剩下的第一个
    m_clients.removeAll(client);
    if (m_current == client)
        m_current = m_clients.isEmpty() ? nullptr : m_clients.first();

    // 断开时不能在它的信号处理里立刻 delete（栈还在用），用 deleteLater 延后释放
    client->deleteLater();
    refreshClientList();
}

// 点击“发送数据”：把输入框内容发给当前选中的客户端
void MainWindow::onSendClicked()
{
    if (!m_current) {
        statusBar()->showMessage("当前没有已连接的客户端");
        return;
    }

    const QString text = ui->plainTextEdit->toPlainText();
    if (text.isEmpty())
        return;

    // write 只是把数据放进发送缓冲区，flush 立刻推出去（避免等缓冲区攒满才发）
    m_current->write(text.toUtf8());
    m_current->flush();

    appendLog(QString("[发] 给 %1：%2").arg(peerText(m_current), text));
    ui->plainTextEdit->clear();   // 发完清空，方便继续输入
}

// 在左侧列表中点击某个客户端：链接的 href 存的就是它在 m_clients 里的下标
void MainWindow::onClientSelected(const QUrl &url)
{
    // toString() 取 href，再转成整数下标
    bool ok = false;
    const int index = url.toString().toInt(&ok);
    if (!ok || index < 0 || index >= m_clients.size())
        return;

    m_current = m_clients.at(index);
    refreshClientList();   // 重新渲染，让选中的那条加粗
    statusBar()->showMessage(QString("当前客户端：%1").arg(peerText(m_current)));
}

// 按 m_clients 的内容重建左侧列表（选中的加粗显示）
void MainWindow::refreshClientList()
{
    // 每次增删客户端都整体重建 HTML，保证下标和 m_clients 一一对应
    QString html;
    for (int i = 0; i < m_clients.size(); ++i) {
        QTcpSocket *client = m_clients.at(i);
        const QString name = peerText(client);
        // 当前选中的客户端用粗体区分
        const QString style = (client == m_current)
                                  ? "font-weight:bold;"
                                  : "";
        // href 用下标做标识，点击后由 onClientSelected 解析
        html += QString("<p style='%1'><a href='%2'>%3</a></p>")
                    .arg(style, QString::number(i), name);
    }

    if (html.isEmpty())
        html = "<p style='color:gray;'>暂无客户端连接</p>";

    ui->textBrowser->setHtml(html);
}

// 往右侧接收区追加一行记录
void MainWindow::appendLog(const QString &text)
{
    ui->textBrowser_2->append(text);
}
