#include "protocol.h"
#include <QDateTime>
#include <QRegularExpression>
#include <cmath>

namespace Gpt {
QString utcNow() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs); }
QJsonValue number(const std::optional<double> &v) { return v ? QJsonValue(*v) : QJsonValue(QJsonValue::Null); }
Identity identify(const QByteArray &line) {
    const auto parts = QString::fromLatin1(line).trimmed().split(',');
    Identity id;
    // Both the documented 3-field reply and a manufacturer-prefixed reply are accepted.
    const int n = parts.size() == 4 ? 1 : 0;
    if (parts.size() != 3 && parts.size() != 4) return id;
    id.model = parts[n].trimmed(); id.serial = parts[n+1].trimmed(); id.firmware = parts[n+2].trimmed();
    id.valid = id.model == "GPT-9803" && !id.serial.isEmpty() && !id.firmware.isEmpty();
    return id;
}
RunState runState(const QByteArray &line) {
    const auto s = line.trimmed().toUpper();
    if (s == "TEST ON") return RunState::On;
    if (s == "TEST OFF") return RunState::Off;
    // HOLD is a defensive extension: not specified as a FUNC:TEST? reply in EH1.
    if (s == "HOLD" || s == "TEST HOLD") return RunState::Hold;
    return RunState::Unknown;
}
QString stateName(RunState s) {
    switch(s) { case RunState::Off: return "TEST OFF"; case RunState::On: return "TEST ON";
    case RunState::Hold: return "HOLD"; default: return "INCONNU"; }
}
static std::optional<double> quantity(QString text, const QString &kind) {
    text.remove(' ');
    const auto m = QRegularExpression("^([+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?)([a-zA-Z]+)$").match(text);
    if (!m.hasMatch()) return {};
    const auto u = m.captured(2).toUpper(); double scale = 0;
    if (kind == "V") { if(u=="V") scale=1; if(u=="KV") scale=1000; }
    if (kind == "A") { if(u=="A") scale=1; if(u=="MA") scale=1e-3; if(u=="UA") scale=1e-6; }
    if (kind == "R") { if(u=="OHM") scale=1; if(u=="MOHM") scale=1e6; if(u=="GOHM") scale=1e9; }
    if (kind == "S" && u=="S") scale=1;
    bool ok = false; double v=m.captured(1).toDouble(&ok)*scale;
    return ok && scale>0 && std::isfinite(v) && v>=0 ? std::optional<double>(v) : std::nullopt;
}
Measurement measurement(const QByteArray &line) {
    Measurement m; m.raw=QString::fromLatin1(line).trimmed();
    const auto fields=m.raw.split(','); if(fields.size()!=5) return m;
    m.function=fields[0].trimmed().toUpper(); m.judgment=fields[1].trimmed().toUpper();
    if(!QStringList{"ACW","DCW","IR"}.contains(m.function)) return m;
    if(!QStringList{"PASS","FAIL","VIEW","TEST","RAMP","HOLD","STOP"}.contains(m.judgment)) return m;
    m.reportedVoltageV=quantity(fields[2],"V");
    if(m.function=="IR") m.resistanceOhm=quantity(fields[3],"R");
    else m.currentA=quantity(fields[3],"A");
    const auto t=fields[4].trimmed().toUpper();
    if(t.startsWith("T=") || t.startsWith("R=")) { m.timeKind=t.left(1); m.timeS=quantity(t.mid(2),"S"); }
    m.valid=m.reportedVoltageV.has_value() && m.timeS.has_value();
    return m;
}
QJsonObject Measurement::json() const {
    return {{"function",function},{"judgment",judgment},{"raw",raw},{"valid",valid},
        {"reportedVoltageV",number(reportedVoltageV)},{"currentA",number(currentA)},
        {"resistanceOhm",number(resistanceOhm)},{"timeS",number(timeS)},{"timeKind",timeKind}};
}
bool sameMeasurement(const Measurement &a,const Measurement &b) {
    const auto equal=[](const std::optional<double> &x,const std::optional<double> &y){
        if(x.has_value()!=y.has_value()) return false;
        return !x || std::abs(*x-*y)<=1e-12+1e-9*qMax(std::abs(*x),std::abs(*y));
    };
    return a.valid && b.valid && a.function==b.function && a.judgment==b.judgment && a.timeKind==b.timeKind
        && equal(a.reportedVoltageV,b.reportedVoltageV) && equal(a.currentA,b.currentA)
        && equal(a.resistanceOhm,b.resistanceOhm) && equal(a.timeS,b.timeS);
}
bool validObjectId(const QString &id) {
    if(id.isEmpty() || id.size()>128 || id.trimmed()!=id) return false;
    for(const QChar c:id) if(!c.isPrint() || c.isSpace()) return false;
    return true;
}
}
