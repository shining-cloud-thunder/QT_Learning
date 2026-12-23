#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QUrl>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QTcpServer;
class QTcpSocket;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // ---- 服务端/套接字相关 ----
    void onNewConnection();          // 有客户端接入
    void onReadyRead();              // 某个客户端发来数据（用 sender() 区分是哪个）
    void onClientDisconnected();     // 某个客户端断开

    // ---- 界面交互 ----
    void onSendClicked();            // 点“发送数据”按钮
    void onClientSelected(const QUrl &url);   // 点击左侧列表里的客户端条目

private:
    void refreshClientList();        // 重建左侧客户端列表
    void appendLog(const QString &text);      // 往接收区追加一行记录

    Ui::MainWindow *ui;
    QTcpServer *m_server = nullptr;         // 监听端口的服务端对象
    QList<QTcpSocket *> m_clients;          // 当前所有已连接的客户端
    QTcpSocket *m_current = nullptr;        // 当前选中的客户端（发送目标）
};
#endif // MAINWINDOW_H
