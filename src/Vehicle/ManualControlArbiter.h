#ifndef MANUALCONTROLARBITER_H
#define MANUALCONTROLARBITER_H

#endif  // MANUALCONTROLARBITER_H

#pragma once

#include <QObject>
#include <QUdpSocket>
#include <QElapsedTimer>
#include <QVector4D>

class ManualControlArbiter : public QObject
{
    Q_OBJECT
   public:
    explicit ManualControlArbiter(quint16 port, QObject *parent = nullptr);

            // 仲裁函数：根据超时状态，决定返回外部值还是原始摇杆值
    QVector4D arbitrate(const QVector4D &joystickValues);

            // 状态查询
    bool isExternalActive() const { return _isExternalActive; }

   signals:
    // 当外部控制状态改变时发出信号 (用于UI更新)
    void externalControlActiveChanged(bool active);

   private slots:
    void _readPendingDatagrams();

   private:
    QUdpSocket _udpSocket;
    QVector4D _externalValues;
    bool _isExternalActive;
    QElapsedTimer _lastUpdateTimer;
    static constexpr int TIMEOUT_MS = 1000; // 超时阈值，1秒
};
