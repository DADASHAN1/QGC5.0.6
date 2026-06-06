#include "ManualControlArbiter.h"
#include <QDebug>

ManualControlArbiter::ManualControlArbiter(quint16 port, QObject *parent)
    : QObject(parent), _isExternalActive(false)
{
    _udpSocket.bind(QHostAddress::AnyIPv4, port);
    connect(&_udpSocket, &QUdpSocket::readyRead, this, &ManualControlArbiter::_readPendingDatagrams);
    _lastUpdateTimer.start();
    qDebug() << "ManualControlArbiter listening on port:" << port;
}

QVector4D ManualControlArbiter::arbitrate(const QVector4D &joystickValues)
{

    qDebug()<<"进入函数ManualControlArbiter->arbitrate(),其位于ManualControlArbiter.cpp16";

    // 定义中立位的阈值（轴绝对值小于此值视为无操作）
    const float deadZone = 0.05f;  // 5% 的死区

            // 记录调用前的激活状态，用于后续判断是否发生变化
    bool wasActive = _isExternalActive;

            // 检查手柄是否有操作：任意轴的绝对值超过阈值
    bool joystickActive =
        qAbs(joystickValues.x()) > deadZone ||
        qAbs(joystickValues.y()) > deadZone ||
        qAbs(joystickValues.z()) > 0.5f+deadZone ||
        qAbs(joystickValues.z()) < 0.5f-deadZone ||
        qAbs(joystickValues.w()) > deadZone;

            // 检查外部数据是否超时
    bool externalTimedOut = (_lastUpdateTimer.elapsed() > TIMEOUT_MS);
    //qDebug()<<_isExternalActive  <<externalTimedOut;
    bool externalAvailable = _isExternalActive && !externalTimedOut;

    QVector4D result;

            // 仲裁决策
    if (joystickActive) {
        // 手柄被操作 → 手柄优先
        qDebug()<<"正在使用手柄值,其位于ManualControlArbiter.cpp37"; //**********************************************************
        result = joystickValues;
    } else if (externalAvailable) {
        // 手柄无操作且外部数据有效 → 使用外部值

        qDebug()<<"正在使用外部值,其位于ManualControlArbiter.cpp41"; //***********************************************************

         result = _externalValues;
    } else {
        // 手柄无操作且外部数据无效 → 使用中立值（ROV 停止运动）
            result = QVector4D(0.0f, 0.0f, 0.5f, 0.0f);  // Z轴取中间值0.5以维持深度
        qDebug()<<"正在使用中立值,其位于ManualControlArbiter.cpp52"; //***********************************************************
    }

            // 如果激活状态发生变化，发出信号
    if (wasActive != _isExternalActive) {
        emit externalControlActiveChanged(_isExternalActive);
    }

    return result;
}

void ManualControlArbiter::_readPendingDatagrams()
  /*
{

    while (_udpSocket.hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(_udpSocket.pendingDatagramSize());
        _udpSocket.readDatagram(datagram.data(), datagram.size());

                // 解析数据，格式为 "x,y,z,r"
        QString dataStr = QString::fromUtf8(datagram).trimmed();
        QStringList values = dataStr.split(',');

        if (values.size() == 4) {
            float x = values[0].toFloat();
            float y = values[1].toFloat();
            float z = values[2].toFloat();
            float r = values[3].toFloat();

                    // 约束范围：X/Y/R为[-1.0, 1.0]，Z为[0.0, 1.0] (ArduSub)
            _externalValues = QVector4D(
                qBound(-1.0f, x, 1.0f),
                qBound(-1.0f, y, 1.0f),
                qBound(0.0f, z, 1.0f), // ArduSub的Z轴只接受正值
                qBound(-1.0f, r, 1.0f)
                );
        qDebug()<<"第一次接收"<<_externalValues<<",其位于ManualControlArbiter.cc85";  //调试*********************************************
                    // 收到有效数据包，激活外部控制并重置计时器
            _isExternalActive = true;
            _lastUpdateTimer.restart();

        } else {
            qDebug() << "ManualControlArbiter: Received malformed datagram:" << dataStr;
        }
    }
}
    */
{
    while (_udpSocket.hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(_udpSocket.pendingDatagramSize());
        _udpSocket.readDatagram(datagram.data(), datagram.size());

        QString dataStr = QString::fromUtf8(datagram).trimmed();

        // 标准化换行符
        dataStr.replace("\r\n", "\n");
        dataStr.replace('\r', '\n');
        const QStringList lines = dataStr.split('\n', Qt::SkipEmptyParts);

        for (const QString &line : lines) {
            const QString trimmedLine = line.trimmed();
            if (trimmedLine.isEmpty())
                continue;

            const QStringList values = trimmedLine.split(',');
            if (values.size() == 4) {
                bool okX, okY, okZ, okR;
                float x = values[0].toFloat(&okX);
                float y = values[1].toFloat(&okY);
                float z = values[2].toFloat(&okZ);
                float r = values[3].toFloat(&okR);

                if (okX && okY && okZ && okR) {
                    _externalValues = QVector4D(
                        qBound(-1.0f, x, 1.0f),
                        qBound(-1.0f, y, 1.0f),
                        qBound(0.0f, z, 1.0f),
                        qBound(-1.0f, r, 1.0f)
                        );
                    _isExternalActive = true;
                    _lastUpdateTimer.restart();
                } else {
                    qDebug() << "数据格式有问题，为:" << trimmedLine<<"，其位于ManualControlArbiter.cpp137 ";
                }
            } else {
                qDebug() << "数据数量有问题(期望4,得到"<<values.size()<<"):"<<trimmedLine<<"，其位于ManualControlArbiter.cpp140 ";
            }
        }
    }
}
