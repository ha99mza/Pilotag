#pragma once
#include <QJsonObject>
#include <QString>
#include <optional>

namespace Gpt {
struct Identity { QString model, serial, firmware; bool valid = false; };
enum class RunState { Unknown, Off, On, Hold };
struct Measurement {
    QString function, judgment, raw, timeKind;
    std::optional<double> reportedVoltageV, currentA, resistanceOhm, timeS;
    bool valid = false;
    QJsonObject json() const;
};
Identity identify(const QByteArray &line);
RunState runState(const QByteArray &line);
Measurement measurement(const QByteArray &line);
bool sameMeasurement(const Measurement &a,const Measurement &b);
bool validObjectId(const QString &id);
QString utcNow();
QString stateName(RunState s);
QJsonValue number(const std::optional<double> &v);
}
